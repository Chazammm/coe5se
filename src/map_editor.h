// ---- The map editor: scripts' toolbox lines, the map view, and drawing over the map --------------
#pragma once
#include <math.h>

// ---- Toolbox lines --------------------------------------------------------------------------------
#define MAP_EDITOR_LINE_LABEL_MAX 63
#define MAP_EDITOR_LINE_TIP_MAX   255
typedef struct {
    char label[MAP_EDITOR_LINE_LABEL_MAX + 1], tip[MAP_EDITOR_LINE_TIP_MAX + 1];
    int lua;
} MapEditorLine;
static MapEditorLine *mapEditorLines;
static int mapEditorLineCount, mapEditorLineCapacity;

static int mapEditorLineId(int index) {
    if (index < 0 || index > MAP_EDITOR_FREE_ID_LAST - MAP_EDITOR_FREE_ID_FIRST) return -1;
    return MAP_EDITOR_FREE_ID_FIRST + index;
}

static int mapEditorLineIndex(int id) {
    if (id < MAP_EDITOR_FREE_ID_FIRST || id - MAP_EDITOR_FREE_ID_FIRST >= mapEditorLineCount) return -1;
    return id - MAP_EDITOR_FREE_ID_FIRST;
}

static u64 (*nextToolboxLine)(int, const char *);
static int (*nextMapEditorWait)(int, int);
static void (*nextMapEditorDraw)(void);
static int mapEditorWaiting;
static int mapEditorDrawing;
static int (*nextMapScreenFrame)(int, int);
static int mapScreenWaiting;
static int mapDrawing;
static int (*nextBattleFrame)(int, int);
static int battleWaiting;
static int battleDrawing;

static u64 drawMapEditorToolboxLines(int id, const char *text) {
    u64 result = nextToolboxLine(id, text);
    for (int i = 0; i < mapEditorLineCount; i++) {
        if (!runLuaVisible(mapEditorLines[i].lua)) continue;
        textButton(mapEditorLineId(i), mapEditorLines[i].label);
        if (mapEditorLines[i].tip[0]) tooltip(mapEditorLines[i].tip);
    }
    return result;
}

static void terrainDumpBeforeEditorFrame(void);
static int terrainDumpAfterEditorFrame(int id);
static int dispatchMapEditorLineClick(int a, int b) {
    terrainDumpBeforeEditorFrame();
    mapEditorWaiting++;
    int id = terrainDumpAfterEditorFrame(nextMapEditorWait(a, b));
    mapEditorWaiting--;
    int i = mapEditorLineIndex(id);
    if (i < 0 || !runLuaVisible(mapEditorLines[i].lua)) return id;
    writeLog("map_editor_line_clicked", "label=%s id=%d", mapEditorLines[i].label, id);
    runLuaCallback(mapEditorLines[i].lua, 0, 0);
    return id;
}

static int markBattleFrame(int a, int b) {
    battleWaiting++;
    int id = nextBattleFrame(a, b);
    battleWaiting--;
    return id;
}

static int markMapScreenFrame(int a, int b) {
    mapScreenWaiting++;
    int id = nextMapScreenFrame(a, b);
    mapScreenWaiting--;
    return id;
}

static void drawUiButtons(void);
static void terrainDumpBeforeToolbox(void);

static void gateMapEditorDraw(void) {
    if (mapEditorWaiting <= 0) {
        void *game = siteGameTarget(SITE_MAP_EDITOR_DRAW);
        if (battleWaiting > 0 && siteInstalled[SITE_BATTLE_DRAW]) {
            battleDrawing++;
            ((void (*)(void))siteEntry(SITE_BATTLE_DRAW, game))();
            battleDrawing--;
            return;
        }
        if (mapScreenWaiting <= 0 || !siteInstalled[SITE_MAP_DRAW]) {
            ((void (*)(void))game)();
            drawUiButtons();
            drawSettingsTrees();
            drawSteamCodeCursor();
            drawTitleVersionLine();
            return;
        }
        previewBeforeMapDraw();
        mapDrawing++;
        ((void (*)(void))siteEntry(SITE_MAP_DRAW, game))();
        mapDrawing--;
        return;
    }
    terrainDumpBeforeToolbox();
    mapEditorDrawing++;
    nextMapEditorDraw();
    mapEditorDrawing--;
}

static int luaCallbackRetired(int i);
static int addMapEditorLineFor(void *caller, const char *label, const char *tip, int lua) {
    if (!label || !label[0]) {
        refuseApiCall(caller, "addMapEditorLine", "no_label", "tooltip=%s", tip ? tip : "");
        return -1;
    }
    if (!nextToolboxLine || !nextMapEditorWait) {
        refuseApiCall(caller, "addMapEditorLine", "site_unavailable", "label=%s", label);
        return -1;
    }
    int at = 0;
    while (at < mapEditorLineCount && !luaCallbackRetired(mapEditorLines[at].lua)) at++;
    int id = mapEditorLineId(at);
    if (id < 0) {
        refuseApiCall(caller, "addMapEditorLine", "no_free_id", "label=%s lines=%d", label, mapEditorLineCount);
        return -1;
    }
    if (at == mapEditorLineCount && !growList((void **)&mapEditorLines, &mapEditorLineCapacity, mapEditorLineCount + 1, sizeof mapEditorLines[0])) {
        refuseApiCall(caller, "addMapEditorLine", "out_of_memory", "label=%s", label);
        return -1;
    }
    if (at == mapEditorLineCount) mapEditorLineCount++;
    MapEditorLine *line = &mapEditorLines[at];
    noteApiCut(caller, "addMapEditorLine", "label", label, MAP_EDITOR_LINE_LABEL_MAX);
    noteApiCut(caller, "addMapEditorLine", "tooltip", tip ? tip : "", MAP_EDITOR_LINE_TIP_MAX);
    snprintf(line->label, sizeof line->label, "%.63s", label);
    snprintf(line->tip, sizeof line->tip, "%.255s", tip ? tip : "");
    line->lua = lua;
    char owner[MAX_PATH];
    const char *ownerField = apiCallerName(caller, owner, sizeof owner);
    writeLog("map_editor_line_added", "%s=%s label=%s id=%d", ownerField, owner, line->label, id);
    return id;
}

static void (*nextMapEditor)(void);
static void loadScriptsBeforeMapEditor(void) {
    if (!startupFinished) {
        writeLog("map_editor_before_menu", "menu_frames=%d", menuFrames);
        finishStartup();
    }
    nextMapEditor();
}

static int (*nextBattleEditorWait)(int, int);
static int loadScriptsAtBattleEditorFrame(int block, int mode) {
    if (!startupFinished) {
        writeLog("battle_editor_before_menu", "menu_frames=%d", menuFrames);
        finishStartup();
    }
    return nextBattleEditorWait(block, mode);
}

static void installMapEditorHooks(void) {
    char owner[64];
    moduleFileName((void *)gateMapEditorDraw, owner, sizeof owner);
    const WrapPlace outermost = {.priority = WRAP_PRIORITY_DEFAULT, .layer = WRAP_LAYER_OUTERMOST};
    int line = wrapSite(SITE_MAP_EDITOR_TOOLBOX_LINE, (void *)drawMapEditorToolboxLines, (void **)&nextToolboxLine);
    int wait = insertWrap(SITE_MAP_EDITOR_WAIT, (void *)dispatchMapEditorLineClick, (void **)&nextMapEditorWait, outermost, owner, NULL);
    int draw = insertWrap(SITE_MAP_EDITOR_DRAW, (void *)gateMapEditorDraw, (void **)&nextMapEditorDraw, outermost, owner, NULL);
    int editor = insertWrap(SITE_MAP_EDITOR, (void *)loadScriptsBeforeMapEditor, (void **)&nextMapEditor, outermost, owner, NULL);
    int battleEditor = insertWrap(SITE_BATTLE_EDITOR_WAIT, (void *)loadScriptsAtBattleEditorFrame, (void **)&nextBattleEditorWait, outermost, owner, NULL);
    int mapFrame = insertWrap(SITE_MAP_SCREEN_WAIT, (void *)markMapScreenFrame, (void **)&nextMapScreenFrame,
                              (WrapPlace){.priority = INT_MIN}, owner, NULL);
    int battleFrame = insertWrap(SITE_BATTLE_WAIT, (void *)markBattleFrame, (void **)&nextBattleFrame,
                                 (WrapPlace){.priority = INT_MIN}, owner, NULL);
    writeLog("map_editor_hooks_installed", "toolbox_line=%d wait=%d draw=%d editor=%d map_frame=%d battle_frame=%d battle_editor=%d", line, wait, draw,
             editor, mapFrame, battleFrame, battleEditor);
}

// ---- The map view ---------------------------------------------------------------------------------
typedef struct {
    double zoom, cameraX, cameraY, originX, originY;
    int screenW, screenH, plane, planeX, planeY, planeW, planeH, firstX, lastX, firstY, lastY;
} MapView;

static int mapViewFor(double zoom, double cameraX, double cameraY, int screenW, int screenH, int planeX, int planeY,
                      int planeW, int planeH, MapView *out) {
    if (!(zoom > 0) || !isfinite(zoom) || !isfinite(cameraX) || !isfinite(cameraY) || screenW <= 0 || screenH <= 0) return 0;
    MapView v = {.zoom = zoom, .cameraX = cameraX, .cameraY = cameraY, .screenW = screenW, .screenH = screenH,
                 .planeX = planeX, .planeY = planeY, .planeW = planeW, .planeH = planeH};
    v.originX = screenW / 2 - cameraX * zoom;
    v.originY = screenH / 2 + (cameraY + 1) * zoom;
    double firstX = floor(-v.originX / zoom), lastX = ceil((screenW - v.originX) / zoom) - 1;
    double firstY = floor((v.originY - screenH) / zoom), lastY = ceil(v.originY / zoom) - 1;
    v.firstX = (int)fmin(fmax(firstX, planeX), (double)planeX + planeW);
    v.lastX = (int)fmax(fmin(lastX, (double)planeX + planeW - 1), (double)planeX - 1);
    v.firstY = (int)fmin(fmax(firstY, planeY), (double)planeY + planeH);
    v.lastY = (int)fmax(fmin(lastY, (double)planeY + planeH - 1), (double)planeY - 1);
    *out = v;
    return 1;
}

static int currentMapView(MapView *out) {
    int plane = G32(RVA_MAP_VIEW_PLANE), last = G32(RVA_LAST_PLANE);
    if (plane < 0 || plane > last || plane >= planeTableRecords()) return 0;
    const unsigned char *record = planeRecord(plane);
    int ok = mapViewFor(*(float *)GAME_PTR(RVA_MAP_ZOOM), *(float *)GAME_PTR(RVA_MAP_CAMERA_X), *(float *)GAME_PTR(RVA_MAP_CAMERA_Y),
                        G32(RVA_SCREEN_W), G32(RVA_SCREEN_H), *(const int *)(record + PLANE_X), *(const int *)(record + PLANE_Y),
                        *(const int *)(record + PLANE_W), *(const int *)(record + PLANE_H), out);
    out->plane = plane;
    return ok;
}

// ---- Drawing at UI coordinates ----------------------------------------------------------------------
static void *glImport(uintptr_t rva) {
#ifdef __APPLE__
    return GAME_PTR(rva);
#else
    return *(void **)GAME_PTR(rva);
#endif
}
#define GL_IMPORT(type, rva) ((type)glImport(rva))
#define GL_VERTEX_ARRAY 0x8074
#define GL_FLOAT_TYPE   0x1406
#define GL_LINES_MODE   1
#define GL_TRIANGLE_FAN_MODE 6
#define GL_TRIANGLE_STRIP_MODE 5

static float uiScaleX(void) { return G32(RVA_SCREEN_W) > 0 ? (float)G32(RVA_WINDOW_W) / (float)G32(RVA_SCREEN_W) : 1.0f; }
static float uiScaleY(void) { return G32(RVA_SCREEN_H) > 0 ? (float)G32(RVA_WINDOW_H) / (float)G32(RVA_SCREEN_H) : 1.0f; }

#define STRAIGHT_LINE_BOXES 3
static int straightLineBoxes(float x1, float y1, float x2, float y2, float width,
                             float corners[STRAIGHT_LINE_BOXES][8], float shares[STRAIGHT_LINE_BOXES]) {
    int across = y1 == y2;
    if (x1 != x2 && !across) return 0;
    float from = (across ? y1 : x1) - floorf(width / 2), to = from + width;
    float first = floorf(from), last = ceilf(to);
    float spans[STRAIGHT_LINE_BOXES][3];
    int n = 0;
    if (last - first <= 1) {
        spans[n][0] = first, spans[n][1] = first + 1, spans[n++][2] = to - from;
    } else {
        spans[n][0] = first, spans[n][1] = first + 1, spans[n++][2] = first + 1 - from;
        if (last - 1 > first + 1) spans[n][0] = first + 1, spans[n][1] = last - 1, spans[n++][2] = 1;
        spans[n][0] = last - 1, spans[n][1] = last, spans[n++][2] = to - (last - 1);
    }
    for (int i = 0; i < n; i++) {
        float lo = spans[i][0], hi = spans[i][1];
        float acrossBox[8] = {x1, lo, x2, lo, x2, hi, x1, hi}, upBox[8] = {lo, y1, hi, y1, hi, y2, lo, y2};
        memcpy(corners[i], across ? acrossBox : upBox, sizeof acrossBox);
        shares[i] = spans[i][2];
    }
    return n;
}

static void drawUiLine(float x1, float y1, float x2, float y2, float r, float g, float b, float alpha, float width) {
    float sx = uiScaleX(), sy = uiScaleY();
    float points[4] = {x1 * sx, y1 * sy, x2 * sx, y2 * sy};
    float boxes[STRAIGHT_LINE_BOXES][8], shares[STRAIGHT_LINE_BOXES];
    int count = straightLineBoxes(points[0], points[1], points[2], points[3], width, boxes, shares);
    GAME_FN(void (*)(int, int), RVA_GL_STATE)(0, GL_STATE_LINES);
    GL_IMPORT(void (*)(unsigned), RVA_GL_ENABLE_CLIENT_STATE)(GL_VERTEX_ARRAY);
    for (int i = 0; i < count; i++) {
        GL_IMPORT(void (*)(float, float, float, float), RVA_GL_COLOR4F)(r, g, b, alpha * shares[i]);
        GL_IMPORT(void (*)(int, unsigned, int, const void *), RVA_GL_VERTEX_POINTER)(2, GL_FLOAT_TYPE, 0, boxes[i]);
        GL_IMPORT(void (*)(unsigned, int, int), RVA_GL_DRAW_ARRAYS)(GL_TRIANGLE_FAN_MODE, 0, 4);
    }
    if (!count) {
        GL_IMPORT(void (*)(float), RVA_GL_LINE_WIDTH)(width);
        GL_IMPORT(void (*)(float, float, float, float), RVA_GL_COLOR4F)(r, g, b, alpha);
        GL_IMPORT(void (*)(int, unsigned, int, const void *), RVA_GL_VERTEX_POINTER)(2, GL_FLOAT_TYPE, 0, points);
        GL_IMPORT(void (*)(unsigned, int, int), RVA_GL_DRAW_ARRAYS)(GL_LINES_MODE, 0, 2);
    }
    GL_IMPORT(void (*)(unsigned), RVA_GL_DISABLE_CLIENT_STATE)(GL_VERTEX_ARRAY);
}

static void drawUiRect(float x, float y, float w, float h, float r, float g, float b, float alpha) {
    float sx = uiScaleX(), sy = uiScaleY();
    float corners[8] = {x * sx, y * sy, (x + w) * sx, y * sy, (x + w) * sx, (y + h) * sy, x * sx, (y + h) * sy};
    GAME_FN(void (*)(int, int), RVA_GL_STATE)(0, GL_STATE_LINES);
    GL_IMPORT(void (*)(unsigned), RVA_GL_ENABLE_CLIENT_STATE)(GL_VERTEX_ARRAY);
    GL_IMPORT(void (*)(float, float, float, float), RVA_GL_COLOR4F)(r, g, b, alpha);
    GL_IMPORT(void (*)(int, unsigned, int, const void *), RVA_GL_VERTEX_POINTER)(2, GL_FLOAT_TYPE, 0, corners);
    GL_IMPORT(void (*)(unsigned, int, int), RVA_GL_DRAW_ARRAYS)(GL_TRIANGLE_FAN_MODE, 0, 4);
    GL_IMPORT(void (*)(unsigned), RVA_GL_DISABLE_CLIENT_STATE)(GL_VERTEX_ARRAY);
}

#define UI_PI 3.14159265f
#define UI_ARC_STEPS 12

static void drawUiShape(unsigned mode, const float *points, int count, float r, float g, float b, float alpha) {
    GAME_FN(void (*)(int, int), RVA_GL_STATE)(0, GL_STATE_LINES);
    GL_IMPORT(void (*)(unsigned), RVA_GL_ENABLE_CLIENT_STATE)(GL_VERTEX_ARRAY);
    GL_IMPORT(void (*)(float, float, float, float), RVA_GL_COLOR4F)(r, g, b, alpha);
    GL_IMPORT(void (*)(int, unsigned, int, const void *), RVA_GL_VERTEX_POINTER)(2, GL_FLOAT_TYPE, 0, points);
    GL_IMPORT(void (*)(unsigned, int, int), RVA_GL_DRAW_ARRAYS)(mode, 0, count);
    GL_IMPORT(void (*)(unsigned), RVA_GL_DISABLE_CLIENT_STATE)(GL_VERTEX_ARRAY);
}

static void drawUiHalfDisc(float x, float y, float radius, int facing, float r, float g, float b, float alpha) {
    float sx = uiScaleX(), sy = uiScaleY(), points[2 * (2 * UI_ARC_STEPS + 2)];
    int n = 0;
    points[n++] = x * sx, points[n++] = y * sy;
    for (int i = 0; i <= 2 * UI_ARC_STEPS; i++) {
        float a = UI_PI / 2 + (facing < 0 ? 0 : UI_PI) + UI_PI * (float)i / (float)(2 * UI_ARC_STEPS);
        points[n++] = (x + radius * cosf(a)) * sx, points[n++] = (y + radius * sinf(a)) * sy;
    }
    drawUiShape(GL_TRIANGLE_FAN_MODE, points, n / 2, r, g, b, alpha);
}

static void drawUiQuarterRing(float x, float y, float radius, float from, float width, float r, float g, float b, float alpha) {
    float sx = uiScaleX(), sy = uiScaleY(), points[4 * (UI_ARC_STEPS + 1)];
    int n = 0;
    for (int i = 0; i <= UI_ARC_STEPS; i++) {
        float a = from + UI_PI / 2 * (float)i / (float)UI_ARC_STEPS, c = cosf(a), s = sinf(a);
        points[n++] = x * sx + (radius * sx + width / 2) * c, points[n++] = y * sy + (radius * sy + width / 2) * s;
        points[n++] = x * sx + (radius * sx - width / 2) * c, points[n++] = y * sy + (radius * sy - width / 2) * s;
    }
    drawUiShape(GL_TRIANGLE_STRIP_MODE, points, n / 2, r, g, b, alpha);
}

static void drawUiText(float x, float y, float size, const char *text, float r, float g, float b, float alpha) {
    float sx = uiScaleX(), sy = uiScaleY();
    GAME_FN(void (*)(const char *, float, float, float, int, float, float, float, float, const char *), RVA_RENDER_TEXT)(
        (const char *)GAME_PTR(RVA_STR_GUIFONT), x * sx, y * sy, size * sy * DRAW_TEXT_SIZE_SCALE, G32(RVA_TEXT_RENDER_FLAGS), r, g, b,
        alpha, text);
}

#define UI_SPRITE_FLAGS 4
static void drawUiSprite(int kind, int sprite, float x, float y, float size) {
    GL_IMPORT(void (*)(float, float, float, float), RVA_GL_COLOR4F)(1.0f, 1.0f, 1.0f, 1.0f);
    GAME_FN(void (*)(int, int, int, float, float, float, float, float), RVA_SPRITE_DRAW_SCALED)(kind, sprite, UI_SPRITE_FLAGS, x, y, size,
                                                                                              size, 1.0f);
}
