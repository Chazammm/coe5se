#define PLANE_FILES_DIR           "planes"
#define SAVE_MAGIC_GAME           0x6eb65
#define SAVE_MAGIC_CUSTOM_PLANES  SAVE_TAG('C', '5', 'P', 'L')
#define SAVE_PLNS_VERSION         1
#define PLANE_ROWS_MAX            MAP_COLUMN_SQUARES
#define PLANE_FIRST_HOST          1
#define PLANE_LAST_HOST           9

#define TERRAIN_VOID              50
#define PLANE_EDGE                2

#define PLANE_SWAP_MAX            64

typedef struct {
    char name[PLANE_NAME_SIZE];
    char mod[MOD_NAME_MAX];
    int w, h, fill;
    int sizeFromLike;
    int index;
    int skipped;
    int edgeX, edgeY;
    char icon[MAX_PATH];
    int recipe, populate;
    int swapCount;
    short swapFrom[PLANE_SWAP_MAX], swapTo[PLANE_SWAP_MAX];
    int swapLine[PLANE_SWAP_MAX];
    void *script;
    int generateRef;
    int fromWords;
    int scriptRestarting;
    char file[MAX_PATH];
    int declLine, declLines;
    PlaneLayout layout;
} CustomPlane;

enum { PREVIEW_SOURCE_WORLD = -1, PREVIEW_SOURCE_MONTH = -2, PREVIEW_SOURCE_EVENT = -3, PREVIEW_SOURCE_SCRIPT = -4, PREVIEW_SOURCE_GATEWAY = -5, PREVIEW_SOURCE_POPULATION = -100, PREVIEW_SOURCE_SCRIPT_PLACE = -100000, PREVIEW_SOURCE_EVENT_ACTION = -1000000 };
static int previewLinesReading(void);
static void previewNoteLineRefused(const char *reason);
static void previewNoteLayoutRefused(int line, const char *reason, int by);
static void previewNoteBlockEnded(const char *reason);
static void previewLinesStartTry(void);
static void previewLinesPlanesPlaced(void);
static void previewTerrainStepPlane(const CustomPlane *p, int source);
static void previewTerrainStepWord(const CustomPlane *p, const char *word);
static void previewTerrainAfterPass(int level);
static void previewPieceAsked(const CustomPlane *p, const PlanePiece *piece, int order, int orderOf);
static void previewZoneOverlapped(const CustomPlane *p, int z);
static void previewPieceStamped(const CustomPlane *p, const PlanePiece *piece, int x, int y);
static void previewPieceSkipped(const CustomPlane *p, const PlanePiece *piece, const char *why);
static void previewSwapChanged(const CustomPlane *p, int line, int x, int y);
static void previewLineFailed(const CustomPlane *p, int line, const char *reason);
static void previewLineDid(const CustomPlane *p, int line, int did);
static int previewLineRowOf(const CustomPlane *p, int line);
static void previewUnitsStocked(int row, int rolls, int hits, int units);
static void previewSetSource(int source);
static void previewSourcePopulation(const CustomPlane *p);

#define PLANE_FROM_WORDS        1
#define PLANE_FROM_EARLIER_PASS 2

static CustomPlane customPlanes[CUSTOM_PLANE_TARGET];
static int customPlaneCount;
static int customPlaneHooksInstalled;
static int installCustomPlaneHooks(void);
static int installPlaneShapeHooks(void);
static void resolvePlaneShapes(void);
static void setPlaneGroundLikes(void);
static int installPlaneGroundHooks(void);
static int installCustomPlaneViewHooks(int *wanted);
static int installPlaneTintHooks(void);
static void buildCustomPlane(CustomPlane *p);
static void addCustomPlanesSpecialSquares(void);
static void populateCustomPlanes(void);
static void populateFactions(void);
static void loadCustomPlaneFile(const CustomPlane *p);
static void resolvePlaneNames(int planesKnown);
static int vanillaPlaneNamed(const char *name);

static const char *const VANILLA_PLANE_NAMES[PLANE_RECORDS_GAME] = {
    "Elysium", "Celestial Plane", "Sky", "Agartha", "Inferno", "Hades", "Aztlan", "Primal Plane", "Elemental Planes", "Void", "Elysium2",
};

static CustomPlane *findCustomPlane(const char *name) {
    for (int i = 0; i < customPlaneCount; i++)
        if (!strcasecmp(customPlanes[i].name, name)) return &customPlanes[i];
    return NULL;
}

static int declaredCustomPlaneCount(void) {
    int count = 0;
    for (int i = 0; i < customPlaneCount; i++) count += customPlanes[i].fromWords != PLANE_FROM_EARLIER_PASS;
    return count;
}

static void dropEarlierPassPlane(void) {
    for (int i = customPlaneCount - 1; i >= 0; i--) {
        if (customPlanes[i].fromWords != PLANE_FROM_EARLIER_PASS) continue;
        writeLog("plane_dropped", "mod=%s name=%s reason=room_for_new_plane", customPlanes[i].mod, customPlanes[i].name);
        freePlaneLayout(&customPlanes[i].layout);
        memmove(&customPlanes[i], &customPlanes[i + 1], (size_t)(customPlaneCount - i - 1) * sizeof customPlanes[0]);
        customPlaneCount--;
        resetCustomPlaneImages();
        return;
    }
}

static const char *declareCustomPlane(const char *mod, const char *name, int w, int h, int fill, const char *icon) {
    if (!name[0] || strlen(name) >= PLANE_NAME_SIZE) return "bad_name";
    for (int i = 0; i < PLANE_RECORDS_GAME; i++)
        if (!strcasecmp(VANILLA_PLANE_NAMES[i], name)) return "name_taken";
    if (vanillaPlaneNamed(name) >= 0) return "name_taken";
    CustomPlane *again = findCustomPlane(name);
    if (again && ((again->fromWords != PLANE_FROM_EARLIER_PASS && !again->scriptRestarting) || strcmp(again->mod, mod))) return "name_taken";
    if (w < 1 || w >= MAP_COLUMNS_MAX || h < 1 || h >= PLANE_ROWS_MAX) return "bad_size";
    if (fill < 0) return "bad_terrain";
    if (!again && declaredCustomPlaneCount() >= CUSTOM_PLANE_TARGET) return "too_many_planes";
    if (!ensurePlaneTableMoved()) return "plane_table_not_moved";
    if (!customPlaneHooksInstalled && !(customPlaneHooksInstalled = installCustomPlaneHooks())) return "hooks_not_installed";
    if (!again && customPlaneCount >= CUSTOM_PLANE_TARGET) dropEarlierPassPlane();
    int index = again ? again->index : -1, skipped = again ? again->skipped : 0;
    void *script = again ? again->script : NULL;
    CustomPlane *p = again ? again : &customPlanes[customPlaneCount++];
    if (again) freePlaneLayout(&again->layout);
    memset(p, 0, sizeof *p);
    snprintf(p->name, sizeof p->name, "%s", name);
    snprintf(p->mod, sizeof p->mod, "%s", mod);
    p->w = w, p->h = h, p->fill = fill, p->index = index, p->skipped = skipped, p->script = script;
    if (icon && strlen(icon) < sizeof p->icon) snprintf(p->icon, sizeof p->icon, "%s", icon);
    p->recipe = p->populate = -1;
    writeLog("plane_declared", "mod=%s name=%s w=%d h=%d fill=%d icon=%s", mod, name, w, h, fill, p->icon[0] ? p->icon : "-");
    return NULL;
}

static void markScriptPlanesRestarting(const char *mod) {
    for (int i = 0; i < customPlaneCount; i++)
        if (!customPlanes[i].fromWords && !strcmp(customPlanes[i].mod, mod)) customPlanes[i].scriptRestarting = 1;
}

static void dropScriptPlanes(const char *mod) {
    for (int i = 0; i < customPlaneCount; i++)
        if (!customPlanes[i].fromWords && !strcmp(customPlanes[i].mod, mod)) customPlanes[i].fromWords = PLANE_FROM_EARLIER_PASS;
}

static int customPlaneIndex(const char *name) {
    const CustomPlane *p = findCustomPlane(name);
    return p ? p->index : -1;
}

// ---- Placement ----------------------------------------------------------------------------------
typedef void (*SetRectFn)(int x, int y, int w, int h);
typedef void (*SetGroundRectFn)(int x, int y, int w, int h, int terrain);
static void fillCustomPlane(const CustomPlane *p, int x, int y) {
    int fill = p->fill;
    if (fill > G32(RVA_LAST_TERRAIN)) {
        writeLogWarning("plane_fill_refused", "mod=%s name=%s fill=%d reason=no_such_terrain last_terrain=%d", p->mod, p->name, fill, G32(RVA_LAST_TERRAIN));
        fill = 0;
    }
    short terrain = (short)fill;
    for (int sx = x; sx < x + p->w; sx++)
        for (int sy = y; sy < y + p->h; sy++)
            memcpy(GAME_PTR(RVA_SQUARE_RECORDS) + ((size_t)sx * MAP_COLUMN_SQUARES + (size_t)sy) * SQUARE_SIZE + SQUARE_TERRAIN_TYPE, &terrain, 2);
    GAME_FN(SetGroundRectFn, RVA_SET_GROUND_RECT)(x, y, p->w, p->h, -1);
    GAME_FN(SetRectFn, RVA_SET_TEMPERATURE_RECT)(x, y, p->w, p->h);
}

static void setCustomPlaneCameras(void) {
    if (!planeTableMoved) return;
    for (int index = PLANE_ELYSIUM2 + 1; index <= G32(RVA_LAST_PLANE) && index < PLANE_RECORDS_MOVED; index++) {
        float x = (float)(planeField(index, PLANE_X) + planeField(index, PLANE_W) / 2);
        float y = (float)(planeField(index, PLANE_Y) + planeField(index, PLANE_H) / 2);
        memcpy(movedPlaneCameraX + 4 * index, &x, 4);
        memcpy(movedPlaneCameraY + 4 * index, &y, 4);
    }
}

static void writeCustomPlaneRecord(int index, const char *name, int x, int y, int w, int h) {
    unsigned char *record = planeRecord(index);
    memset(record, 0, PLANE_SIZE);
    snprintf((char *)record, PLANE_NAME_SIZE, "%.31s", name);
    setPlaneField(index, PLANE_X, x);
    setPlaneField(index, PLANE_Y, y);
    setPlaneField(index, PLANE_W, w);
    setPlaneField(index, PLANE_H, h);
}

static int planCustomPlanesWith(int edge, int placeX[], int placeY[], int host[], int *skipped) {
    int elysium2X = planeField(PLANE_ELYSIUM2, PLANE_X), elysium2W = planeField(PLANE_ELYSIUM2, PLANE_W);
    int freeColumns = MAP_COLUMNS_MAX - (elysium2X + elysium2W), besideWidth = 0;
    int hostBottom[PLANE_LAST_HOST + 1] = {0};
    *skipped = 0;
    for (int k = PLANE_FIRST_HOST; k <= PLANE_LAST_HOST; k++) hostBottom[k] = planeField(k, PLANE_Y) + planeField(k, PLANE_H);
    for (int i = 0; i < customPlaneCount; i++) {
        CustomPlane *p = &customPlanes[i];
        int rowsFree = (PLANE_ROWS_MAX - p->h) / 2;
        p->edgeX = p->fromWords ? edge : 0, p->edgeY = p->edgeX < rowsFree ? p->edgeX : rowsFree;
        int w = p->w + 2 * p->edgeX, h = p->h + 2 * p->edgeY;
        host[i] = -1, p->skipped = 0;
        if (w <= freeColumns - besideWidth) {
            placeX[i] = elysium2X + besideWidth + p->edgeX, placeY[i] = p->edgeY;
            besideWidth += w;
            continue;
        }
        int best = -1;
        for (int k = PLANE_FIRST_HOST; k <= PLANE_LAST_HOST; k++) {
            int rows = PLANE_ROWS_MAX - hostBottom[k];
            if (planeField(k, PLANE_W) >= w && rows >= h && (best < 0 || rows < PLANE_ROWS_MAX - hostBottom[best])) best = k;
        }
        if (best < 0) {
            p->skipped = 1, ++*skipped;
            placeX[i] = placeY[i] = -1;
            continue;
        }
        host[i] = best;
        placeX[i] = planeField(best, PLANE_X) + p->edgeX, placeY[i] = hostBottom[best] + p->edgeY;
        hostBottom[best] += h;
    }
    return besideWidth;
}

static int planCustomPlanes(int placeX[], int placeY[], int host[]) {
    int skipped, plainSkipped, edge = PLANE_EDGE, besideWidth = planCustomPlanesWith(PLANE_EDGE, placeX, placeY, host, &skipped);
    if (skipped) {
        besideWidth = planCustomPlanesWith(0, placeX, placeY, host, &plainSkipped);
        if (plainSkipped < skipped) edge = 0, writeLog("plane_edges_left_out", "reason=no_room planes=%d", customPlaneCount);
        else besideWidth = planCustomPlanesWith(PLANE_EDGE, placeX, placeY, host, &skipped);
    }
    int freeColumns = MAP_COLUMNS_MAX - (planeField(PLANE_ELYSIUM2, PLANE_X) + planeField(PLANE_ELYSIUM2, PLANE_W)) - besideWidth;
    for (int i = 0; i < customPlaneCount; i++) {
        const CustomPlane *p = &customPlanes[i];
        if (p->skipped)
            writeLog("plane_skipped", "mod=%s name=%s w=%d h=%d reason=no_room free_columns=%d edge=%d", p->mod, p->name, p->w, p->h, freeColumns, edge);
    }
    return besideWidth;
}

static short *squareTerrainAt(int x, int y) {
    return (short *)(GAME_PTR(RVA_SQUARE_RECORDS) + ((size_t)x * MAP_COLUMN_SQUARES + (size_t)y) * SQUARE_SIZE + SQUARE_TERRAIN_TYPE);
}

static void layPlaneEdge(const CustomPlane *p, int x, int y, int terrain, SetGroundRectFn ground) {
    int left = x - p->edgeX, top = y - p->edgeY, right = x + p->w + p->edgeX, bottom = y + p->h + p->edgeY;
    if (!p->edgeX && !p->edgeY) return;
    for (int sx = left; sx < right; sx++)
        for (int sy = top; sy < bottom; sy++)
            if (sx < x || sx >= x + p->w || sy < y || sy >= y + p->h) *squareTerrainAt(sx, sy) = (short)terrain;
    if (p->edgeX) ground(left, top, p->edgeX, bottom - top, -1), ground(x + p->w, top, p->edgeX, bottom - top, -1);
    if (p->edgeY) ground(x, top, p->w, p->edgeY, -1), ground(x, y + p->h, p->w, p->edgeY, -1);
}

static int planeEndsInVoid(const CustomPlane *p, int x, int y) {
    for (int i = 0; i < p->w; i++)
        for (int j = 0; j < p->h; j++)
            if ((!i || !j || i == p->w - 1 || j == p->h - 1) && *squareTerrainAt(x + i, y + j) != TERRAIN_VOID) return 0;
    return 1;
}

static void addPlaneEdges(SetGroundRectFn ground) {
    if (previewWorldOn()) return;
    int added = 0;
    for (int i = 0; i < customPlaneCount; i++) {
        const CustomPlane *p = &customPlanes[i];
        if (p->skipped || p->index < 0 || (!p->edgeX && !p->edgeY)) continue;
        int x = planeField(p->index, PLANE_X), y = planeField(p->index, PLANE_Y);
        if (planeField(p->index, PLANE_W) != p->w || planeField(p->index, PLANE_H) != p->h) continue;
        if (planeEndsInVoid(p, x, y)) {
            layPlaneEdge(p, x, y, 0, ground);
            continue;
        }
        setPlaneField(p->index, PLANE_X, x - p->edgeX);
        setPlaneField(p->index, PLANE_Y, y - p->edgeY);
        setPlaneField(p->index, PLANE_W, p->w + 2 * p->edgeX);
        setPlaneField(p->index, PLANE_H, p->h + 2 * p->edgeY);
        writeLog("plane_edge_added", "mod=%s name=%s index=%d x=%d y=%d w=%d h=%d", p->mod, p->name, p->index, x - p->edgeX, y - p->edgeY,
                 p->w + 2 * p->edgeX, p->h + 2 * p->edgeY);
        added++;
    }
    if (added) setCustomPlaneCameras();
}

#define PLANE_SKY      2
#define PLANE_AGARTHA  3
#define PLANE_INFERNO  4
#define PLANE_HADES    5
#define PLANE_INFERNO_FRAME 4
#define PLANE_LIKE_SIZE_MIN 32

static int likePlaneSizeExtra(int like) {
    return like == PLANE_INFERNO ? PLANE_INFERNO_FRAME : like == PLANE_SKY || like == PLANE_AGARTHA || like == PLANE_HADES ? 0 : -1;
}

static void sizeLikePlanes(void) {
    int elysiumW = planeField(0, PLANE_W), elysiumH = planeField(0, PLANE_H);
    for (int i = 0; i < customPlaneCount; i++) {
        CustomPlane *p = &customPlanes[i];
        int extra = p->sizeFromLike ? likePlaneSizeExtra(p->recipe) : -1;
        if (extra < 0) continue;
        int w = elysiumW + extra, h = elysiumH + extra;
        p->w = w < PLANE_LIKE_SIZE_MIN ? PLANE_LIKE_SIZE_MIN : w >= MAP_COLUMNS_MAX ? MAP_COLUMNS_MAX - 1 : w;
        p->h = h < PLANE_LIKE_SIZE_MIN ? PLANE_LIKE_SIZE_MIN : h >= PLANE_ROWS_MAX ? PLANE_ROWS_MAX - 1 : h;
        writeLog("plane_sized", "mod=%s name=%s like=%d w=%d h=%d elysium_w=%d elysium_h=%d", p->mod, p->name, p->recipe, p->w, p->h, elysiumW, elysiumH);
    }
}

static void placeCustomPlanes(void) {
    for (int i = 0; i < customPlaneCount; i++) customPlanes[i].index = -1, customPlanes[i].skipped = 0;
    if (!customPlaneCount) return;
    previewLinesPlanesPlaced();
    int last = G32(RVA_LAST_PLANE);
    if (last != PLANE_ELYSIUM2) {
        writeLog("planes_not_placed", "reason=elysium2_not_last last_plane=%d", last);
        for (int i = 0; i < customPlaneCount; i++) customPlanes[i].skipped = 1;
        return;
    }
    int elysium2X = planeField(PLANE_ELYSIUM2, PLANE_X);
    sizeLikePlanes();
    int placeX[CUSTOM_PLANE_TARGET], placeY[CUSTOM_PLANE_TARGET], host[CUSTOM_PLANE_TARGET];
    int besideWidth = planCustomPlanes(placeX, placeY, host);
    setPlaneField(PLANE_ELYSIUM2, PLANE_X, elysium2X + besideWidth);
    int mapH = G32(RVA_MAP_H);
    for (int i = 0; i < customPlaneCount; i++) {
        CustomPlane *p = &customPlanes[i];
        if (p->skipped) continue;
        int index = ++last;
        writeCustomPlaneRecord(index, p->name, placeX[i], placeY[i], p->w, p->h);
        p->index = index;
        if (placeY[i] + p->h + p->edgeY > mapH) mapH = placeY[i] + p->h + p->edgeY;
        writeLog("plane_placed", "mod=%s name=%s index=%d x=%d y=%d w=%d h=%d stacked_under=%d", p->mod, p->name, index, placeX[i],
                 placeY[i], p->w, p->h, host[i]);
    }
    G32(RVA_LAST_PLANE) = last;
    G32(RVA_MAP_W) += besideWidth;
    G32(RVA_MAP_H) = mapH;
    G32(RVA_MAP_DEPTH) = elysium2X + besideWidth;
    resolvePlaneShapes();
    setPlaneGroundLikes();
    resolvePlaneNames(1);
    for (int i = 0; i < customPlaneCount; i++) {
        if (customPlanes[i].skipped) continue;
        fillCustomPlane(&customPlanes[i], placeX[i], placeY[i]);
        previewTerrainStepWord(&customPlanes[i], "planefill");
        if (customPlanes[i].file[0]) loadCustomPlaneFile(&customPlanes[i]);
        previewTerrainStepWord(&customPlanes[i], "planefile");
        buildCustomPlane(&customPlanes[i]);
        layPlaneEdge(&customPlanes[i], placeX[i], placeY[i], TERRAIN_VOID, GAME_FN(SetGroundRectFn, RVA_SET_GROUND_RECT));
    }
    setCustomPlaneCameras();
    resetCustomPlaneImages();
}

typedef void (*CreateExtraPlanesFn)(int w, int h);
static void createExtraPlanesHook(int w, int h) {
    GAME_FN(CreateExtraPlanesFn, RVA_CREATE_EXTRA_PLANES)(w, h);
    placeCustomPlanes();
}

typedef void (*SpecialTerrainFn)(int noPlanes);
static void specialTerrainHook(int noPlanes) {
    GAME_FN(SpecialTerrainFn, RVA_PLANE_SPECIAL_TERRAIN)(noPlanes);
    if (!noPlanes) addCustomPlanesSpecialSquares();
}

// @platform-split custom_plane_population_call: Windows hooks new_world's call of populate_void; Mac inlined that function, so the hook is the spell check call right after its copy
#ifndef __APPLE__
#define POPULATE_AFTER_VOID_TARGET RVA_POPULATE_VOID
static void populateAfterVoidHook(void) {
    previewRestartDice("pop", 9, 0);
    previewSetSource(PREVIEW_SOURCE_POPULATION - 9);
    GAME_FN(void (*)(void), RVA_POPULATE_VOID)();
    previewSetSource(PREVIEW_SOURCE_WORLD);
    populateCustomPlanes();
    populateFactions();
    addPlaneEdges(GAME_FN(SetGroundRectFn, RVA_SET_GROUND_RECT));
}
#else
#define POPULATE_AFTER_VOID_TARGET RVA_SPELL_BUG_CHECK
static void populateAfterVoidHook(const char *text, int level) {
    GAME_FN(void (*)(const char *, int), RVA_SPELL_BUG_CHECK)(text, level);
    populateCustomPlanes();
    populateFactions();
    addPlaneEdges(GAME_FN(SetGroundRectFn, RVA_SET_GROUND_RECT));
}
#endif

typedef int (*RandomFn)(int n);
static int setplaneRandomHook(int n) {
    (void)n;
    return GAME_FN(RandomFn, RVA_RANDOM)(G32(RVA_LAST_PLANE) + 1);
}

static void drawCustomPlaneProblems(void) {
    int skipped = 0;
    for (int i = 0; i < customPlaneCount; i++) skipped += customPlanes[i].skipped;
    if (!skipped) return;
    sectionBegin();
    sectionHeader("Planes");
    char line[512];
    for (int i = 0; i < customPlaneCount; i++) {
        if (!customPlanes[i].skipped) continue;
        snprintf(line, sizeof line, "%.31s (%.200s): did not fit during world generation", customPlanes[i].name, customPlanes[i].mod);
        textButton(0, line);
        tooltip("A plane goes beside the others up to 1000 columns, then under a smaller plane. A smaller map or fewer planes leave room.");
    }
    sectionEnd();
}

// ---- Saves --------------------------------------------------------------------------------------
static void addCustomPlanesChunk(SaveList *list) {
    int last = G32(RVA_LAST_PLANE);
    if (!planeTableMoved || last <= PLANE_ELYSIUM2) return;
    SaveBuffer b = {0};
    saveBufferInt(&b, SAVE_PLNS_VERSION);
    saveBufferInt(&b, last - PLANE_ELYSIUM2);
    for (int index = PLANE_ELYSIUM2 + 1; index <= last; index++) {
        char name[PLANE_NAME_SIZE];
        snprintf(name, sizeof name, "%s", (const char *)planeRecord(index));
        const CustomPlane *p = findCustomPlane(name);
        saveBufferInt(&b, index);
        saveBufferString(&b, name);
        saveBufferString(&b, p ? p->mod : "");
        saveBufferInt(&b, planeField(index, PLANE_X));
        saveBufferInt(&b, planeField(index, PLANE_Y));
        saveBufferInt(&b, planeField(index, PLANE_W));
        saveBufferInt(&b, planeField(index, PLANE_H));
    }
    saveBufferInt(&b, (int)b.size + 8);
    saveBufferInt(&b, SAVE_TAG_PLNS);
    saveListAdd(list, SAVE_TAG_PLNS, &b);
}

static int loadedSavePlanesAccepted, loadedSavePlanesPresent;

static struct {
    int pending, count;
    char names[CUSTOM_PLANE_TARGET][PLANE_NAME_SIZE];
    char mods[CUSTOM_PLANE_TARGET][MOD_NAME_MAX];
    int indices[CUSTOM_PLANE_TARGET];
} loadedSavePlanes;

static int loadTurnsModOn(const char *mod) {
    int m = mod[0] ? modIndexExact(mod) : -1;
    if (m < 0 || modEnabled(m) || strcmp(savedMods.result, "found")) return 0;
    const SavedModEntry *entry = NULL;
    for (int i = 0; i < savedMods.count && !entry; i++)
        if (!strcmp(savedMods.mods[i].name, mod)) entry = &savedMods.mods[i];
    ModFileScan scan;
    return entry && !(entry->flags & MOD_ADDED_NO_CONTENT) && scanMod(m, &scan) && !countsAsContentFree(scan.contentFree, scan.hasScript, scan.personal || scan.noMultiplayer);
}

static void addMissingPlaneName(char *list, size_t size, const char *name, const char *mod) {
    char one[80];
    snprintf(one, sizeof one, "%.31s(%.40s)", name, mod[0] ? mod : "?");
    size_t used = strlen(list), length = strlen(one);
    if (used + length + 2 >= size) return;
    if (used) list[used++] = ',';
    memcpy(list + used, one, length + 1);
}

static void readLoadedSavePlanes(const char *path) {
    loadedSavePlanesAccepted = loadedSavePlanesPresent = 0;
    loadedSavePlanes.pending = 0;
    FILE *f = fopen(path, "rb");
    if (!f) return;
    int ints[3] = {0}, payloadSize = 0;
    long end = !fseek(f, 0, SEEK_END) ? ftell(f) : -1;
    unsigned char *payload = NULL;
    const char *result = "none";
    if (end >= 28 && !fseek(f, end - 12, SEEK_SET)) {
        for (int i = 0; i < 3; i++) readFileInt(f, &ints[i]);
        if (ints[0] == SAVE_TAG_END && !ints[1] && ints[2] == SAVE_LIST_MAGIC) {
            long at = end - 12;
            for (int step = 0; step < 3 && !payload; step++) {
                int trailer[2] = {0};
                if (at < 16 || fseek(f, at - 8, SEEK_SET) || !readFileInt(f, &trailer[0]) || !readFileInt(f, &trailer[1])) break;
                if (trailer[1] == SAVE_TAG_PLNS) payload = readTrailedChunk(f, at, SAVE_TAG_PLNS, &payloadSize, &result);
                else if ((trailer[1] == SAVE_TAG_MODC || trailer[1] == SAVE_TAG_MODH) && trailer[0] >= 0 && trailer[0] <= SAVE_CHUNK_MAX)
                    at -= (long)trailer[0] + 8;
                else break;
            }
        }
    }
    fclose(f);
    if (!payload) {
        if (strcmp(result, "none")) writeResultLog(strcmp(result, "bad"), "save_planes_read", "result=%s%s", result, strcmp(result, "bad") ? "" : " reason=bad_chunk");
        return;
    }
    loadedSavePlanesPresent = 1;
    SaveCursor c = {payload, payload + payloadSize, 0};
    int version = saveCursorInt(&c), count = saveCursorInt(&c), missing = 0, waiting = 0;
    char missingNames[512] = "";
    int readBack = !c.failed && version == SAVE_PLNS_VERSION && count > 0 && count <= CUSTOM_PLANE_TARGET;
    for (int k = 0; k < count && readBack; k++) {
        char name[SAVE_STRING_MAX + 1], mod[SAVE_STRING_MAX + 1];
        int index = saveCursorInt(&c);
        saveCursorString(&c, name, sizeof name);
        saveCursorString(&c, mod, sizeof mod);
        for (int f4 = 0; f4 < 4; f4++) saveCursorInt(&c);
        if (c.failed) {
            readBack = 0;
            break;
        }
        int fits = index > PLANE_ELYSIUM2 && index <= PLANE_INDEX_LAST_MOVED && strlen(name) < PLANE_NAME_SIZE && strlen(mod) < MOD_NAME_MAX;
        if (fits && !findCustomPlane(name) && loadTurnsModOn(mod)) waiting++;
        else if (!fits || !findCustomPlane(name)) {
            missing++;
            addMissingPlaneName(missingNames, sizeof missingNames, name, mod);
        }
        if (!fits) continue;
        snprintf(loadedSavePlanes.names[k], sizeof loadedSavePlanes.names[k], "%s", name);
        snprintf(loadedSavePlanes.mods[k], sizeof loadedSavePlanes.mods[k], "%s", mod);
        loadedSavePlanes.indices[k] = index;
    }
    if (readBack && !missing && waiting && ensurePlaneTableMoved() && !customPlaneHooksInstalled)
        customPlaneHooksInstalled = installCustomPlaneHooks();
    loadedSavePlanesAccepted = readBack && !missing && planeTableMoved && customPlaneHooksInstalled;
    if (loadedSavePlanesAccepted) {
        loadedSavePlanes.pending = 1, loadedSavePlanes.count = count;
        for (int i = 0; i < customPlaneCount; i++) customPlanes[i].index = -1, customPlanes[i].skipped = 0;
        for (int k = 0; k < count && !waiting; k++) findCustomPlane(loadedSavePlanes.names[k])->index = loadedSavePlanes.indices[k];
        resetCustomPlaneImages();
        writeLog("save_planes_read", "result=accepted planes=%d waiting=%d", count, waiting);
        if (!waiting) {
            resolvePlaneShapes();
            setPlaneGroundLikes();
            resolvePlaneNames(1);
        }
    } else if (!missing || !endHostLoadOverNoMultiplayerDeclared(missingNames, "plane"))
        writeLogError("save_planes_refused", "reason=%s planes=%d missing=%s", !readBack ? "bad_chunk" : missing ? "plane_not_declared" : "table_not_moved",
                 count, missingNames[0] ? missingNames : "-");
    free(payload);
}

static void finishPlaneBlock(void);

static void applyLoadedSavePlanes(int level) {
    if (level != 2 || !loadedSavePlanes.pending) return;
    loadedSavePlanes.pending = 0;
    finishPlaneBlock();
    for (int i = 0; i < customPlaneCount; i++) customPlanes[i].index = -1, customPlanes[i].skipped = 0;
    int missing = 0;
    char missingNames[512] = "";
    for (int k = 0; k < loadedSavePlanes.count; k++) {
        CustomPlane *p = findCustomPlane(loadedSavePlanes.names[k]);
        if (p && p->fromWords != PLANE_FROM_EARLIER_PASS) {
            p->index = loadedSavePlanes.indices[k];
            continue;
        }
        missing++;
        addMissingPlaneName(missingNames, sizeof missingNames, loadedSavePlanes.names[k], loadedSavePlanes.mods[k]);
    }
    resetCustomPlaneImages();
    if (!missing) {
        writeLog("save_planes_given", "planes=%d", loadedSavePlanes.count);
        return;
    }
    writeLogError("save_planes_refused", "reason=plane_not_declared_after_pass planes=%d missing=%s", loadedSavePlanes.count, missingNames);
    static char text[POPUP_TEXT_SIZE];
    snprintf(text, sizeof text, "Planes missing from this save's mods:\n%s\n", missingNames);
    okBoxOrLog("CoE5SE: Not a proper save file", text);
    GAME_FN(void (*)(const char *), RVA_EXIT_GAME)("");
}

// ---- The hooks ----------------------------------------------------------------------------------
static int customPlanesInWorld(void) { return planeTableMoved && G32(RVA_LAST_PLANE) > PLANE_ELYSIUM2; }

static int factionsInWorld(void);
static int saveNeedsCoe5se(void) { return customPlanesInWorld() || factionsInWorld(); }

static int loadedSaveFactionsDecision(void);
static int loadedSaveMagicAccepted(void) {
    int factions = loadedSaveFactionsDecision();
    return (loadedSavePlanesPresent || factions >= 0) && (!loadedSavePlanesPresent || loadedSavePlanesAccepted) && factions != 0;
}

typedef size_t (*GameFileFn)(void *data, size_t size, size_t count, void *file);
static size_t writeSaveMagicHook(void *data, size_t size, size_t count, void *file) {
    int magic;
    memcpy(&magic, data, 4);
    if (saveNeedsCoe5se() && magic == SAVE_MAGIC_GAME) {
        magic = SAVE_MAGIC_CUSTOM_PLANES;
        return GAME_FN(GameFileFn, RVA_FWRITE)(&magic, size, count, file);
    }
    return GAME_FN(GameFileFn, RVA_FWRITE)(data, size, count, file);
}

static size_t readSaveMagicHook(void *data, size_t size, size_t count, void *file) {
    size_t read = GAME_FN(GameFileFn, RVA_FREAD)(data, size, count, file);
    int magic, game = SAVE_MAGIC_GAME;
    memcpy(&magic, data, 4);
    if (magic == SAVE_MAGIC_CUSTOM_PLANES && loadedSaveMagicAccepted()) memcpy(data, &game, 4);
    return read;
}

static size_t countSaveMagicHook(void *data, size_t size, size_t count, void *file) {
    size_t read = GAME_FN(GameFileFn, RVA_FREAD)(data, size, count, file);
    int magic, game = SAVE_MAGIC_GAME;
    memcpy(&magic, data, 4);
    if (magic == SAVE_MAGIC_CUSTOM_PLANES) memcpy(data, &game, 4);
    return read;
}

#ifndef __APPLE__
typedef int (*GameWriteIntFn)(int value, void *file);
static int writeServerSaveMagicHook(int value, void *file) {
    if (saveNeedsCoe5se() && value == SAVE_MAGIC_GAME) value = SAVE_MAGIC_CUSTOM_PLANES;
    return GAME_FN(GameWriteIntFn, RVA_FILE_WRITE_INT)(value, file);
}

#define CUSTOM_PLANE_STUB_SIZE 0x20
static int pointCustomPlaneCall(unsigned int callRva, unsigned int targetRva, void *hook, const char *name) {
    static unsigned char *stubs;
    static int used;
    if (!stubs) {
        if (!(stubs = allocNear(gameBase + RVA_TEXT_SECTION))) {
            writeLog("hook_skipped", "site=%s reason=no_near_page", name);
            return 0;
        }
        makePagesReadExecute(stubs, 0x1000);
    }
    if ((used + 1) * CUSTOM_PLANE_STUB_SIZE > 0x1000) {
        writeLog("hook_skipped", "site=%s reason=no_stub_room", name);
        return 0;
    }
    return redirectCall(callRva, targetRva, stubs + CUSTOM_PLANE_STUB_SIZE * used++, hook, name, NULL);
}
#else
static int pointCustomPlaneCall(unsigned int callRva, unsigned int targetRva, void *hook, const char *name) {
    if (blTarget(gameBase + callRva) != gameBase + targetRva) {
        writeLog("hook_skipped", "site=%s reason=not_the_expected_call va=0x%llx", name, callRva + 0x100000000ULL);
        return 0;
    }
    unsigned char *trampoline = newTrampoline(hook);
    uint32_t word = trampoline ? blTo(gameBase + callRva, trampoline) : 0;
    if (trampoline && writeGameCode(gameBase + callRva, &word, 4)) return 1;
    writeLog("hook_skipped", "site=%s reason=%s", name, trampoline ? "code_unwritable" : "no_padding");
    return 0;
}
#endif

static int saveMagicHooksState;
static int installSaveMagicHooks(void) {
    static const struct { unsigned int callRva, targetRva; void *hook; const char *name; } CALLS[] = {
        {RVA_SAVE_GAME_MAGIC_WRITE,       RVA_FWRITE,              (void *)writeSaveMagicHook,    "save_game_magic"},
        {RVA_LOAD_GAME_MAGIC_READ,        RVA_FREAD,               (void *)readSaveMagicHook,     "load_game_magic"},
#ifndef __APPLE__
        {RVA_SERVER_SAVE_MAGIC_WRITE,     RVA_FILE_WRITE_INT,      (void *)writeServerSaveMagicHook, "server_save_magic"},
#endif
    };
    if (saveMagicHooksState) return saveMagicHooksState > 0;
    int ok = 0, wanted = (int)(sizeof CALLS / sizeof CALLS[0]);
    for (int i = 0; i < wanted; i++) ok += pointCustomPlaneCall(CALLS[i].callRva, CALLS[i].targetRva, CALLS[i].hook, CALLS[i].name);
    saveMagicHooksState = ok == wanted ? 1 : -1;
    writeInstallLog("save_magic_hooks_installed", ok, wanted);
    return saveMagicHooksState > 0;
}

static int populateAfterVoidState;
static int installPopulateAfterVoidHook(void) {
    if (!populateAfterVoidState)
        populateAfterVoidState = pointCustomPlaneCall(RVA_NEW_WORLD_POP_AFTER_VOID_CALL, POPULATE_AFTER_VOID_TARGET, (void *)populateAfterVoidHook,
                                                      "new_world_populate_custom") ? 1 : -1;
    return populateAfterVoidState > 0;
}

// @platform-split custom_plane_hooks: Mac's server calls save_game, so it has no server magic write
static int installCustomPlaneHooks(void) {
    static const struct { unsigned int callRva, targetRva; void *hook; const char *name; } CALLS[] = {
        {RVA_NEW_GAME_EXTRA_PLANES_CALL,  RVA_CREATE_EXTRA_PLANES, (void *)createExtraPlanesHook, "new_game_extra_planes"},
        {RVA_NEW_WORLD_EXTRA_PLANES_CALL, RVA_CREATE_EXTRA_PLANES, (void *)createExtraPlanesHook, "new_world_extra_planes"},
        {RVA_RITUAL_SETPLANE_RANDOM_CALL, RVA_RANDOM,              (void *)setplaneRandomHook,    "setplane_random"},
        {RVA_NEW_GAME_SPECIAL_TERRAIN_CALL, RVA_PLANE_SPECIAL_TERRAIN, (void *)specialTerrainHook, "new_game_special_terrain"},
        {RVA_NEW_WORLD_SPECIAL_TERRAIN_CALL, RVA_PLANE_SPECIAL_TERRAIN, (void *)specialTerrainHook, "new_world_special_terrain"},
    };
    int ok = 0, wanted = (int)(sizeof CALLS / sizeof CALLS[0]), viewWanted = 0;
    for (int i = 0; i < wanted; i++) ok += pointCustomPlaneCall(CALLS[i].callRva, CALLS[i].targetRva, CALLS[i].hook, CALLS[i].name);
    ok += installPopulateAfterVoidHook(), wanted++;
    ok += installSaveMagicHooks(), wanted++;
    ok += installPlaneShapeHooks(), wanted++;
    int viewOk = installCustomPlaneViewHooks(&viewWanted);
    installPlaneGroundHooks();
    installPlaneTintHooks();
    writeInstallLogFields("custom_plane_hooks_installed", ok, wanted, "buttons=%d of %d", viewOk, viewWanted);
    return ok == wanted;
}

static void installSaveCountHook(void) {
    int ok = pointCustomPlaneCall(RVA_COUNT_SAVES_MAGIC_READ, RVA_FREAD, (void *)countSaveMagicHook, "count_saves_magic");
    writeResultLog(ok == 1, "save_count_hook_installed", "ok=%d of 1", ok);
}
