#define COE5SE_RAW_ADDRESSES
#include "common.h"
#include "build_path.h"
#include "jazzy_api.h"
#include "graphics/graphics.h"
static int settingDefaultHere(const char *mod, const char *name, int declared);
static void noteGraphicsVendorAtMenu(void);
#define USER_DIR_FROM_INCLUDER
#include "approvals.h"
#include "auto_enable.h"
#include "loader_start.h"
#include "settings_files.h"

static int userDirFollowsGame = -1;
static const char *userDir(void) {
    if (userDirFollowsGame < 0) {
        HMODULE loader = GetModuleHandleA(LOADER_DLL_NAME);
        const char *(*loaderUserDir)(void) = loader ? (const char *(*)(void))(void *)GetProcAddress(loader, "coe5seUserDir") : NULL;
        int (*followsGame)(void) = loader ? (int (*)(void))(void *)GetProcAddress(loader, "coe5seUserDirFollowsGame") : NULL;
        const char *dir = loaderUserDir ? loaderUserDir() : NULL;
        userDirFollowsGame = followsGame ? followsGame() != 0 : 1;
        if (dir && dir[0]) snprintf(userDirPath, sizeof userDirPath, "%s", dir);
        else if (!legacyUserDir(userDirPath, sizeof userDirPath)) snprintf(userDirPath, sizeof userDirPath, "%s", USER_DIR_FALLBACK);
    }
    const char *game = gameBase ? (const char *)GAME_PTR(RVA_USER_DIR) : "";
    if (userDirFollowsGame && game[0]) return game;
    return userDirPath;
}
#include "c5m_words.h"
#include "setting_rules.h"
#include "mod_order.h"
#include <limits.h>
#include <stdlib.h>
#ifdef __APPLE__
#include <CoreFoundation/CoreFoundation.h>
#include <crt_externs.h>
#include <mach-o/loader.h>
#include <spawn.h>
#endif

typedef unsigned long long u64;

static PRINTF_FORMAT(4, 5) void appendText(char *text, size_t size, size_t *n, const char *fmt, ...) {
    if (*n >= size - 1) return;
    va_list ap;
    va_start(ap, fmt);
    int wrote = vsnprintf(text + *n, size - *n, fmt, ap);
    va_end(ap);
    if (wrote > 0) *n = *n + (size_t)wrote < size - 1 ? *n + (size_t)wrote : size - 1;
}

static int okBox(const char *title, const char *text) {
    return messageBox(title, text, "Ok", "", 0, UI_KEY_ENTER, 0);
}
static void okBoxOrLog(const char *title, const char *text);

// ---- The log, as the player sees it named --------------------------------------------------------
#define LOG_SHOWN_PATH_FOR(sep) LOG_FOLDER sep LOG_FILE
#define LOG_SHOWN_PATH          LOG_SHOWN_PATH_FOR(LOG_PATH_SEP)
#define LEFT_OUT_MORE_FORMAT(log) "...and %d more. See " log "."
#define LEFT_OUT_MORE_SIZE        80

// ---- Refusals ----------------------------------------------------------------------------------
#define MAX_REFUSALS_SEEN 128
static unsigned int refusalsSeen[MAX_REFUSALS_SEEN];
static unsigned int refusalSeenCount;

static HMODULE callingPlugin(void *returnAddress);
static HMODULE moduleOf(const void *address);
static int isCoe5seCode(const void *address);
static int runsInNetworkGames(const void *address);
typedef enum { GATE_NONE, GATE_ANY_NETWORK, GATE_OFFICIAL_ONLY, GATE_KINDS } GateKind;
static void noteSpellPathsNetworkGame(const char *from);
static const char *runningLuaMod(void);
static PRINTF_FORMAT(4, 5) void refuseLuaCall(const char *mod, const char *call, const char *reason, const char *fmt, ...);
static int isScriptObserver(const void *fn);
static void showLuaNotices(void);
static void logHeaderEnd(void);

static void logRefusal(const char *event, const char *call, const char *modField, const char *mod,
                       const char *reason, const char *fmt, va_list ap) {
    char fields[512], line[768];
    vsnprintf(fields, sizeof fields, fmt, ap);
    snprintf(line, sizeof line, "call=%s %s=%s reason=%s %s", call, modField, mod, reason, fields);
    unsigned int hash = 2166136261u;
    for (const char *c = line; *c; c++) hash = (hash ^ (unsigned char)*c) * 16777619u;
    unsigned int seen = refusalSeenCount < MAX_REFUSALS_SEEN ? refusalSeenCount : MAX_REFUSALS_SEEN;
    for (unsigned int i = 0; i < seen; i++)
        if (refusalsSeen[i] == hash) return;
    refusalsSeen[refusalSeenCount++ % MAX_REFUSALS_SEEN] = hash;
    writeLogWarning(event, "%s", line);
}

static const char *apiCallerName(void *caller, char *out, size_t size) {
    char path[MAX_PATH] = "?";
    HMODULE m = callingPlugin(caller);
    if (m) GetModuleFileNameA(m, path, sizeof path);
    const char *dll = strrchr(path, PATH_SEP[0]);
    const char *luaMod = m && isCoe5seCode((void *)m) ? runningLuaMod() : NULL;
    snprintf(out, size, "%s", luaMod ? luaMod : dll ? dll + 1 : path);
    return luaMod ? "mod" : "dll";
}

static void logApiCall(const char *event, void *caller, const char *call, const char *reason, const char *fmt, va_list ap) {
    char name[MAX_PATH];
    const char *field = apiCallerName(caller, name, sizeof name);
    logRefusal(event, call, field, name, reason, fmt, ap);
}

static PRINTF_FORMAT(4, 5) void refuseApiCall(void *caller, const char *call, const char *reason, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    logApiCall("api_refused", caller, call, reason, fmt, ap);
    va_end(ap);
}

static PRINTF_FORMAT(3, 4) void logApiCut(void *caller, const char *call, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    logApiCall("api_cut", caller, call, "too_long", fmt, ap);
    va_end(ap);
}

static void noteApiCut(void *caller, const char *call, const char *field, const char *text, int max) {
    if (strlen(text) <= (size_t)max) return;
    logApiCut(caller, call, "%s=%.80s max=%d", field, text, max);
}

#define REFUSE_API(value, call, reason, ...) \
    (refuseApiCall(__builtin_return_address(0), call, reason, __VA_ARGS__), (value))

static int menuFrames;
static int startupFinished;
static float *menuBgAlpha;
static float *menuFadeTimer;

#define COE5SE_PAGE_TITLE "CoE5SE"

static void coe5sePageScreen(void);
static void readUnreadSettingsFiles(void);
static unsigned int settingsPassCount(void);
static void rereadSettingsWithoutPass(unsigned int before);
static void popupSettingErrors(void);
static void noteModLine(const char *mod, int level);
static int startsC5mBlock(const char *line, size_t len);
static int refusedRitualLine(const char *line, size_t len, int mod, int level);
static void popupRitualsLeftOut(void);
static void drawRitualsLeftOut(void);
static int refusedTableLine(const char *line, size_t len, int mod, int level);
static void popupTablesLeftOut(void);
static void drawTablesLeftOut(void);
static int spellLineHook(const char *line, size_t len, int mod, int level);
static void *beginContentOriginLine(const char *line, int mod, int level);
static void endContentOriginLine(void *token);
static void contentOriginsBeforePass(int level);
static void resetContentOriginPaths(void);
static void noteContentOriginPath(int path, int mod, int created);
static void noteContentOriginSpell(int spell, int mod, int created);
static int healArmyLineHook(const char *line, size_t len, const char *args, int mod, int level);
static void healArmyReset(void);
static void healArmyBlockStored(int slot);
static void healArmyDropPending(void);
static void healArmyBeforePass(void);
static void copyHealArmyRules(int item, int source, int target);
static void clearHealArmyRules(int item, int record);
static int indestructibleLine(int item, int on, int mod);
static void indestructibleBeforePass(int level);
static void indestructibleCopy(int source, int target);
static void indestructibleClear(int item);
static int setItemSpellPath(int item, int level, int path);
static void itemSpellPathsBeforePass(int level);
static void itemSpellPathsCopy(int source, int target);
static void itemSpellPathsClear(int item);
static void keptItemsBefore(int unit, short kept[20]);
static void keptItemsAfter(int unit, const short kept[20]);
static const char *spellPathLineHook(const char *line, size_t len, int mod, int level);
static const char *offsetNameLineHook(const char *line, size_t len, int mod, int level);
static int declinedOffsetNameLine(const char *line, size_t len, int level);
static const char *nameListLineHook(const char *line, size_t len, int mod, int level);
static int declinedNameListLine(const char *line, size_t len, int level);
static const char *planeWordLineHook(const char *line, size_t len, int mod, int level);
static int declinedPlaneLine(const char *line, size_t len, int mod, int level);
static const char *planeNameEventLine(const char *line, int level, const char *mod);
static int declinedPlaneEventLine(const char *line);
static void planeWordsBeforePass(int level);
static void planeWordsAfterPass(int level);
static const char *factionWordLineHook(const char *line, size_t len, int mod, int level);
static void factionWordsBeforePass(int level);
static void factionWordsAfterPass(int level);
static void refuseUnknownFactionPlanes(void);
static void refuseFactionPlanesAfterScripts(int level);
static void applyLoadedSavePlanes(int level);
static void applyLoadedSaveFactions(int level);
static const char *factionNameLineHook(const char *line, size_t len, int mod, int level);
static const char *factionNameEventLine(const char *line, int level, const char *mod);
static int declinedFactionNameLine(const char *line, size_t len);
static void factionNamesBeforePass(int level);
static void resolveFactionNames(int level);
static void clearLuaPlaneTints(int level);
static const char *terrainLooksLineHook(const char *line, size_t len, int mod, int level);
static const char *spritePackLineHook(const char *line, size_t len, int mod, int level);
static int declinedSpritePackLine(const char *line, size_t len, int mod, int level);
static int declinedTerrainLooksLine(const char *line, size_t len, int mod, int level);
static void terrainLooksBeforePass(int level);
static void terrainLooksAfterPass(int level);
static void forestWordsBeforePass(int level);
static void forestWordsAfterPass(int level);
static const char *battleMapLineHook(const char *line, size_t len, int mod, int level);
static int declinedBattleMapLine(const char *line, size_t len, int mod, int level);
static void battleMapsBeforePass(int level);
static void battleMapsAfterPass(int level);
static void transportsAfterPass(int level);
static int unitBattleCell(int unit, int *x, int *y);
static unsigned char *battleCell(int x, int y);
static const char *moveUnitBattleCell(int unit, int x, int y);
static const char *writeUnitItem(int unit, int position, int item);
static void popupMissingPlanes(void);
static int settingLineHook(const char *line, size_t len, int mod, int level);
static int eventLogicLine(const char *line, int level);
static void eventLogicAfterLine(const char *line, int level);
static int isEventLogicWord(const char *line);
static int declinedSpellPathLine(const char *word, int mod, int level);
static int declinedSpellLine(const char *word, int mod, int level);
static int flagOffLineHook(const char *line, size_t len, int mod, int level);
static int weaponTraitLineHook(const char *line, size_t len, int level);
static void weaponTraitsBeforePass(int level);
static int copystatsCarrySource(const char *line, int level);
static void carryCopiedMonsterWords(int source, int mod);
static int copystatsItemCarrySource(const char *line, int level);
static void carryCopiedItemWords(int source, int mod);
static int copyMonsterFactionRefs(int source, int target);
static int copyMonsterReformBanishRefs(int source, int target);
static int copyItemReformBanishRefs(int source, int target);
static void reformBanishBeforePass(int level);
static void findReformBanishSlots(void);
static void resolveReformBanishPlanes(int planesKnown);
static unsigned reformPlaneCardLine(int unit);
static const char *growthLineHook(const char *line, size_t len, int mod, int level);
static void growthWordsBeforePass(int level);
static void clearMonsterGrowth(int monster);
static int copyMonsterGrowth(int source, int target);
static int copyritualCarrySource(const char *line, int level);
static void carryCopiedRitualWords(int source, int mod);
static void clearspecLineHook(const char *line, int level);
static int itemWordLineHook(const char *line, size_t len, int mod, int level);
static int declinedItemWordLine(const char *line, size_t len, int mod, int level);
static int itemSpellPathLine(const char *line, size_t len, int mod, int level);
static void battleTokenLineHook(const char *line, size_t len, int level);
static int battlesizeWidth(int monster);
static int battlesizeHeight(int monster);
static int battleTokenReach(void);
static void battleTokenSizesBeforePass(int level);
static void battleTokenSizesAfterPass(int level);
static void ritualWordsAfterPass(int level);
static void itemScryBeforePass(int level);
static void itemScryAfterPass(int level);
static const char *corpseWordLineHook(const char *line, size_t len, int mod, int level);
static int corpseEventLine(const char *line, int level);
static void corpseWordsBeforePass(int level);
static const char *afflictionWordLineHook(const char *line, size_t len, int mod, int level);
static int afflictionEventLine(const char *line, int level, const char *mod);
static void afflictionWordsBeforePass(int level);
static int declinedAfflictionLine(const char *line, size_t len, int mod, int level);
static int isNamedAfflictionEventLine(const char *line);
static void copyAffresRules(int item, int source, int target);
static const char *blessPoolLineHook(const char *line, size_t len, int mod, int level);
static int declinedBlessPoolLine(const char *line, size_t len);
static void blessPoolsBeforePass(int level);
static void blessPoolsAfterPass(int level);
static void clearAffresRules(int item, int record);
static void copyMonsterUniqueGroup(int source, int target);
static void clearMonsterUniqueGroup(int monster);
static void uniqueGroupsBeforePass(int level);
static int countsAsNamedUnique(int monster, const unsigned char *record, const char *name);
static void commanderCastsBeforePass(int level);
static void ritualMenusBeforePass(int level);
static void itemSlotsBeforePass(int level);
static void keepWeaponsBeforePass(int level);
static void copyMonsterKeepsWeapons(int source, int target);
static void clearMonsterKeepsWeapons(int monster);
static void carryWordsBeforePass(int level);
static void copyMonsterCarryWords(int source, int target);
static void clearMonsterCarryWords(int monster);
#define FOREST_MOVE_WORD "forest"
#define JUNGLE_MOVE_WORD "jungle"
enum { MOVE_WORD_FOREST, MOVE_WORD_JUNGLE, MOVE_WORD_COUNT };
enum { MOVE_WORD_MONSTER, MOVE_WORD_ITEM };
#define MOVE_WORD_PLACE(word, kind) ((word) * 2 + (kind))
static int moveWordLineHook(const char *line, size_t len, int mod, int level);
static void moveWordsClearLineHook(const char *line, size_t len, int level);
static void moveWordsBeforePass(int level);
static void copyMoveWords(int kind, int source, int target);
static int moveWordNumber(const char *word);
static int moveWordOf(int word, int kind, int index);
static int setMoveWord(int word, int kind, int index, int on);
static unsigned moveWordCardLines(int unit, int item);
static void addMoveWordTraitLines(void);
static int squareMoveCostThroughSite(int commander, int x, int y, int flag);
static void transportWordsBeforePass(int level);
static void copyTransportWords(int source, int target);
static void clearTransportWords(int monster);
static void corpseWordsAfterPass(int level);
static const char *killWordLineHook(const char *line, size_t len, int mod, int level);
static void killWordsBeforePass(int level);
static void killWordsAfterPass(int level);
static void noExplodeLineHook(const char *line, size_t len, int mod, int level);
static void aiClassLineHook(const char *line, size_t len, int mod, int level);
static void aiClassBeforePass(int level);
static void aiClassAfterPass(int level);
static void classWordsBeforePass(int level);
static void classWordsAfterPass(int level);
static void aiClassInit(void);
static const char *classNameLineHook(const char *line, size_t len, int mod, int level);
static void noExplodeAfterPass(int level);
static void noExplodeBeforePass(int level);
static void beamWidthBeforePass(int level);
static void beamWidthTextLine(int weapon);
static void minRangeBeforePass(int level);
static void minRangeTextLine(int weapon);
static int minRangeOf(int weapon);
static int setMinRange(int weapon, int squares);
static void chainBeforePass(int level);
static void chainTextLine(int weapon);
static int chainOf(int weapon);
static void clearChainWords(int weapon);
static int chainFieldOf(int weapon, int field);
static int setChainField(int weapon, int field, int value);
static int chainFieldInRange(int field, long long value);
static int chainWordField(const char *word, int *value);
static void lookColorBeforePass(int level);
static int beamFlyDraws(int index);
static void recBonusLineHook(const char *line, size_t len, int mod, int level);
static void recBonusBeforePass(int level);
static int terrainRecruitLineHook(const char *line, size_t len, int mod, int level);
static int recFlagLineHook(const char *line, size_t len, int mod, int level);
static void terrainRecruitsBeforePass(int level);
static int declinedTerrainRecruitLine(const char *line, size_t len, int mod, int level);
static int recBonusOfferCopy(int player, const unsigned char *record, unsigned char *copy);
static struct RecBonusRoll { const unsigned char *record, *rolled; int unitsTried, unitsHooked; } recBonusRoll;
static void recBonusAfterRoll(int player, const unsigned char *record, const unsigned char *copy, int entryBefore);
static int declinedFlagOffLine(const char *line);
static void finishSpellBlock(void);
static unsigned int spellPassCount(void);
static void drawSpellProblems(void);
static void popupSpellProblems(void);
static void spellsAfterPass(int level, unsigned int passesBefore);
static void spellsAfterModsScreen(unsigned int passesBefore);
static void dropSpellsOfDisabledMods(void);
static void modDisplayName(const char *mod, char *out, size_t size);
static void readLoadOrder(int logIt);
static void drawModRequirements(void);
static void drawCustomPlaneProblems(void);
static const char *pluginModVersion(const char *pluginPath);
static void warnModsMissingPlugins(void);
static void offerStubUpdate(void);
static int listModsMissingPlugins(int logIt);
static void drawModsMissingPlugins(int count);
static int (*nextMainMenuWait)(int, int);
static int mainMenuWaiting;
static int previewWorldAsked(void);
static void dropUnusedPreviewAsk(void);
static int previewFieldTakesEvent(const void *event);
static int testFieldTextTakesEvent(const void *event);
static void resetTestFieldText(void);
static int testFieldTextPollReady;
#define PREVIEW_EDIT_ADDS_MAX 16
static int previewEditsArmed(int level);
static const char *previewEditAtPass(const char *line, int mod, int *off, int *adds, int *addCount);
static void previewRunAddedLine(int edit, int mod, int level);
static int previewSkipsUnknownWords(void);
static void previewNoteSkippedWord(const char *word, int mod, int level);
static void previewEditsAfterPass(void);
static PRINTF_FORMAT(4, 5) void refuseC5mLine(const char *word, const char *mod, const char *reason, const char *fmt, ...);
static int runLuaCallback(int i, int wantResult, int fallback);
static int runLuaVisible(int i);
static int luaHidesReadTip(void);

#define MAIN_BUTTON_FIRST_ID 780
#define MORE_BUTTON_ID       779
#define MORE_LABEL           "More"
typedef struct { char label[48]; void (*onClick)(void); int lua, afterId; } MainButton;
static MainButton *mainButtons;
static int mainButtonCount, mainButtonCapacity;

static int addMainMenuButtonFor(void *caller, const char *label, void (*onClick)(void), int lua, int afterId) {
    if (!label || !label[0]) {
        refuseApiCall(caller, "addMainMenuButton", "no_label", "after=%d", afterId);
        return 0;
    }
    if (!onClick && lua < 0) {
        refuseApiCall(caller, "addMainMenuButton", "no_callback", "label=%s", label);
        return 0;
    }
    if (!growList((void **)&mainButtons, &mainButtonCapacity, mainButtonCount + 1, sizeof mainButtons[0])) {
        refuseApiCall(caller, "addMainMenuButton", "out_of_memory", "label=%s", label);
        return 0;
    }
    MainButton *b = &mainButtons[mainButtonCount++];
    noteApiCut(caller, "addMainMenuButton", "label", label, (int)sizeof b->label - 1);
    snprintf(b->label, sizeof b->label, "%.47s", label);
    b->onClick = onClick;
    b->lua = lua;
    b->afterId = afterId;
    char owner[MAX_PATH];
    const char *ownerField = apiCallerName(caller, owner, sizeof owner);
    writeLog("main_menu_button_added", "%s=%s label=%s after=%d", ownerField, owner, label, afterId);
    return 1;
}

static int apiAddMainMenuButtonAfter(const char *label, void (*onClick)(void), int afterId) {
    return addMainMenuButtonFor(__builtin_return_address(0), label, onClick, -1, afterId);
}

static int apiAddMainMenuButton(const char *label, void (*onClick)(void)) {
    return addMainMenuButtonFor(__builtin_return_address(0), label, onClick, -1, -1);
}

static void runMainButton(int i) {
    writeLog("main_menu_button_clicked", "label=%s", mainButtons[i].label);
    if (mainButtons[i].lua >= 0) runLuaCallback(mainButtons[i].lua, 0, 0);
    else mainButtons[i].onClick();
}

#define HIDDEN_Y         (-1000.0f)
static const int **readTipHiders;
static int readTipHiderCount, readTipHiderCapacity;

static int apiHideMainMenuButton(int id, const int *hidden) {
    if (id != MAIN_MENU_READ_TIP) return REFUSE_API(0, "hideMainMenuButton", "not_hidable", "id=%d", id);
    if (!hidden) return REFUSE_API(0, "hideMainMenuButton", "no_value", "id=%d", id);
    for (int i = 0; i < readTipHiderCount; i++)
        if (readTipHiders[i] == hidden) return 1;
    if (!growList((void **)&readTipHiders, &readTipHiderCapacity, readTipHiderCount + 1, sizeof readTipHiders[0]))
        return REFUSE_API(0, "hideMainMenuButton", "out_of_memory", "id=%d", id);
    readTipHiders[readTipHiderCount++] = hidden;
    writeLog("main_menu_button_hidable", "id=%d plugins=%d", id, readTipHiderCount);
    return 1;
}

static int readTipHidden(void) {
    int hidden = luaHidesReadTip();
    for (int i = 0; i < readTipHiderCount && !hidden; i++)
        if (*readTipHiders[i]) hidden = 1;
    return hidden;
}

static const int VANILLA_MENU_IDS[] = {MAIN_MENU_START_NEW_GAME, 0, MAIN_MENU_LOAD_GAME, MAIN_MENU_NETWORK, MAIN_MENU_PREFERENCES,
                                       MAIN_MENU_MODS, MAIN_MENU_CREDITS, MAIN_MENU_READ_TIP, MAIN_MENU_QUIT};
#define VANILLA_BUTTONS  8
#define MENU_FIRST_Y     305
#define MENU_STEP        25.0f
#define MENU_X_OFFSET    80.0f
#define MENU_LABEL_SIZE  20.0f
#define MENU_BUTTON_W    160.0f
#define MENU_BG_INSET    5.0f
#define MENU_BG_DROP     1.0f

static int isVanillaMenuId(int id) {
    for (size_t i = 0; i < sizeof VANILLA_MENU_IDS / sizeof VANILLA_MENU_IDS[0]; i++)
        if (VANILLA_MENU_IDS[i] == id) return 1;
    return 0;
}

static int guiId(int slot) { return *(int *)(gameBase + RVA_GUI_TABLE + (size_t)slot * GUI_STRIDE); }

static void hideGuiSlot(int slot) {
    unsigned char *e = gameBase + RVA_GUI_TABLE + (size_t)slot * GUI_STRIDE;
    *(int *)e = 0;
    *(float *)(e + GUI_ELEMENT_Y) = HIDDEN_Y;
}
static void hideGuiId(int id) {
    int last = G32(RVA_GUI_LAST_SLOT);
    for (int slot = 0; slot <= last; slot++)
        if (guiId(slot) == id) hideGuiSlot(slot);
}

static int findQuitSlot(int before) {
    for (int q = before - 1; q >= 2 * (VANILLA_BUTTONS - 1); q--) {
        if (guiId(q) != MAIN_MENU_QUIT) continue;
        int known = 1;
        for (int s = q - 2 * (VANILLA_BUTTONS - 1); s < q && known; s += 2) known = isVanillaMenuId(guiId(s));
        if (known) return q;
    }
    return -1;
}

static int mainMenuRows(int screenH) {
    return screenH < MENU_FIRST_Y ? 1 : (screenH - MENU_FIRST_Y) / (int)MENU_STEP + 1;
}

typedef struct { int slot, id; float width; void *label; } MenuSlot;
static int arrangeMainMenu(const int *slots, const int *buttons, int count, int hide) {
    static MenuSlot *column, *saved;
    static int *order, *placed;
    static int columnCap, savedCap, orderCap, placedCap;
    int n = VANILLA_BUTTONS + count;
    if (!growList((void **)&column, &columnCap, n, sizeof column[0]) || !growList((void **)&saved, &savedCap, n, sizeof saved[0]) ||
        !growList((void **)&order, &orderCap, n, sizeof order[0]) || !growList((void **)&placed, &placedCap, count + 1, sizeof placed[0])) {
        static int logged;
        if (!logged) writeLogError("main_menu_arrange_failed", "reason=out_of_memory buttons=%d", count);
        logged = 1;
        return 0;
    }
    int quit = findQuitSlot(slots[0]);
    if (quit < 0) return 0;
    for (int v = 0; v < VANILLA_BUTTONS; v++) column[v].slot = quit - 2 * (VANILLA_BUTTONS - 1) + 2 * v;
    for (int k = 0; k < count; k++) column[VANILLA_BUTTONS + k].slot = slots[k];
    for (int i = 0; i < n; i++) {
        unsigned char *e = gameBase + RVA_GUI_TABLE + (size_t)column[i].slot * GUI_STRIDE;
        column[i].id = *(int *)e;
        column[i].width = *(float *)(e + GUI_ELEMENT_WIDTH);
        column[i].label = *(void **)(e + GUI_ELEMENT_LABEL);
    }
    int o = 0, hidden = -1;
    memset(placed, 0, sizeof placed[0] * (size_t)(count + 1));
    for (int v = 0; v < VANILLA_BUTTONS - 1; v++) {
        if (hide && column[v].id == MAIN_MENU_READ_TIP) { hidden = v; continue; }
        order[o++] = v;
        for (int k = 0; k < count; k++)
            if (buttons[k] >= 0 && mainButtons[buttons[k]].afterId == column[v].id) { order[o++] = VANILLA_BUTTONS + k; placed[k] = 1; }
    }
    for (int k = 0; k < count; k++)
        if (!placed[k]) order[o++] = VANILLA_BUTTONS + k;
    order[o++] = VANILLA_BUTTONS - 1;
    if (hidden >= 0) order[o++] = hidden;
    memcpy(saved, column, sizeof column[0] * (size_t)n);
    for (int i = 0; i < n; i++) {
        unsigned char *e = gameBase + RVA_GUI_TABLE + (size_t)column[i].slot * GUI_STRIDE;
        *(int *)e = saved[order[i]].id;
        *(float *)(e + GUI_ELEMENT_WIDTH) = saved[order[i]].width;
        *(void **)(e + GUI_ELEMENT_LABEL) = saved[order[i]].label;
    }
    if (hidden >= 0) {
        unsigned char *last = gameBase + RVA_GUI_TABLE + (size_t)column[n - 1].slot * GUI_STRIDE;
        *(int *)last = 0;
        *(float *)(last + GUI_ELEMENT_Y) = HIDDEN_Y;
    }
    return 1;
}

static void takeCodeModSnapshot(void);
static void loadLuaScripts(void);
static void loadLuaCommandsFiles(void);
static void logAllWrapOrders(void);
static void moreButtonsScreen(int first);

static int textLookedUp(const char *text);

static int drawMenuButton(int id, float x, float y, float fade, const char *text) {
    static char label[TRANSLATED_SIZE];
    if (textLookedUp(text)) snprintf(label, sizeof label, "%s", text);
    else translateText(text, label, sizeof label);
#ifdef __APPLE__
    int hint = G32(RVA_GUI_NEXT_SLOT);
    CALL_WITH_TEXT_LOOKED_UP(((DrawButtonFn)(gameBase + RVA_DRAW_BUTTON))(id, x, y, MENU_LABEL_SIZE, 0.0f, 0.0f, 0.0f, fade, "%s", label));
    return G32(RVA_GUI_NEXT_SLOT) != hint ? G32(RVA_GUI_NEXT_SLOT) - 1 : -1;
#else
    int slot;
    CALL_WITH_TEXT_LOOKED_UP(slot = (int)(long long)((DrawButtonFn)(gameBase + RVA_DRAW_BUTTON))(id, x, y, MENU_LABEL_SIZE, 0.0f, 0.0f, 0.0f, fade, "%s", label));
    return slot;
#endif
}

static void showAutoEnableNotice(void) {
    char notice[MAX_PATH];
    if (!coe5seUserFile(AUTO_ENABLE_NOTICE_FILE, notice, sizeof notice)) return;
    if (!autoEnableFileExists(notice)) return;
    int deleted = remove(notice) == 0;
    writeLog("coe5se_auto_enable_notice", "deleted=%d", deleted);
    okBox("CoE5SE: Enabled", "CoE5SE enabled automatically.\nCan be disabled on the Mods screen.");
}

typedef struct {
    float x, top, bgAlpha;
    int room;
    int shown, more;
    int count, moved;
} MenuColumn;

static void drawMenuColumn(MenuColumn *col) {
    int screenW = *(int *)(gameBase + RVA_SCREEN_W);
    int screenH = *(int *)(gameBase + RVA_SCREEN_H);
    col->x = (float)(screenW / 2) - MENU_X_OFFSET;
    col->top = (float)(screenH - MENU_FIRST_Y);

    char bgPath[MAX_PATH];
    int haveBg = buildPath(bgPath, sizeof bgPath, __func__, "%s/butt512x64w.tga", (const char *)(gameBase + RVA_DATA_DIR));

    col->bgAlpha = *menuBgAlpha;
    int hide = readTipHidden();
    col->room = mainMenuRows(screenH) - (VANILLA_BUTTONS - hide);
    if (col->room < 1) col->room = 1;
    col->more = mainButtonCount > col->room;
    col->shown = col->more ? col->room - 1 : mainButtonCount;
    int drawCount = col->shown + col->more;
    if (hide && drawCount == 0) hide = 0;
    static int *slots, *buttons, slotsCap, buttonsCap;
    int holderDrawn = 0;
    col->count = 0;
    if (growList((void **)&slots, &slotsCap, drawCount, sizeof slots[0]) &&
        growList((void **)&buttons, &buttonsCap, drawCount, sizeof buttons[0])) {
        for (int k = 0; k < drawCount; k++) {
            int button = k < col->shown ? k : -1;
            int holder = hide && k == drawCount - 1;
            float y = col->top - MENU_STEP * (float)(holder ? VANILLA_BUTTONS - 1 : VANILLA_BUTTONS + k);
            float fade = *menuFadeTimer - 4.0f - 0.5f * (float)k;
            if (!holder && haveBg)
                ((DrawImageFn)(gameBase + RVA_DRAW_IMAGE))(0, col->x - MENU_BG_INSET, y - MENU_BG_DROP, MENU_BUTTON_W, MENU_LABEL_SIZE,
                                                          1.0f, 1.0f, 1.0f, col->bgAlpha, "%s", bgPath);
            int slot = drawMenuButton(button >= 0 ? MAIN_BUTTON_FIRST_ID + button : MORE_BUTTON_ID, col->x, y, fade,
                                      button >= 0 ? mainButtons[button].label : MORE_LABEL);
            if (slot < 0) continue;
            holderDrawn |= holder;
            slots[col->count] = slot;
            buttons[col->count++] = button;
        }
    }
    col->moved = col->count && arrangeMainMenu(slots, buttons, col->count, holderDrawn);
    static int moreBefore = 0;
    if (col->more != moreBefore) {
        moreBefore = col->more;
        writeLog("main_menu_more", "on=%d rows=%d in_column=%d in_more=%d", col->more, col->room, col->shown,
                 mainButtonCount - col->shown);
    }
}

#ifdef __APPLE__
static long paddingLeft(void);
static long helperLeft(void);
#endif
static void takeStubLogTail(void) {
    char dir[MAX_PATH], gameLog[MAX_PATH];
    GetModuleFileNameA(NULL, dir, sizeof dir);
    char *slash = strrchr(dir, PATH_SEP[0]);
    if (!slash || !logPath[0]) return;
    *slash = '\0';
    if (!buildPath(gameLog, sizeof gameLog, __func__, "%s" PATH_SEP LOG_FILE, dir)) return;
    if (!strcmp(gameLog, logPath)) return;
    int moved = appendLogFileTo(gameLog, logPath);
    if (moved > 0) writeLog("stub_log_tail_moved", "from=game_folder to=" LOG_FOLDER);
    else if (moved < 0) writeLogWarning("stub_log_tail_left", "reason=move_failed path=%s", gameLog);
}

static void beginContentPass(void), endContentPass(void);
static void finishStartup(void) {
    if (startupFinished) return;
    takeStubLogTail();
    takeCodeModSnapshot();
    readLoadOrder(1);
    readUnreadSettingsFiles();
    loadLuaCommandsFiles();
    beginContentPass();
    loadLuaScripts();
    refuseUnknownFactionPlanes();
    logAllWrapOrders();
#ifdef __APPLE__
    writeLog("header_padding_left", "bytes=%ld stub_helper=%ld", paddingLeft(), helperLeft());
#endif
    logHeaderEnd();
    startupFinished = 1;
    endContentPass();
}

static void onFirstMenuFrame(const MenuColumn *col) {
    finishStartup();
    noteGraphicsVendorAtMenu();
    writeLog("menu_hook_first_frame", "screen_w=%d screen_h=%d x=%.1f top=%.1f bg_alpha=%.3f fade_timer=%.3f buttons=%d room=%d quit_moved=%d",
             *(int *)(gameBase + RVA_SCREEN_W), *(int *)(gameBase + RVA_SCREEN_H), col->x, col->top, col->bgAlpha, *menuFadeTimer,
             col->count, col->room, col->moved);
}

static void showLaunchNotices(void) {
    static int shown;
    if (shown) return;
    shown = 1;
    showAutoEnableNotice();
    offerStubUpdate();
    warnModsMissingPlugins();
}

#define MENU_NOTICE_WAIT_FRAMES 60
static int menuClickedFrames;
static int menuNoticesDue(int clicked) {
    if (!clicked) {
        menuClickedFrames = 0;
        return 1;
    }
    if (++menuClickedFrames < MENU_NOTICE_WAIT_FRAMES) return 0;
    menuClickedFrames = 0;
    writeLog("menu_notices_forced", "clicked=%d frames=%d", clicked, MENU_NOTICE_WAIT_FRAMES);
    return 1;
}

static int terrainDumpDue(void);
#define MAIN_MENU_MAP_EDITOR_ID 5
static int menuWaitHook(int a, int b) {
    MenuColumn col;
    drawMenuColumn(&col);
    if (menuFrames == 0) onFirstMenuFrame(&col);
    menuFrames++;
    dropUnusedPreviewAsk();
    previewEditsAfterPass();
    mainMenuWaiting++;
    int clicked = nextMainMenuWait(a, b);
    int button = 0;
    if (clicked == MORE_BUTTON_ID && col.more) {
        moreButtonsScreen(col.shown);
        button = 1;
    } else if (clicked >= MAIN_BUTTON_FIRST_ID && clicked < MAIN_BUTTON_FIRST_ID + mainButtonCount) {
        runMainButton(clicked - MAIN_BUTTON_FIRST_ID);
        button = 1;
    }
    mainMenuWaiting--;
    if (previewWorldAsked()) return MAIN_MENU_START_NEW_GAME;
    if (terrainDumpDue()) return MAIN_MENU_MAP_EDITOR_ID;
    if (button) return 0;
    int quiet = menuNoticesDue(clicked);
    if (quiet) showLaunchNotices();
    if (quiet) popupSettingErrors();
    finishSpellBlock();
    if (quiet) popupSpellProblems();
    if (quiet) popupRitualsLeftOut();
    if (quiet) popupTablesLeftOut();
    if (quiet) popupMissingPlanes();
    if (quiet) showLuaNotices();
    return clicked;
}

// ---- Plugin API: call sites -----------------------------------------------------------------

#define GAME_ADDRESSES_SITE_TABLE
#include "game_addresses.h"
#include "player_slots.h"
#include "build_features.h"

static int gameCodeMatches;

static int isInlinedButtonRowSite(CallSite site) {
    return site == SITE_PARTICIPANTS_BUTTON_ROW || site == SITE_SQUARE_INFO_BUTTON_ROW;
}

#include "x86_code.h"

static void modsReadAsGame(void);
#ifndef __aarch64__
typedef struct {
    void *head;
    uintptr_t rsp;
    float xmm12;
    float xmm13;
} StubData;
#define STUB_PAGES_BYTES 0x8000
#define STUB_DATA_BYTES  0x4000
#define KEEP_THUNK_SITES 2
_Static_assert(SITE_COUNT * STUB_SIZE + KEEP_THUNK_SITES * KEEP_THUNK_SLOT <= STUB_PAGES_BYTES, "every site's stub and thunk must fit the pages allocNearBytes gives");
_Static_assert(SITE_COUNT * sizeof(StubData) <= STUB_DATA_BYTES, "every site's data must fit the data page");
static unsigned char *stubPage;
static int siteInstalled[SITE_COUNT];
static int setupIsAutomated;

static unsigned char *siteStub(CallSite site) { return stubPage + site * STUB_SIZE; }

// @platform-split keep_registers: Windows' calls of SQUARE_WATERLIKE and UNIT_INCAPACITATED go to a thunk that keeps the volatile registers; Mac's bl goes to the site's stub
static int siteKeepsRegisters(CallSite site) { return site == SITE_SQUARE_WATERLIKE || site == SITE_UNIT_INCAPACITATED; }
static unsigned char *siteKeepThunk(CallSite site) {
    return stubPage + (size_t)SITE_COUNT * STUB_SIZE + (site == SITE_UNIT_INCAPACITATED ? KEEP_THUNK_SLOT : 0);
}
static StubData *siteStubData(CallSite site) { return (StubData *)(stubPage + STUB_PAGES_BYTES) + site; }

static uintptr_t siteCallerSp(CallSite site) { return siteStubData(site)->rsp + 8; }

static unsigned char *allocStubPages(unsigned char *target) {
    unsigned char *pages = allocNearBytes(target, STUB_PAGES_BYTES + STUB_DATA_BYTES);
    if (!pages) return NULL;
    makePagesReadExecute(pages, STUB_PAGES_BYTES);
    makePagesReadWrite(pages + STUB_PAGES_BYTES, STUB_DATA_BYTES);
    return pages;
}

static int makeGameDataWritable(void *address, size_t size) {
    DWORD old;
    return VirtualProtect(address, size, PAGE_READWRITE, &old) != 0;
}

static int prepareSiteCode(CallSite site);
static void gameStartPrepOnce(void), removeGameStartOnceJump(void);
static unsigned char *generatedSiteCall(CallSite site), *generatedSiteTarget(CallSite site);
static unsigned char *writtenSiteCall(CallSite site, int i);

static int siteThroughSlot[SITE_COUNT];
static unsigned char *siteCallAt(CallSite site, int i) {
    unsigned char *generated = generatedSiteCall(site);
    if (generated) return i == 0 ? generated : NULL;
    int own = 0;
    while (own < MAX_SITE_CALLS && SITES[site].rvas[own]) own++;
    return i < own ? gameBase + SITES[site].rvas[i] : writtenSiteCall(site, i - own);
}
static int topBarIncomeAsGame(int player, int resource, int income);
static int squarePanelWrapAsGame(int right, int limit, int line);
static int weaponHitDamageAsGame(int attacker, int target, int weapon, int damage, int value, int dmgtype);
static int targetCheckAsGame(int unit, int type, int weapon, int value, int target);
static unsigned long long unitResistancesAsGame(int unit), unitFlagsAsGame(int unit);
static int unitMaxHpAsGame(int unit);
static int unitBanishableAsGame(int unit, int weapon, int attacker);
static int banishDestinationAsGame(int unit, int weapon, int attacker, int *x, int *y);
static void immortalReformAsGame(int unit, int plane, int apply, int *x, int *y, int *monster, int *owner);
static int ritualCanCastAsGame(int commander, int ritual);
static int unitHealRateAsGame(int unit);
static int attackInitAsGame(int unit, int slot, int weapon, int init);
static unsigned char *siteCallTarget(CallSite site) {
    unsigned char *generated = generatedSiteTarget(site);
    if (generated) return generated;
    if (site == SITE_TOP_BAR_INCOME) return (unsigned char *)topBarIncomeAsGame;
    if (site == SITE_SQUARE_PANEL_LINE_BREAK) return (unsigned char *)squarePanelWrapAsGame;
    if (site == SITE_WEAPON_HIT) return (unsigned char *)weaponHitDamageAsGame;
    if (site == SITE_BATTLE_TARGET_CHECK) return (unsigned char *)targetCheckAsGame;
    if (site == SITE_UNIT_TRAIT_FLAGS) return (unsigned char *)unitResistancesAsGame;
    if (site == SITE_UNIT_MOVE_FLAGS) return (unsigned char *)unitFlagsAsGame;
    if (site == SITE_UNIT_MAX_HP) return (unsigned char *)unitMaxHpAsGame;
    if (site == SITE_UNIT_BANISHABLE) return (unsigned char *)unitBanishableAsGame;
    if (site == SITE_BANISH_DESTINATION) return (unsigned char *)banishDestinationAsGame;
    if (site == SITE_IMMORTAL_REFORM) return (unsigned char *)immortalReformAsGame;
    if (site == SITE_UNIT_HEAL_RATE) return (unsigned char *)unitHealRateAsGame;
    if (site == SITE_ATTACK_INIT) return (unsigned char *)attackInitAsGame;
    if (site == SITE_MODS_READ) return (unsigned char *)modsReadAsGame;
    if (site == SITE_RITUAL_CAN_CAST) return (unsigned char *)ritualCanCastAsGame;
    if (!SITES[site].targetRva) return NULL;
    unsigned char *target = gameBase + SITES[site].targetRva;
    return siteThroughSlot[site] && target ? *(unsigned char **)target : target;
}

static int isSiteCall(const unsigned char *call, const unsigned char *target, const unsigned char *slot) {
    int rel;
    if (slot) {
        memcpy(&rel, call + 2, 4);
        return call[0] == 0xff && call[1] == 0x15 && call + 6 + rel == slot;
    }
    memcpy(&rel, call + 1, 4);
    return (call[0] == 0xe8 || call[0] == 0xe9) && call + 5 + rel == target;
}

static int siteRunByCoe5se(CallSite site) {
    return site == SITE_MAP_DRAW || site == SITE_BATTLE_DRAW || site == SITE_TOP_BAR_INCOME || site == SITE_WEAPON_HIT ||
           site == SITE_BATTLE_TARGET_CHECK || site == SITE_SQUARE_PANEL_LINE_BREAK || site == SITE_UNIT_TRAIT_FLAGS ||
           site == SITE_UNIT_MOVE_FLAGS || site == SITE_UNIT_MAX_HP || site == SITE_MODS_READ || site == SITE_RITUAL_CAN_CAST ||
           site == SITE_UNIT_BANISHABLE || site == SITE_BANISH_DESTINATION || site == SITE_IMMORTAL_REFORM || site == SITE_UNIT_HEAL_RATE ||
           site == SITE_ATTACK_INIT;
}

static int installKeepThunk(CallSite site, const unsigned char *stub) {
    unsigned char *thunk = siteKeepThunk(site), slot[KEEP_THUNK_SLOT] = {0};
    size_t n = buildKeepThunk(slot, thunk, stub);
    buildKeepThunkUnwind(slot + KEEP_THUNK_UNWIND);
    RUNTIME_FUNCTION function = {.BeginAddress = (DWORD)(thunk - stubPage), .EndAddress = (DWORD)(thunk - stubPage + n),
                                 .UnwindData = (DWORD)(thunk + KEEP_THUNK_UNWIND - stubPage)};
    memcpy(slot + KEEP_THUNK_FUNCTION, &function, sizeof function);
    if (!writeGameCode(thunk, slot, sizeof slot)) {
        writeLog("site_skipped", "site=%s reason=code_unwritable thunk=1", SITES[site].name);
        return 0;
    }
    if (!RtlAddFunctionTable((RUNTIME_FUNCTION *)(thunk + KEEP_THUNK_FUNCTION), 1, (DWORD64)(uintptr_t)stubPage)) {
        writeLog("site_skipped", "site=%s reason=unwind_not_added thunk=1", SITES[site].name);
        return 0;
    }
    return 1;
}

static int installSite(CallSite site) {
    const SiteInfo *info = &SITES[site];
    if (!prepareSiteCode(site)) {
        writeLog("site_skipped", "site=%s reason=not_the_expected_code", info->name);
        return 0;
    }
    int ownCall = siteRunByCoe5se(site);
    unsigned char *first = ownCall ? siteCallTarget(site) : siteCallAt(site, 0);
    if (!first) {
        writeLog("site_skipped", "site=%s reason=not_on_this_build", info->name);
        return 0;
    }
    unsigned char *slot = !ownCall && !generatedSiteCall(site) && first[0] == 0xff && first[1] == 0x15 ? gameBase + info->targetRva : NULL;
    unsigned char *target = slot ? *(unsigned char **)slot : siteCallTarget(site);
    for (int i = 0; !ownCall && siteCallAt(site, i); i++) {
        unsigned char *call = siteCallAt(site, i);
        if (!isSiteCall(call, target, slot) || !target) {
            writeLog("site_skipped", "site=%s reason=not_the_expected_call address=%p", info->name, call);
            return 0;
        }
    }
    siteThroughSlot[site] = slot != NULL;
    if (!stubPage && !(stubPage = allocStubPages(ownCall ? gameBase : first))) {
        writeLog("site_skipped", "site=%s reason=no_near_page", info->name);
        return 0;
    }
    unsigned char *stub = siteStub(site), code[STUB_SIZE];
    StubData *data = siteStubData(site);
    SiteStubSlots slots = {
        .xmm12 = info->captureMenuFade ? &data->xmm12 : NULL,
        .xmm13 = info->captureMenuFade ? &data->xmm13 : NULL,
        .ecxFrom = site == SITE_AI_TURN ? GAME_PTR(RVA_ACTIVE_PLAYER) : NULL,
        .zeroEcxEdx = site == SITE_GAME_START,
        .rsp = &data->rsp,
        .head = &data->head,
    };
    size_t codeSize = buildSiteStub(code, stub, &slots);
    data->head = site == SITE_GAME_START ? (void *)gameStartPrepOnce : target;
    if (!writeGameCode(stub, code, codeSize)) {
        writeLog("site_skipped", "site=%s reason=code_unwritable", info->name);
        return 0;
    }
    unsigned char *callTarget = stub;
    if (siteKeepsRegisters(site)) {
        for (int i = 0; !ownCall && siteCallAt(site, i); i++)
            if (siteCallAt(site, i)[0] != 0xe8) {
                writeLog("site_skipped", "site=%s reason=not_a_call address=%p", info->name, (void *)siteCallAt(site, i));
                return 0;
            }
        if (!installKeepThunk(site, stub)) return 0;
        callTarget = siteKeepThunk(site);
    }

    unsigned char saved[MAX_SITE_CALLS + 1][6];
    for (int i = 0; !ownCall && siteCallAt(site, i); i++) {
        unsigned char *call = siteCallAt(site, i), callCode[6];
        size_t size = slot ? 6 : 5;
        buildSiteCall(callCode, call, callTarget, !slot && call[0] == 0xe9);
        memcpy(saved[i], call, size);
        if (writeGameCode(call, callCode, size)) continue;
        while (--i >= 0) writeGameCode(siteCallAt(site, i), saved[i], size);
        writeLog("site_skipped", "site=%s reason=code_unwritable address=%p", info->name, call);
        return 0;
    }
    if (site == SITE_GAME_START) removeGameStartOnceJump();
    siteInstalled[site] = 1;
    return 1;
}
#else
static int siteInstalled[SITE_COUNT];
static int setupIsAutomated;
#include "patch_arm64.h"
#endif

// ---- Multiplayer gate -----------------------------------------------------------------------
#ifndef __aarch64__
#define GATE_PAGE_SIZE  0x10000
#define GATES_PER_PAGE  (GATE_PAGE_SIZE / GATE_SIZE)
#define GATE_DATA_BYTES 0x4000
typedef struct { void *hook, *next; } GateData;
_Static_assert(GATES_PER_PAGE * sizeof(GateData) <= GATE_DATA_BYTES, "every gate's data must fit its block");
static unsigned char *gatePage[GATE_KINDS];
static size_t gatePageUsed[GATE_KINDS] = {GATE_PAGE_SIZE, GATE_PAGE_SIZE, GATE_PAGE_SIZE};
static void *volatile enteredGateAddress;
static void *enteredGate(void) { return enteredGateAddress; }
static GateData *gateData(void *gate) {
    uintptr_t at = (uintptr_t)gate, block = at & ~(uintptr_t)(GATE_PAGE_SIZE - 1);
    return (GateData *)(block + GATE_PAGE_SIZE) + (at - block) / GATE_SIZE;
}
static void setGateNext(void *gate, void *next) { gateData(gate)->next = next; }
#endif

static HMODULE moduleOf(const void *address) {
    HMODULE m = NULL;
    GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                       (LPCSTR)address, &m);
    return m;
}

static int isCoe5seCode(const void *address) {
    HMODULE m = moduleOf(address);
    return m && m == moduleOf((void *)moduleOf);
}

static char loadingPlugin[MAX_PATH];

static void pluginLoadingDone(const char *path);

__declspec(dllexport) void coe5sePluginLoading(const char *path) {
    if (path) {
        coe5seGraphicsNativePluginLoading();
        snprintf(loadingPlugin, sizeof loadingPlugin, "%s", path);
        return;
    }
    char loaded[MAX_PATH];
    snprintf(loaded, sizeof loaded, "%s", loadingPlugin);
    if (loaded[0]) pluginLoadingDone(loaded);
    loadingPlugin[0] = '\0';
}

static HMODULE callingPlugin(void *returnAddress) {
    HMODULE m = loadingPlugin[0] ? GetModuleHandleA(loadingPlugin) : NULL;
    return m ? m : moduleOf(returnAddress);
}

#ifndef __APPLE__
#include "crash_log.h"
#endif

#ifndef __aarch64__
static void writeGateCode(unsigned char *gate, GateKind kind) {
    const void *flags[3] = {GAME_PTR(RVA_NET_CLIENT), GAME_PTR(RVA_NET_SERVER), GAME_PTR(RVA_NET_LOBBY)};
    if (kind == GATE_OFFICIAL_ONLY) flags[0] = flags[1] = flags[2];
    GateData *data = gateData(gate);
    buildGateCode(gate, gate, flags, (const void *)&enteredGateAddress, &data->hook, &data->next);
}

static void *makeGate(void *hook, void *next, GateKind kind) {
    if (gatePageUsed[kind] + GATE_SIZE > GATE_PAGE_SIZE) {
        unsigned char *page = VirtualAlloc(NULL, GATE_PAGE_SIZE + GATE_DATA_BYTES, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        if (!page) return NULL;
        for (int i = 0; i < GATES_PER_PAGE; i++) writeGateCode(page + i * GATE_SIZE, kind);
        makePagesReadExecute(page, GATE_PAGE_SIZE);
        makePagesReadWrite(page + GATE_PAGE_SIZE, GATE_DATA_BYTES);
        gatePage[kind] = page;
        gatePageUsed[kind] = 0;
    }
    unsigned char *gate = gatePage[kind] + gatePageUsed[kind];
    gatePageUsed[kind] += GATE_SIZE;
    GateData *data = gateData(gate);
    data->hook = hook;
    data->next = next;
    return gate;
}
#endif

// ---- Who may wrap a site ------------------------------------------------------------------------
#define OBSERVE_ONLY_SITES(X) \
    X(SITE_RITUAL_SCREEN_LOCATION_CHECK) X(SITE_RITUAL_SCREEN_CAN_CAST) \
    X(SITE_GAME_START) X(SITE_MONTH_START) X(SITE_PLAYER_TURN_START) X(SITE_HUMAN_TURN) X(SITE_AI_TURN) \
    X(SITE_PLAYER_TURN_END) X(SITE_GAME_OVER) X(SITE_GAME_SAVE) X(SITE_GAME_LOAD) \
    X(SITE_AFTER_GAME_TURN) X(SITE_DO_ALL_FIGHTS) X(SITE_MOVE_ALL_INDEPENDENTS) X(SITE_CONQUER_SQUARE) \
    X(SITE_FIGHT_THE_FIGHT) X(SITE_BATTLE_ROUND) X(SITE_DAMAGE_UNIT) X(SITE_EXECUTE_RITUAL) \
    X(SITE_NEW_UNIT) X(SITE_REMOVE_UNIT) X(SITE_TURN_UNIT_UPKEEP) X(SITE_SQUARE_UPKEEP) X(SITE_RECRUIT_BUY) X(SITE_PROMOTE_UNIT) \
    X(SITE_MASTERY_TRANSFORM) X(SITE_BATTLE_SETUP) X(SITE_BATTLE_SETUP_SIDE) X(SITE_BATTLE_SETUP_AMBUSH) X(SITE_BATTLE_TURN_EFFECTS) \
    X(SITE_BATTLE_TRANSFORM) X(SITE_FOUND_ITEM) X(SITE_REMOVE_DEAD_PLAYERS) X(SITE_CREATE_CITADEL) X(SITE_INQUISITION_SPAWN) X(SITE_ANIMAL_SUMMONING) X(SITE_ORDER_SLAVE_HUNT) X(SITE_ORDER_EAT_VILLAGE) \
    X(SITE_UPDATE_VOID) X(SITE_VOID_SHUFFLE) X(SITE_PLANESHIFT_UNIT) X(SITE_NEW_PORTAL_PAIR) X(SITE_PLANE_DISCOVERED_PASS) X(SITE_MOVE_INFERNO_PLAYER) X(SITE_MOVE_HADES_PLAYER) X(SITE_MOVE_CELESTIAL_PLAYER) X(SITE_POPULATE_CELESTIAL) X(SITE_POPULATE_SKY) X(SITE_POPULATE_AGARTHA) X(SITE_POPULATE_INFERNO) X(SITE_POPULATE_HADES) X(SITE_POPULATE_AZTLAN) X(SITE_POPULATE_PRIMAL) X(SITE_POPULATE_ELEMENTAL) X(SITE_PLANE_RISE_TO_ELYSIUM) X(SITE_ENLARGE_PLANE) X(SITE_GEN_FLOOD_PLANE) X(SITE_PLACE_PLANE) X(SITE_LOAD_MAP_PLANE) X(SITE_UNIT_ADD_XP) X(SITE_USE_SPECIAL_LOCATION) X(SITE_LONER_STEP) X(SITE_BATTLE_REMOVE_TEMP_UNITS) X(SITE_MOVE_WANDERING_MONSTERS) X(SITE_MOVE_PLAYER_STUPIDS) X(SITE_OVERRUN_CHECK) X(SITE_KILL_UNIT) X(SITE_SUBTRACT_UNIT_HP) X(SITE_CONTINUE_MOVE_ORDERS) X(SITE_HUMAN_MULTI_MOVE) X(SITE_GROUP_MOVE) X(SITE_MOVE_ORDER_ROUTE) X(SITE_UNIT_REMOVE_ITEM) X(SITE_MEMORIZE_SPELL) X(SITE_LEARN_RANDOM_SPELL) X(SITE_GET_START_RITUALS) X(SITE_COMMANDER_LEARN_RITUAL) X(SITE_PLAYER_RANDOM_BLESSING) X(SITE_ADD_PLAYER_BLESSING) X(SITE_REMOVE_ENCHANT) X(SITE_RITUAL_PAY_COSTS) X(SITE_RITUAL_FAR_SUMMON_UNITS) X(SITE_VOICE_OF_EL_FREE_UNITS) X(SITE_EVENT_KILL_SQUARE) X(SITE_GIVE_ITEM_BY_NAME) X(SITE_TAKE_ITEM_BY_NAME) X(SITE_GIVE_RANDOM_ITEM) X(SITE_SQUAREEVENT_START) X(SITE_TERRAIN_PRESENT_RESCAN) X(SITE_SHOP_OFFER_MESSAGE) X(SITE_WORLD_FIRE_UPDATE) X(SITE_EVENT_VAR_CHANGED) X(SITE_CONSCRIPTION) X(SITE_GAME_STATISTICS) X(SITE_ALTER_TERRAIN) X(SITE_RUIN_SQUARE) X(SITE_DESTROY_GATEWAY) X(SITE_DIG_TUNNEL_SQUARE) X(SITE_MONTH_SQUARE_RESET) X(SITE_ROLL_CLASS) X(SITE_RESET_INCOME_CACHES) \
    X(SITE_TEAM_START_LOCATIONS) X(SITE_TRIM_TEAM_LOCATIONS) X(SITE_SWAP_TEAM_LOCATIONS) X(SITE_CREATE_CITADELS_STEP) X(SITE_FIX_PORTALS) X(SITE_VOID_FLUCTUATIONS) X(SITE_PLANESHIFT_COMMANDER) X(SITE_MIST_SPREAD) X(SITE_TEMPERATURE_CHANGE) X(SITE_ELEMENTAL_ANOMALY_SPAWN) X(SITE_UNIT_SWALLOW) X(SITE_UNIT_UNSWALLOW) X(SITE_LIFEFORCE_DRAIN_UNIT) X(SITE_UNIT_CATCH_FIRE) X(SITE_UNIT_CRUSH) X(SITE_REMOVE_BAD_FOLLOWERS) X(SITE_OVERPOP_CULL) X(SITE_MIRROR_CLOAKING) X(SITE_RECYCLE_UNITS) X(SITE_RANDOM_TELEPORT) X(SITE_POP_HORRORS) X(SITE_BATTLE_REMOVE_TERRAIN_UNITS) X(SITE_BATTLE_REMOVE_SUNKEN_SHIPS) X(SITE_CREATE_BOATS) X(SITE_BATTLE_TRAPS) X(SITE_BATTLE_ENCHANT_TRAPS) X(SITE_BATTLE_SUMMON_STRING) X(SITE_PAY_SPELL_LIFEFORCE) X(SITE_WORLD_NEWS) X(SITE_SEASON_NEWS) X(SITE_CHECK_GAME_WON) X(SITE_SPY_CAUGHT) X(SITE_TOGGLE_AUTO_RECRUIT) X(SITE_UNITS_TURN_TO_HADES) \
    X(SITE_VOID_SPREAD) X(SITE_RESPAWN_VOID) X(SITE_BATTLE_SIEGE_UNIT) X(SITE_GATHER_SHIPS) X(SITE_ADVANCE_SHIPS) X(SITE_MOVE_ENCHANTS) X(SITE_MOVE_GEMS) X(SITE_TAINTED_RITUAL_EFFECT) X(SITE_LOCATION_SWAP) X(SITE_BHUTA_POSSESSION) X(SITE_RITUAL_ASK_DIRECTION) X(SITE_GET_TITHES) X(SITE_ELIMINATE_PLAYER) X(SITE_FIND_START_SQUARE) X(SITE_TROLL_FOREST_SPAWN) \
    X(SITE_AI_MAKE_DEFENDERS) X(SITE_AI_REDISTRIBUTE_ITEMS) X(SITE_AI_SHIPS) X(SITE_AI_SHIP_DROP_CREW) X(SITE_AI_SHIP_TAKE_BOAT) X(SITE_AI_SHIP_TAKE_CREW) X(SITE_CHECK_FOLLOWER_LINKS) X(SITE_STEP_BURN_FOREST) X(SITE_ORDER_BURN_FOREST) X(SITE_ORDER_CHOP_FOREST) X(SITE_LIFEFORCE_DRAIN_SQUARE) X(SITE_SPEND_ALL_AP_AT) X(SITE_SWAP_SQUARES) X(SITE_TELEPORT_UNIT) X(SITE_UNIT_CLEAR_BENEFITS) X(SITE_GAME_MENU) X(SITE_ARMY_COMMANDS_MENU) X(SITE_CEREMONY_SCREEN) X(SITE_INCOME_DETAIL_SCREEN) X(SITE_BATTLE_CREATE_TREES) X(SITE_BATTLE_DEPLOY) X(SITE_BATTLE_FIGHT_MOVE) X(SITE_BATTLE_FLY_MOVE) X(SITE_BATTLE_FLEE) X(SITE_BATTLE_FEAR_CHECK) X(SITE_BATTLE_CLOUD_STEP) X(SITE_BATTLE_ENSNARE_CHECK) X(SITE_BATTLE_ENSNARE_RELEASE) X(SITE_BATTLE_WALL_ENCHANTS) X(SITE_BATTLE_WALL_EFFECTS) X(SITE_BATTLE_START_SETUP) X(SITE_BATTLE_TUNNEL_MOVE) X(SITE_BATTLE_BANISH) X(SITE_BATTLE_DEPLOY_UNIT) X(SITE_BATTLE_AFTER_FIGHT_UPKEEP) X(SITE_BATTLE_AFTERMATH_RETURN) X(SITE_BATTLE_MR_ROLL) X(SITE_BATTLE_SUMMON_WEAPON) X(SITE_BATTLE_GATE_SWAP) X(SITE_BATTLE_SPREAD_COLLAPSE) X(SITE_UNIT_CURE_AFFLICTION) X(SITE_UNIT_HP_SHAPE_CHANGE) X(SITE_BERSERK_END) \
    X(SITE_UNIT_RANDOM_AFFLICTION) X(SITE_REVEAL_TERRAIN_ON_PLANE) X(SITE_NEAR_TERRAIN_SQUARE) X(SITE_PLAY_SAMPLE) X(SITE_GROVE_REVERSION) X(SITE_PUT_RARE_SQUARE) X(SITE_RANDOM_ITEM_PICK) \
    X(SITE_CREATE_RANDOM_MAP) X(SITE_WORLD_PART_TERRAIN) X(SITE_GEN_REMOVE_SMALL_ISLANDS) X(SITE_GEN_RIVER_CROSSINGS) X(SITE_GEN_ANCIENT_FOREST) X(SITE_GEN_CLEAR_AREA) X(SITE_GEN_ADJUST_TEMPERATURE) X(SITE_MARK_RIVER) X(SITE_GEN_DIAGONAL_FIX) X(SITE_GEN_UPDATE_MOIST_WALLS) X(SITE_GEN_TERRAIN_BLOB) X(SITE_CREATE_CELESTIAL_PLANE) X(SITE_CREATE_SKY_PLANE) X(SITE_CREATE_AGARTHA_PLANE) X(SITE_CREATE_INFERNO_PLANE) X(SITE_CREATE_HADES_PLANE) X(SITE_CREATE_ELEMENTAL_PLANE) X(SITE_LOAD_AZTLAN_PLANE) X(SITE_LOAD_PRIMAL_PLANE) X(SITE_AUTO_RECRUIT) X(SITE_USE_LIBRARY) X(SITE_ADD_GROUND_ITEMS) X(SITE_VOID_INSANITY) X(SITE_WANDERER_PICK_TARGET) X(SITE_WANDERER_PICK_UP) X(SITE_SET_HOLDIT) \
    X(SITE_LIBRARY_SCREEN) X(SITE_CHOP_BURN_SCREEN) X(SITE_SLAVE_HUNT_SCREEN) X(SITE_UNIT_STATS_SCREEN) X(SITE_ITEM_INFO_SCREEN) X(SITE_WEAPON_INFO_SCREEN) X(SITE_PLANE_INFO_SCREEN) X(SITE_BATTLE_INTRO_SCREEN) X(SITE_COMMANDER_SET_DONE) X(SITE_SELECT_NEXT_COMMANDER) X(SITE_SELECT_PREV_COMMANDER) \
    X(SITE_RUN_HATREDS) X(SITE_SANDSTORM_CLOUD_UPDATE) X(SITE_TAINTED_MAGIC_PASS) X(SITE_HERO_ARRIVAL) X(SITE_CLEAN_SQUARE) X(SITE_ADJUST_FOR_SNOW) X(SITE_START_TUNE) X(SITE_SQUARE_SET_OWNER) X(SITE_TEAMLESS_OWN_TEAM) X(SITE_ADD_BENEFIT) X(SITE_SOCIETY_PRESETS) X(SITE_MOVE_STEP_AFTER) X(SITE_NUMBER_BOX) \
    X(SITE_ENCHANTS_DESTROYED_AT) X(SITE_STORM_SPAWN) X(SITE_WILD_SPAWN) X(SITE_REVELS_SPAWN) X(SITE_HORROR_LORD_PICK) X(SITE_CLIENT_TURN) X(SITE_MODS_READ) \
    X(SITE_PLAYER_GOLD_INCOME) X(SITE_PLAYER_IRON_INCOME) X(SITE_PLAYER_HERBS_INCOME) X(SITE_PLAYER_FUNGUS_INCOME) \
    X(SITE_PLAYER_SACRIFICES_INCOME) X(SITE_PLAYER_HANDS_INCOME) X(SITE_PLAYER_WEED_INCOME) X(SITE_PLAYER_TRADE_INCOME) \
    X(SITE_PLAYER_RELICS_INCOME) X(SITE_PLAYER_LIFEFORCE_INCOME) X(SITE_PLAYER_GEM_INCOME) X(SITE_TRADE_INCOME_APPLY) \
    X(SITE_RITUAL_COST_PERCENT)

#define OBSERVABLE_WRAP_SITES(X) X(SITE_BATTLE_ATTACK) X(SITE_BATTLE_ADVANCE_UNIT)
#define OBSERVED_SITES(X) OBSERVE_ONLY_SITES(X) OBSERVABLE_WRAP_SITES(X)

static int isInternalSite(CallSite site) {
    return site == SITE_MODS_RUN || site == SITE_MOD_COMMAND || site == SITE_TEXT_FORMAT || site == SITE_TEXT_BUILD ||
           site == SITE_MAIN_MENU_MODS_SCREEN || site == SITE_MOD_ERROR_DIALOG || site == SITE_EVENT_LINE ||
           site == SITE_UNIT_LIST_SHEET || site == SITE_POLL_EVENT || site == SITE_KEY_TEXT_BAR ||
           site == SITE_KEY_HELP_TEXT || site == SITE_KEY_TEXT_BUTTON || site == SITE_RUN_ONE_MOD ||
           site == SITE_RUN_ONE_MOD_PATH || site == SITE_GAME_MENU_SETTINGS_SECTION_END || site == SITE_ELIMINATED_WARN ||
           site == SITE_TURN_MESSAGES || site == SITE_TURN_RULE_PLAYER_NUMBER ||
           site == SITE_MAP_EDITOR_TOOLBOX_LINE || site == SITE_RUN_ONE_MOD_LINE_READ || site == SITE_TOP_BAR ||
           site == SITE_TOP_BAR_INCOME_DRAW || site == SITE_SETUP_SERVER || site == SITE_SQUARE_PANEL_ICON || site == SITE_SQUARE_PANEL_LAYOUT ||
           site == SITE_ELIMINATED_TEXT || site == SITE_STORED_FORMAT;
}

static int isObserveOnlySite(CallSite site) {
#define OBSERVE_CASE(s) case s:
    switch (site) {
    OBSERVE_ONLY_SITES(OBSERVE_CASE)
        return 1;
    default:
        return 0;
    }
#undef OBSERVE_CASE
}

static int isObservedSite(CallSite site) {
#define OBSERVE_CASE(s) case s:
    switch (site) {
    OBSERVED_SITES(OBSERVE_CASE)
        return 1;
    default:
        return 0;
    }
#undef OBSERVE_CASE
}

// ---- Wrap chains --------------------------------------------------------------------------------
typedef enum { WRAP_LAYER_INNER, WRAP_LAYER_PLUGIN, WRAP_LAYER_OUTERMOST } WrapLayer;
static const char *const WRAP_LAYER_NAMES[] = {"inner", "plugins", "outermost"};

typedef struct {
    void *hook, *entry;
    void **next;
    int priority;
    WrapLayer layer;
    unsigned order;
    char owner[64];
} SiteWrap;
static struct { SiteWrap **list; int count, capacity; } siteWraps[SITE_COUNT];
static unsigned wrapsAdded;
static SiteWrap *lastWrapAdded;

static int runsBefore(const SiteWrap *a, const SiteWrap *b) {
    if (a->layer != b->layer) return a->layer > b->layer;
    if (a->priority != b->priority) return a->priority > b->priority;
    return a->order > b->order;
}

static void **siteHeadSlot(CallSite site) {
#ifdef __aarch64__
    return siteHead(site);
#else
    return &siteStubData(site)->head;
#endif
}

static void *siteEntry(CallSite site, void *game) {
    if (!siteInstalled[site]) return game;
#ifdef __aarch64__
    return (void *)(coe5seSiteStubs + site * STUB_CODE_SIZE);
#else
    return siteStub(site);
#endif
}

#ifndef __aarch64__
static int saveGameToOpenFile(const char *path, const char *name);
#endif

// @platform-split game_start_once: Windows' play_game tests prep's done flag before the GAME_START call, so CoE5SE removes that jne and gameStartPrepOnce makes the test; Mac's prep tests it inside itself
#define GAME_START_ONCE_JNE 0x12
#ifndef __aarch64__
static void gameStartPrepOnce(void) {
    if (G32(RVA_GAME_START_PREP_DONE) == 0) ((void (*)(void))GAME_PTR(RVA_GAME_START_PREP))();
}
static int checkGameStartOnceCode(void) {
    if (gameCodeMatches) return 1;
    writeLogError("game_start_once_check", "ok=0 reason=game_code_differs address=%p", (void *)GAME_PTR(RVA_GAME_START_ONCE_TEST));
    return 0;
}
static void removeGameStartOnceJump(void) {
    unsigned char *jne = GAME_PTR(RVA_GAME_START_ONCE_TEST) + GAME_START_ONCE_JNE;
    static const unsigned char NOP2[] = {0x66, 0x90};
    int ok = writeGameCode(jne, NOP2, sizeof NOP2);
    writeLog("game_start_once_removed", "ok=%d address=%p", ok, (void *)jne);
}
#endif

static void *siteGameTarget(CallSite site) {
#ifdef __aarch64__
    return siteGameFunction(site);
#else
    if (site == SITE_GAME_SAVE) return (void *)saveGameToOpenFile;
    if (site == SITE_GAME_START) return (void *)gameStartPrepOnce;
    return isInlinedButtonRowSite(site) ? gameBase + RVA_BUTTON_ROW : siteCallTarget(site);
#endif
}

static void pointWrapAt(SiteWrap *w, void *target) {
    *w->next = target;
    if (w->entry != w->hook) setGateNext(w->entry, target);
}

static void linkWrapAt(CallSite site, int at) {
    SiteWrap *w = siteWraps[site].list[at];
    pointWrapAt(w, at + 1 < siteWraps[site].count ? siteWraps[site].list[at + 1]->entry : siteGameTarget(site));
    if (at == 0) *siteHeadSlot(site) = w->entry;
    else pointWrapAt(siteWraps[site].list[at - 1], w->entry);
}

static void unlinkWrap(CallSite site, void **next) {
    for (int at = 0; at < siteWraps[site].count; at++) {
        if (siteWraps[site].list[at]->next != next) continue;
        void *after = at + 1 < siteWraps[site].count ? siteWraps[site].list[at + 1]->entry : siteGameTarget(site);
        if (at == 0) *siteHeadSlot(site) = after;
        else pointWrapAt(siteWraps[site].list[at - 1], after);
        if (lastWrapAdded == siteWraps[site].list[at]) lastWrapAdded = NULL;
        memmove(&siteWraps[site].list[at], &siteWraps[site].list[at + 1], sizeof siteWraps[site].list[0] * (size_t)(siteWraps[site].count - at - 1));
        siteWraps[site].count--;
        return;
    }
}

static void logWrapOrder(CallSite site) {
    char chain[2048];
    size_t n = 0;
    for (int i = 0; i < siteWraps[site].count && n < sizeof chain; i++) {
        const SiteWrap *w = siteWraps[site].list[i];
        int firstOfLayer = i == 0 || siteWraps[site].list[i - 1]->layer != w->layer;
        n += (size_t)snprintf(chain + n, sizeof chain - n, "%s%s%s@%d,", firstOfLayer ? WRAP_LAYER_NAMES[w->layer] : "",
                              firstOfLayer ? ":" : "", w->owner, w->priority);
    }
    if (n < sizeof chain) snprintf(chain + n, sizeof chain - n, "game");
    else snprintf(chain + sizeof chain - 5, 5, "...");
    writeLog("wrap_order", "site=%s wrappers=%d chain=%s", SITES[site].name, siteWraps[site].count, chain);
}

static void logAllWrapOrders(void) {
    for (int s = 0; s < SITE_COUNT; s++)
        if (siteWraps[s].count) logWrapOrder((CallSite)s);
}

typedef struct {
    int priority;
    WrapLayer layer;
    GateKind gated;
} WrapPlace;

static int insertWrap(CallSite site, void *hook, void **next, WrapPlace place, const char *owner, const char **reason) {
    const char *why = NULL;
    SiteWrap *w = NULL;
    if (siteNameOffForBuild(SITES[site].name)) why = "off_for_game_build";
    else if (!siteInstalled[site] && !installSite(site)) why = "site_unavailable";
    else if (!(w = calloc(1, sizeof *w)) ||
             !growList((void **)&siteWraps[site].list, &siteWraps[site].capacity, siteWraps[site].count + 1, sizeof w))
        why = "out_of_memory";
    else if (!(w->entry = place.gated ? makeGate(hook, *siteHeadSlot(site), place.gated) : hook))
        why = "out_of_memory";
    if (why) {
        free(w);
        if (reason) *reason = why;
        return 0;
    }
    w->hook = hook;
    w->next = next;
    w->priority = place.priority;
    w->layer = place.layer;
    w->order = ++wrapsAdded;
    snprintf(w->owner, sizeof w->owner, "%.63s", owner);
    int at = 0;
    while (at < siteWraps[site].count && !runsBefore(w, siteWraps[site].list[at])) at++;
    memmove(&siteWraps[site].list[at + 1], &siteWraps[site].list[at], sizeof w * (size_t)(siteWraps[site].count - at));
    siteWraps[site].list[at] = w;
    siteWraps[site].count++;
    linkWrapAt(site, at);
    lastWrapAdded = w;
    writeLog("site_wrapped", "site=%s owner=%s layer=%s priority=%d position=%d hook=%p gated=%d", SITES[site].name,
             w->owner, WRAP_LAYER_NAMES[w->layer], place.priority, at, hook, place.gated);
    if (startupFinished) logWrapOrder(site);
    return 1;
}

static void *wrapEntryFor(CallSite site, void **next) {
    if (lastWrapAdded && lastWrapAdded->next == next) return lastWrapAdded->entry;
    for (int i = 0; i < siteWraps[site].count; i++)
        if (siteWraps[site].list[i]->next == next) return siteWraps[site].list[i]->entry;
    return NULL;
}

static void moduleFileName(const void *address, char *out, size_t size) {
    char path[MAX_PATH] = "?";
    HMODULE m = moduleOf(address);
    if (m) GetModuleFileNameA(m, path, sizeof path);
    const char *file = strrchr(path, PATH_SEP[0]);
    snprintf(out, size, "%.63s", file ? file + 1 : path);
}

static int wrapSite(CallSite site, void *hook, void **next) {
    if (next) *next = NULL;
    if ((unsigned)site >= SITE_COUNT || !hook || !next) return 0;
    char owner[64];
    moduleFileName(hook, owner, sizeof owner);
    return insertWrap(site, hook, next, (WrapPlace){.priority = WRAP_PRIORITY_DEFAULT, .gated = runsInNetworkGames(hook) ? GATE_NONE : GATE_ANY_NETWORK}, owner, NULL);
}

static int wrapFor(void *caller, const char *call, CallSite site, void *hook, void **next, int priority) {
    if (next) *next = NULL;
    const char *reason = NULL;
    if ((unsigned)site >= SITE_COUNT) {
        refuseApiCall(caller, call, "unknown_site", "site=%d", (int)site);
        return 0;
    }
    const char *luaMod = isCoe5seCode(caller) ? runningLuaMod() : NULL;
    if (isInternalSite(site)) reason = "internal_site";
    else if (isObserveOnlySite(site) && !luaMod) reason = "observe_only_site";
    else if (!hook) reason = "no_callback";
    else if (!next) reason = "no_next";
    if (!reason) {
        char owner[64];
        HMODULE m = callingPlugin(caller);
        if (luaMod) snprintf(owner, sizeof owner, "%.59s.lua", luaMod);
        else moduleFileName(m ? (const void *)m : caller, owner, sizeof owner);
        WrapPlace place = {.priority = priority, .layer = luaMod ? WRAP_LAYER_INNER : WRAP_LAYER_PLUGIN,
                           .gated = luaMod ? GATE_OFFICIAL_ONLY : runsInNetworkGames(hook) ? GATE_NONE : GATE_ANY_NETWORK};
#ifdef __APPLE__
        // @platform-split ai_steps_mac: Mac's copied AI steps take only script wraps (Windows calls them)
        if (!luaMod && isSplitSite(site)) reason = "lua_only_site";
        else
#endif
            insertWrap(site, hook, next, place, owner, &reason);
    }
    if (reason) {
        refuseApiCall(caller, call, reason, "site=%s priority=%d", SITES[site].name, priority);
        return 0;
    }
    return 1;
}

static int apiWrap(CallSite site, void *hook, void **next) {
    return wrapFor(__builtin_return_address(0), "wrap", site, hook, next, WRAP_PRIORITY_DEFAULT);
}

static int apiWrapWithPriority(CallSite site, void *hook, void **next, int priority) {
    return wrapFor(__builtin_return_address(0), "wrapWithPriority", site, hook, next, priority);
}

// ---- Plugin and script .c5m commands ---------------------------------------------------------
typedef void (*ModCommandHandler)(const char *args, int mod, int level);
static struct ModCommand { char name[48]; ModCommandHandler handler; int lua; } *modCommands;
static int modCommandCount, modCommandCapacity;
static void (*nextModCommand)(const char *, int, int);
static void runLuaModCommand(int callback, const char *args, int mod, int level);
static int modWaitsForCommandsFile(int mod);
static int anyEnabledModWaitsForCommandsFile(void);

static int isNetworkGame(void) {
#ifdef __APPLE__
    return G8(RVA_NET_CLIENT) || G8(RVA_NET_SERVER) || G8(RVA_NET_LOBBY);
#else
    return G32(RVA_NET_CLIENT) > 0 || G32(RVA_NET_SERVER) != 0 || G32(RVA_NET_LOBBY) != 0;
#endif
}

static int isOfficialGame(void) {
#ifdef __APPLE__
    return G8(RVA_NET_LOBBY) != 0;
#else
    return G32(RVA_NET_LOBBY) != 0;
#endif
}

static int isNetworkClient(void) {
#ifdef __APPLE__
    return G8(RVA_NET_CLIENT) != 0;
#else
    return G32(RVA_NET_CLIENT) > 0;
#endif
}

static int isTextOnly(void) {
#ifdef __APPLE__
    return G8(RVA_TEXT_ONLY) != 0;
#else
    return G32(RVA_TEXT_ONLY) != 0;
#endif
}

#define NET_ROLE_OFFICIAL 3
typedef int NetRole;

static NetRole netRoleNow(void) {
    if (isOfficialGame()) return NET_ROLE_OFFICIAL;
    if (isNetworkClient()) return NET_ROLE_CLIENT;
    return isNetworkGame() ? NET_ROLE_HOST : NET_ROLE_SINGLE;
}

#include "net_gate.h"

#include "restart_prompt.h"

#include "mod_command_hook.h"

// ---- Observers ---------------------------------------------------------------------------------
typedef u64 (*ObservedCall)(u64, u64, u64, u64, u64, u64, u64, u64);
typedef void (*ObserverFn)(const CallInfo *call);

typedef struct { ObserverFn before, after; int scripts; } Observer;
static struct { Observer *list; int count, capacity; } observers[SITE_COUNT];
static ObservedCall nextObserved[SITE_COUNT];

static void notifyObservers(CallSite site, const CallInfo *call, int after) {
    int network = isNetworkGame();
    for (int i = 0; i < observers[site].count; i++) {
        ObserverFn fn = after ? observers[site].list[i].after : observers[site].list[i].before;
        if (fn && (!network || runsInNetworkGames((void *)fn))) fn(call);
    }
}

#ifndef __APPLE__
static _Thread_local uintptr_t observedNewUnitCaller;
#endif

static u64 runObserved(CallSite site, u64 a1, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, u64 a7, u64 a8) {
    CallInfo call = {{a1, a2, a3, a4, a5, a6}, 0};
#ifndef __APPLE__
    uintptr_t caller = 0;
    if (site == SITE_NEW_UNIT) memcpy(&caller, (const void *)siteStubData(site)->rsp, sizeof caller);
#endif
    notifyObservers(site, &call, 0);
#ifndef __APPLE__
    uintptr_t previous = observedNewUnitCaller;
    if (site == SITE_NEW_UNIT) observedNewUnitCaller = caller;
#endif
    u64 result = nextObserved[site](a1, a2, a3, a4, a5, a6, a7, a8);
#ifndef __APPLE__
    if (site == SITE_NEW_UNIT) observedNewUnitCaller = previous;
#endif
    call = (CallInfo){{a1, a2, a3, a4, a5, a6}, result};
    notifyObservers(site, &call, 1);
    return result;
}

#define OBSERVE_WRAPPER(s) \
    static u64 observe_##s(u64 a1, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, u64 a7, u64 a8) { \
        return runObserved(s, a1, a2, a3, a4, a5, a6, a7, a8); \
    }
OBSERVED_SITES(OBSERVE_WRAPPER)
#undef OBSERVE_WRAPPER

#ifdef __APPLE__
// @platform-split variadic_observers: Mac's observe wrapper of a printf-style site is variadic and passes its values on
#define MAC_VARIADIC_OBSERVED_SITES(X) X(SITE_NUMBER_BOX) X(SITE_MONTH_START)
#define OBSERVED_VARIADIC_VALUES 6
typedef u64 (*ObservedVariadicCall)(u64, u64, ...);
static u64 runObservedVariadic(CallSite site, u64 a1, u64 a2, va_list ap) {
    u64 v[OBSERVED_VARIADIC_VALUES];
    for (int i = 0; i < OBSERVED_VARIADIC_VALUES; i++) v[i] = va_arg(ap, u64);
    CallInfo call = {{a1, a2, v[0], v[1], v[2], v[3]}, 0};
    notifyObservers(site, &call, 0);
    u64 result = ((ObservedVariadicCall)nextObserved[site])(a1, a2, v[0], v[1], v[2], v[3], v[4], v[5]);
    call = (CallInfo){{a1, a2, v[0], v[1], v[2], v[3]}, result};
    notifyObservers(site, &call, 1);
    return result;
}
#define OBSERVE_VARIADIC_WRAPPER(s) \
    static u64 observeVariadic_##s(u64 a1, u64 a2, ...) { \
        va_list ap; \
        va_start(ap, a2); \
        u64 result = runObservedVariadic(s, a1, a2, ap); \
        va_end(ap); \
        return result; \
    }
MAC_VARIADIC_OBSERVED_SITES(OBSERVE_VARIADIC_WRAPPER)
#undef OBSERVE_VARIADIC_WRAPPER
#endif

static void *observeWrapperFor(CallSite site) {
#define OBSERVE_CASE(s) case s: return (void *)observe_##s;
#define OBSERVE_VARIADIC_CASE(s) if (site == s) return (void *)observeVariadic_##s;
#ifdef __APPLE__
    MAC_VARIADIC_OBSERVED_SITES(OBSERVE_VARIADIC_CASE)
#endif
    switch (site) {
    OBSERVED_SITES(OBSERVE_CASE)
    default:
        return NULL;
    }
#undef OBSERVE_VARIADIC_CASE
#undef OBSERVE_CASE
}

static int apiObserve(CallSite site, ObserverFn before, ObserverFn after) {
    if ((unsigned)site >= SITE_COUNT) return REFUSE_API(0, "observe", "unknown_site", "site=%d", (int)site);
    if (!isObservedSite(site)) return REFUSE_API(0, "observe", "not_observe_only", "site=%s", SITES[site].name);
    if (!before && !after) return REFUSE_API(0, "observe", "no_callback", "site=%s", SITES[site].name);
    if (siteNameOffForBuild(SITES[site].name)) return REFUSE_API(0, "observe", "off_for_game_build", "site=%s", SITES[site].name);
    char owner[64];
    moduleFileName((const void *)observeWrapperFor(site), owner, sizeof owner);
    WrapPlace place = isObserveOnlySite(site) ? (WrapPlace){.priority = INT_MIN + 1, .gated = GATE_NONE} : (WrapPlace){.layer = WRAP_LAYER_OUTERMOST};
    if (!nextObserved[site] && !insertWrap(site, observeWrapperFor(site), (void **)&nextObserved[site], place, owner, NULL))
        return REFUSE_API(0, "observe", "site_unavailable", "site=%s", SITES[site].name);
    if (!growList((void **)&observers[site].list, &observers[site].capacity, observers[site].count + 1, sizeof(Observer)))
        return REFUSE_API(0, "observe", "out_of_memory", "site=%s", SITES[site].name);
    int scripts = isScriptObserver((const void *)before) || isScriptObserver((const void *)after);
    int at = observers[site].count;
    while (!scripts && at > 0 && observers[site].list[at - 1].scripts) at--;
    memmove(&observers[site].list[at + 1], &observers[site].list[at], sizeof(Observer) * (size_t)(observers[site].count - at));
    observers[site].list[at] = (Observer){before, after, scripts};
    observers[site].count++;
    writeLog("site_observed", "site=%s position=%d scripts=%d", SITES[site].name, at, scripts);
    return 1;
}

static int previewWorldOn(void);
static int previewWorldEnding(void);
static int previewMenuIdIsRefused(int id);
static void beginPreviewWorld(void);
static void finishPreviewWorld(void);
static void previewDropGameMenuRows(void);
static void previewBeforeGameMenuWait(void);
static void previewBeforeMapDraw(void);
static int previewShowsMenuLine(const void *script);
static void previewRestartDice(const char *what, int a, int b);
static void previewRestartDiceNamed(const char *what, const char *name, int b);
static void previewRestartDiceSquare(const char *monster, int area, int x, int y);
static void previewRestartDiceEvent(const char *line, int level);
#include "game_menu.h"

// ---- Mod names ----------------------------------------------------------------------------------

static int c5mNameInFolder(const char *dir, char *out, size_t size) {
    char pattern[MAX_PATH];
    if (!buildPath(pattern, sizeof pattern, __func__, "%s" PATH_SEP "*.c5m", dir)) return 0;
    WIN32_FIND_DATAA fd;
    HANDLE h = FindFirstFileA(pattern, &fd);
    if (h == INVALID_HANDLE_VALUE) return 0;
    FindClose(h);
    size_t len = strlen(fd.cFileName);
    snprintf(out, size, "%.*s", (int)(len > 4 ? len - 4 : len), fd.cFileName);
    return 1;
}

static void modDisplayName(const char *mod, char *out, size_t size) {
    size_t o = 0;
    for (const char *c = mod; *c && o + 2 < size; c++) {
        int upper = *c >= 'A' && *c <= 'Z', digit = *c >= '0' && *c <= '9';
        int prevLower = c != mod && c[-1] >= 'a' && c[-1] <= 'z', prevUpper = c != mod && c[-1] >= 'A' && c[-1] <= 'Z';
        int nextLower = c[1] >= 'a' && c[1] <= 'z', nextDigit = c[1] >= '0' && c[1] <= '9';
        int capitalAfterLower = upper && prevLower && !nextDigit;
        int acronymEnd = upper && prevUpper && nextLower;
        int digitAfterLower = digit && prevLower;
        int wordStart = capitalAfterLower || acronymEnd || digitAfterLower;
        if (*c == '_') { out[o++] = ' '; continue; }
        if (wordStart) out[o++] = ' ';
        out[o++] = *c;
    }
    out[o] = '\0';
}

#include "plugin_ui.h"

// ---- Messages --------------------------------------------------------------------------------
typedef unsigned long long (*AddMessageFn)(int, int, int, int, int, int, const char *, const char *, ...);

static void noteSendMessageText(const char *text);

#define MESSAGE_KIND_SQUARE    0
#define MESSAGE_KIND_COMMANDER 1
#define MESSAGE_KIND_UNIT      2
static int sendMessageAt(void *caller, int player, const char *title, const char *text, int x, int y, int kind, int extra) {
    if (!title) return REFUSE_API(MESSAGE_NOT_ADDED, "sendMessage", "no_title", "player=%d", player);
    if (!text) return REFUSE_API(MESSAGE_NOT_ADDED, "sendMessage", "no_text", "player=%d title=%s", player, title);
    if (!(player == MESSAGE_EVERY_HUMAN || (player >= 0 && player < PLAYER_SLOTS)))
        return REFUSE_API(MESSAGE_NOT_ADDED, "sendMessage", "bad_player", "player=%d title=%s", player, title);
    if (netShutsGameCalls()) return REFUSE_API(MESSAGE_NOT_ADDED, "sendMessage", "network_game", "player=%d title=%s", player, title);
    char shortTitle[100];
    size_t titleLength = textCutLength(title, sizeof shortTitle - 1);
    memcpy(shortTitle, title, titleLength);
    shortTitle[titleLength] = '\0';
    char cut[ADD_MESSAGE_TEXT_SIZE];
    const char *whole = text;
    text = fitGameText(caller, "sendMessage", text, cut, sizeof cut);
    noteSendMessageText(strlen(whole) < TRANSLATED_SIZE - 1 ? whole : NULL);
    int index = (int)((AddMessageFn)(gameBase + RVA_ADD_MESSAGE))(-1, player, x, y, kind, extra, shortTitle, "%s", text);
    noteSendMessageText(NULL);
    if (x < 0) writeLog("message_sent", "player=%d title=%s index=%d", player, shortTitle, index);
    else writeLog("message_sent", "player=%d title=%s index=%d x=%d y=%d kind=%d extra=%d", player, shortTitle, index, x, y, kind, extra);
    return index;
}
static int apiSendMessage(int player, const char *title, const char *text) {
    return sendMessageAt(__builtin_return_address(0), player, title, text, -1, -1, MESSAGE_KIND_SQUARE, 0);
}

static void apiLogLine(const void *self, const char *text) {
    char path[MAX_PATH] = "?";
    HMODULE m = moduleOf(self);
    if (m) GetModuleFileNameA(m, path, sizeof path);
    const char *dll = strrchr(path, PATH_SEP[0]);
    writeLog("plugin_log", "dll=%s text=%s", dll ? dll + 1 : path, text ? text : "");
}

static uintptr_t apiCallerRsp(CallSite site) {
    if ((unsigned)site >= SITE_COUNT) return REFUSE_API(0, "callerRsp", "unknown_site", "site=%d", (int)site);
    if (!siteInstalled[site]) return REFUSE_API(0, "callerRsp", "site_not_wrapped", "site=%s", SITES[site].name);
    return siteCallerSp(site);
}

static int apiSetupAutomated(void) { return setupIsAutomated; }
static void apiSetSetupAutomated(int on) {
    if (on == setupIsAutomated) return;
    setupIsAutomated = on;
    char by[64];
    nameApiCaller(__builtin_return_address(0), by, sizeof by);
    writeLog("setup_automated", "on=%d by=%s", on, by);
}

static int apiSettingsPluginCount(void);
static const char *apiSettingsPluginName(int plugin);
static void apiSettingsPluginDraw(int plugin);
static int apiSettingsPluginClick(int id);
static void *apiFrameVariable(CallSite site, const char *name);
static int apiAddScreen(const char *label, const char *tip, void (*open)(void));
static const int *apiSetting(const char *name);

#include "key_rebind.h"

static const PluginApi API = {
    .version = PLUGIN_API_VERSION, .wrap = apiWrap, .callerRsp = apiCallerRsp, .setupAutomated = apiSetupAutomated,
    .setSetupAutomated = apiSetSetupAutomated, .addModCommand = apiAddModCommand, .addGameMenuLine = apiAddGameMenuLine,
    .sendMessage = apiSendMessage, .ui = &UI, .addScreen = apiAddScreen, .addMainMenuButton = apiAddMainMenuButton,
    .observe = apiObserve, .settingsPluginCount = apiSettingsPluginCount, .settingsPluginName = apiSettingsPluginName,
    .settingsPluginDraw = apiSettingsPluginDraw, .settingsPluginClick = apiSettingsPluginClick,
    .hideMainMenuButton = apiHideMainMenuButton, .addMainMenuButtonAfter = apiAddMainMenuButtonAfter,
    .logLine = apiLogLine, .wrapWithPriority = apiWrapWithPriority, .restartGame = apiRestartGame,
    .restartPhase = apiRestartPhase, .frameVariable = apiFrameVariable, .setting = apiSetting,
    .rebindKey = apiRebindKey, .addActionKey = apiAddActionKey, .actionKey = apiActionKey,
};

// ---- Game build check -------------------------------------------------------------------------
typedef struct {
    const char *gameVersion;
    unsigned int timeDateStamp, imageSize;
    unsigned char uuid[16];
    const char *codeSha256;
    const char *offFeatures;
} GameBuild;
static const GameBuild KNOWN_BUILDS[] = {
#ifdef __APPLE__
    {"5.43", 0, 0, {0x11, 0x41, 0xd9, 0xb7, 0x88, 0x20, 0x36, 0x67, 0x96, 0x3c, 0x2b, 0xcc, 0xe4, 0xca, 0x4a, 0xbe},
     "c59498b04b8d6864086ef375f5e1bf60f0e45c4ec97ad628d7474e311c8fb4f4",
     ""},
#else
    {"5.43", 0x6aec6a32, 0x13728000, {0}, "11ea0b5dc7f80c7ec32efef77e3d0b2e13c10a065786be3cf48982ef94e4bba6",
     ""},
#endif
};
#define KNOWN_BUILD_COUNT (int)(sizeof KNOWN_BUILDS / sizeof KNOWN_BUILDS[0])
static const GameBuild *gameBuild;

static const char *gameCodeReason(void) { return gameBuild ? "game_code_differs" : "unknown_game_build"; }
static char gameBuildId[40];
static int pluginsDeclined;
static int notStartedByLoader;

#include "plugin_start.h"
#include "game_code_hash.h"

static void checkGameCode(void) {
    const unsigned char *code;
    size_t size;
    char hex[GAME_CODE_SHA256_HEX_LEN + 1] = "";
    if (!findGameCode(gameBase, &code, &size)) {
        writeLogError("game_code_check", "match=0 reason=no_code_section");
        return;
    }
    if (!hashMemorySha256(code, size, hex)) {
        writeLogError("game_code_check", "match=0 reason=hash_failed bytes=%zu", size);
        return;
    }
    gameCodeMatches = gameBuild && !strcmp(hex, gameBuild->codeSha256);
    if (gameCodeMatches) writeLog("game_code_check", "match=1 bytes=%zu sha256=%s", size, hex);
    else writeLogError("game_code_check", "match=0 reason=%s bytes=%zu sha256=%s", gameCodeReason(), size, hex);
}

int coe5seGameCodeMatches(void) { return gameCodeMatches; }

static void identifyGameBuild(void) {
#ifdef __APPLE__
    const struct mach_header_64 *header = (const struct mach_header_64 *)gameBase;
    const struct load_command *lc = (const struct load_command *)(header + 1);
    const unsigned char *uuid = NULL;
    for (uint32_t i = 0; i < header->ncmds && !uuid; i++, lc = (const void *)((const char *)lc + lc->cmdsize))
        if (lc->cmd == LC_UUID) uuid = ((const struct uuid_command *)lc)->uuid;
    if (!uuid) { snprintf(gameBuildId, sizeof gameBuildId, "no_uuid"); return; }
    for (int i = 0; i < 16; i++) snprintf(gameBuildId + 2 * i, 3, "%02x", uuid[i]);
    for (int i = 0; i < KNOWN_BUILD_COUNT; i++)
        if (!memcmp(KNOWN_BUILDS[i].uuid, uuid, 16)) gameBuild = &KNOWN_BUILDS[i];
#else
    const IMAGE_NT_HEADERS64 *nt = (const IMAGE_NT_HEADERS64 *)(gameBase + ((const IMAGE_DOS_HEADER *)gameBase)->e_lfanew);
    unsigned int stamp = nt->FileHeader.TimeDateStamp, size = nt->OptionalHeader.SizeOfImage;
    snprintf(gameBuildId, sizeof gameBuildId, "%08x-%08x", stamp, size);
    for (int i = 0; i < KNOWN_BUILD_COUNT; i++)
        if (KNOWN_BUILDS[i].timeDateStamp == stamp && KNOWN_BUILDS[i].imageSize == size) gameBuild = &KNOWN_BUILDS[i];
#endif
    checkGameCode();
    if (gameBuild) setBuildOffList(gameBuild->offFeatures, gameBuild->gameVersion);
}

#define OFFICIAL_BLOCK_PROMPT_LINE "Multiplayer on Illwinter servers not blocked on this version."

static void unknownGamePrompt(char *text, size_t size, int blockFound) {
    snprintf(text, size, "This CoE5SE was made for CoE5 %s, not this version. Load mods anyway?%s%s",
             KNOWN_BUILDS[KNOWN_BUILD_COUNT - 1].gameVersion, blockFound ? "" : "\n\n", blockFound ? "" : OFFICIAL_BLOCK_PROMPT_LINE);
}

static int askLoadOnUnknownGame(int blockFound) {
    char text[256];
    unknownGamePrompt(text, sizeof text, blockFound);
#ifdef __APPLE__
    CFStringRef message = CFStringCreateWithCString(NULL, text, kCFStringEncodingUTF8);
    CFOptionFlags response = kCFUserNotificationDefaultResponse;
    CFUserNotificationDisplayAlert(0, kCFUserNotificationCautionAlertLevel, NULL, NULL, NULL,
                                   CFSTR("CoE5SE: Unknown game version"), message, CFSTR("No"), CFSTR("Yes"), NULL, &response);
    if (message) CFRelease(message);
    return response == kCFUserNotificationAlternateResponse;
#else
    return MessageBoxA(NULL, text, "CoE5SE: Unknown game version", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2 | MB_TOPMOST | MB_SETFOREGROUND) == IDYES;
#endif
}

#include "official_mode.h"
#include "coe5config.h"
#include "official_session.h"
#include "lobby_call_shape.h"
#include "official_dialog.h"
#include "official_games.h"

static void startCoe5se(const char *via);

__declspec(dllexport) int coe5seLoadsPlugins(void) {
    startCoe5se("older_loader");
    return !pluginsDeclined && !notStartedByLoader && !officialMode;
}

__declspec(dllexport) const PluginApi *jazzyGetApi(int version) {
    if (notStartedByLoader) return NULL;
    if (officialMode) return REFUSE_API(NULL, "jazzyGetApi", "official_game", "version=%d", version);
    const char *held = pluginRefusalFor(__builtin_return_address(0));
    if (held) return REFUSE_API(NULL, "jazzyGetApi", held, "version=%d", version);
    if (!pluginsDeclined && version == PLUGIN_API_VERSION) return &API;
    return REFUSE_API(NULL, "jazzyGetApi", pluginsDeclined ? "declined_on_unknown_game" : apiVersionReason(version),
                      "version=%d supported=%d", version, PLUGIN_API_VERSION);
}

// ---- Main menu button ----------------------------------------------------------------------

static void installMenuHook(void) {
    if (!wrapSite(SITE_MAIN_MENU_WAIT, (void *)menuWaitHook, (void **)&nextMainMenuWait)) return;
#ifdef __aarch64__
    menuBgAlpha = (float *)&coe5seStubData[SITE_MAIN_MENU_WAIT].d8;
    menuFadeTimer = (float *)&coe5seStubData[SITE_MAIN_MENU_WAIT].d9;
#else
    menuBgAlpha = &siteStubData(SITE_MAIN_MENU_WAIT)->xmm12;
    menuFadeTimer = &siteStubData(SITE_MAIN_MENU_WAIT)->xmm13;
#endif
    writeLog("menu_hook_installed", "base=%p", gameBase);
}

// ---- CoE5SE's page: the DLL report, approvals, auto-approve -----------------------------

#define ID_EXIT            9
#define ID_APPROVE_FIRST   100

typedef struct {
    FoundLine found;
    char name[64], description[400];
    int approvedNow;
} PluginEntry;

static int readC5mInfo(const char *pluginPath, char *name, size_t nameSize, char *desc, size_t descSize) {
    char dir[MAX_PATH], mod[MOD_NAME_MAX], file[MAX_PATH];
    if (!buildPath(dir, sizeof dir, __func__, "%s", pluginPath)) return 0;
    char *slash = strrchr(dir, PATH_SEP[0]);
    if (!slash) return 0;
    *slash = '\0';
    if (!c5mNameInFolder(dir, mod, sizeof mod)) return 0;
    modDisplayName(mod, name, nameSize);

    if (!buildPath(file, sizeof file, __func__, "%s" PATH_SEP "%s.c5m", dir, mod)) return 1;
    FILE *f = fopen(file, "rb");
    if (!f) return 1;
    static char text[65536];
    size_t len = fread(text, 1, sizeof text - 1, f);
    fclose(f);
    text[len] = '\0';
    for (char *line = text; line && *line; ) {
        char *next = strchr(line, '\n');
        while (*line == ' ' || *line == '\t') line++;
        if (!strncmp(line, "description", 11) && (line[11] == ' ' || line[11] == '\t')) {
            char *open = strchr(line, '"');
            char *close = open ? strchr(open + 1, '"') : NULL;
            if (open && close) {
                size_t d = 0;
                for (char *c = open + 1; c < close && d + 1 < descSize; c++) {
                    char ch = (*c == '\r' || *c == '\n' || *c == '\t') ? ' ' : *c;
                    if (ch == ' ' && d > 0 && desc[d - 1] == ' ') continue;
                    desc[d++] = ch;
                }
                desc[d] = '\0';
            }
            break;
        }
        line = next ? next + 1 : NULL;
    }
    return 1;
}

// ---- Plugins' screen lines, shown by Mod Settings -----------------------------------------------

static int settingsPluginGroup(int i, int *first) {
    int count = 0;
    for (int e = 0; e < entryCount; e++) {
        int seen = 0;
        for (int j = 0; j < e && !seen; j++) seen = !_stricmp(entries[j]->mod, entries[e]->mod);
        if (seen) continue;
        if (count == i && first) *first = e;
        count++;
    }
    return count;
}

static int apiSettingsPluginCount(void) { return settingsPluginGroup(-1, NULL); }

static const char *apiSettingsPluginName(int plugin) {
    int first = 0;
    if (plugin < 0 || plugin >= settingsPluginGroup(plugin, &first))
        return REFUSE_API("", "settingsPluginName", "bad_index", "plugin=%d", plugin);
    return entries[first]->mod;
}

static char drawnPluginMod[MOD_NAME_MAX];

static SettingEntry *drawnPluginEntry(int j) {
    for (int i = 0; i < entryCount; i++)
        if (!_stricmp(entries[i]->mod, drawnPluginMod) && j-- == 0) return entries[i];
    return NULL;
}

#define SETTING_LEFT_OUT_TIP_FORMAT(log) "In %.200s. Logged in " log "."
#define SETTING_LEFT_OUT_TIP_SIZE        400

static void drawPluginRejections(const char *mod, int *open) {
    char tip[SETTING_LEFT_OUT_TIP_SIZE];
    for (int i = 0; i < entryCount; i++) {
        const SettingEntry *e = entries[i];
        if (e->type != ENTRY_LEFT_OUT || _stricmp(e->mod, mod)) continue;
        if (!*open) {
            sectionBegin();
            sectionHeader("Settings left out");
            *open = 1;
        }
        textButton(0, e->problem);
        snprintf(tip, sizeof tip, SETTING_LEFT_OUT_TIP_FORMAT(LOG_SHOWN_PATH), e->section);
        tooltip(tip);
    }
}

static void apiSettingsPluginDraw(int plugin) {
    int first = 0;
    if (plugin < 0 || plugin >= settingsPluginGroup(plugin, &first)) {
        refuseApiCall(__builtin_return_address(0), "settingsPluginDraw", "bad_index", "plugin=%d", plugin);
        return;
    }
    snprintf(drawnPluginMod, sizeof drawnPluginMod, "%s", entries[first]->mod);
    int open = 0, j = -1;
    for (int i = 0; i < entryCount; i++) {
        SettingEntry *e = entries[i];
        if (_stricmp(e->mod, drawnPluginMod)) continue;
        j++;
        if (e->type != ENTRY_SCREEN) continue;
        if (!open) {
            sectionBegin();
            sectionHeader("Screens");
            open = 1;
        }
        textButton(ID_SCREEN_FIRST + j, e->label);
        if (e->tip[0]) tooltip(e->tip);
    }
    if (open) sectionEnd();
}

static int apiSettingsPluginClick(int id) {
    SettingEntry *e;
    if (id >= ID_SCREEN_FIRST && id < ID_SCREEN_END && (e = drawnPluginEntry(id - ID_SCREEN_FIRST)) && e->type == ENTRY_SCREEN) {
        writeLog("plugin_screen_opened", "plugin=%s label=%s", e->section, e->label);
        if (e->lua >= 0) runLuaCallback(e->lua, 0, 0);
        else e->open();
        return 1;
    }
    return 0;
}

#include "mod_settings.h"
#include "mod_languages.h"
#include "mod_settings_declare.h"
#include "mod_settings_ini_sidecar.h"
#include "mod_settings_reading.h"
#include "mod_settings_screen.h"
#include "preview_results.h"
#include "graphics_vendor.h"
#include "mod_settings_events.h"
#include "event_logic.h"

static int readPlugins(PluginEntry **listOut, int *capacity) {
    static char line[FOUND_LINE_MAX];
    char file[MAX_PATH];
    FILE *f = coe5seUserFile(PLUGINS_FOUND_FILE, file, sizeof file) ? fopen(file, "r") : NULL;
    if (!f) return 0;
    int n = 0;
    while (fgets(line, sizeof line, f)) {
        if (!growList((void **)listOut, capacity, n + 1, sizeof **listOut)) {
            writeLogWarning("coe5se_page_plugins_cut", "reason=out_of_memory listed=%d", n);
            break;
        }
        PluginEntry *list = *listOut, *p = &list[n];
        memset(p, 0, sizeof *p);
        if (!readFoundLine(line, &p->found)) continue;
        readC5mInfo(p->found.path, p->name, sizeof p->name, p->description, sizeof p->description);
        if (!p->name[0])
            snprintf(p->name, sizeof p->name, "%.*s", (int)(strlen(p->found.name) - strlen(PLUGIN_SUFFIX)), p->found.name);
        p->approvedNow = p->found.state == PLUGIN_UNAPPROVED && p->found.hash[0] && isHashApproved(p->found.hash);
        n++;
    }
    fclose(f);
    return n;
}

static const char *sourceText(const char *source) {
    if (!strcmp(source, "workshop")) return "Steam Workshop";
    if (!strcmp(source, "local")) return "Mods directory";
    return source;
}

static const char *pluginRowNote(const PluginEntry *p) {
    switch (p->found.state) {
    case PLUGIN_FAILED: return " (failed to load)";
    case PLUGIN_CONFLICT: return " (not loaded: name clash)";
    case PLUGIN_REFUSED: return " (not loaded: mod DLLs off)";
    case PLUGIN_UNAPPROVED: return p->approvedNow ? " (approved, loads next launch)" : " (not approved)";
    default: return "";
    }
}

#define PLUGIN_FAILED_TIP(log) "Failed to load. Check " log ". "

static const char *pluginTipNote(const PluginEntry *p) {
    switch (p->found.state) {
    case PLUGIN_FAILED: return PLUGIN_FAILED_TIP(LOG_SHOWN_PATH);
    case PLUGIN_CONFLICT:
        return "Not loaded: duplicate mod or DLL name. Mods directory copy takes priority; otherwise "
               "neither loads. ";
    case PLUGIN_REFUSED: return "Not loaded: no mod DLLs load in this version of CoE5SE. Mods use Lua scripts instead. ";
    case PLUGIN_UNAPPROVED: return "Not loaded: new or changed since last approval. ";
    default: return "";
    }
}

static void coe5sePageScreen(void) {
    static PluginEntry *plugins;
    static int pluginCapacity;
    static ModSetting **page;
    static int pageCapacity;
    int n = readPlugins(&plugins, &pluginCapacity);
    readLoadOrder(0);
    int missing = listModsMissingPlugins(0);
    char tip[2048];
    float width = setupScreenWidth();
    screenMusic();
    writeLog("coe5se_page_opened", "plugins=%d", n);
    for (;;) {
        screenBegin();
        screenTitle(COE5SE_PAGE_TITLE);
        screenWidth(width);

        sectionBegin();
        sectionHeader("Mods with DLLs");
        if (n == 0 && missing == 0) textButton(0, "No mods with DLLs found");
        for (int i = 0; i < n; i++) {
            PluginEntry *p = &plugins[i];
            const FoundLine *f = &p->found;
            const char *version = pluginModVersion(f->path);
            char row[224], heldRow[64] = "", heldTip[PLUGIN_HELD_TIP_SIZE] = "";
            int held = pluginRefusalText(f->name, heldRow, sizeof heldRow, heldTip, sizeof heldTip);
            snprintf(row, sizeof row, "%s%s%s%s", p->name, version[0] ? " " : "", version, held ? heldRow : pluginRowNote(p));
            textButton(0, row);
            snprintf(tip, sizeof tip, "%s\n\n%s%sPlugin: %s. Version: %s. Source: %s.\nFolder: %.200s%s%s",
                     p->description[0] ? p->description : p->name, heldTip, held ? "" : pluginTipNote(p), f->name,
                     version[0] ? version : "none", sourceText(f->source), f->path, f->hash[0] ? "\nSHA-256: " : "", f->hash);
            tooltip(tip);
            if (f->state == PLUGIN_UNAPPROVED && !p->approvedNow) {
                textButton(ID_APPROVE_FIRST + i, "Approve");
                tooltip("Loads this DLL from the next launch on. If an update changes it, it needs approving again.");
            }
        }
        drawModsMissingPlugins(missing);
        sectionEnd();
        drawModRequirements();
        drawSpellProblems();
        drawRitualsLeftOut();
        drawTablesLeftOut();
        drawCustomPlaneProblems();

        finishReading();
        int settingCount = settingsOfModPage(COE5SE_MOD, &page, &pageCapacity);
        drawIniSettings(page, settingCount);
        drawLanguagePick();

        buttonRow();
        textButton(ID_EXIT, "Back");
        bindHotkey(ID_EXIT, UI_KEY_ENTER);
        uiBindKey(ID_EXIT, UI_KEY_ESCAPE);
        settingsPageWaiting++;
        int id = screenWait();
        settingsPageWaiting--;
        if (id == ID_EXIT) {
            applyLanguagePick();
            return;
        }
        clickIniSetting(id, page, settingCount);
        clickLanguagePick(id);
        if (id >= ID_APPROVE_FIRST && id < ID_APPROVE_FIRST + n) {
            PluginEntry *p = &plugins[id - ID_APPROVE_FIRST];
            if (p->found.hash[0] && approveHash(p->found.hash, p->found.name)) p->approvedNow = 1;
            writeResultLog(p->approvedNow, "plugin_approved", "name=%s sha256=%s ok=%d", p->found.name, p->found.hash, p->approvedNow);
        }
    }
}

#include "text_translation.h"

typedef u64 (*MessageBoxFn)(u64, u64, u64, u64, u64, u64, u64, u64);
static MessageBoxFn nextModErrorDialog;
static u64 modErrorDialogWrapper(u64 title, u64 text, u64 a3, u64 a4, u64 a5, u64 a6, u64 a7, u64 a8) {
    char line[512];
    snprintf(line, sizeof line, "%.500s", text ? (const char *)text : "");
    for (char *c = line; *c; c++) if (*c == '\n' || *c == '\r') *c = ' ';
    writeLogError("game_mod_error", "reason=game_reported text=%s", line);
    return nextModErrorDialog(title, text, a3, a4, a5, a6, a7, a8);
}

#include "load_order.h"
#include "platform_warning.h"
#include "stub_update.h"
#include "title_version.h"
#include "ritual_expansion.h"
#include "spell_path_expansion.h"
#include "sidecar.h"
#define VANILLA_SPELL_COUNT 1029
#include "spell_table_move.h"
#include "plane_table_move.h"
#include "player_table_move.h"
#include "factions.h"
#include "mac_site_stubs.h"
#include "table_move.h"
#include "spell_table.h"
#include "spell_paths.h"
#include "content_origin.h"
#include "offset_names.h"
#include "name_lists.h"
#include "monster_flags.h"
#include "monster_hates.h"
#include "monster_ability_words.h"
#include "ritual_words.h"
#include "game_save.h"
#include "save_tail.h"
#include "save_names.h"
#include "missing_mods.h"
#include "personal_mods.h"
#include "host_settings.h"
#include "network_versions.h"
#include "personal_mod_lists.h"
#include "steam_relay.h"
#include "plane_layout.h"
#include "custom_planes.h"
#include "faction_sight.h"
#include "plane_shapes.h"
#include "plane_ground.h"
#include "custom_plane_view.h"
#include "plane_tint.h"
#include "mod_versions.h"
#include "spells_changed.h"
#include "code_check.h"
#include "corpse_kinds.h"
#include "commander_casts.h"
#include "item_slots.h"
#include "item_slot_stats.h"
#include "kill_transforms.h"
#include "weapon_traits.h"
#include "unique_groups.h"
#include "heal_army.h"
#include "look_color.h"
#include "beam_width.h"
#include "weapon_min_range.h"
#include "chain_hits.h"
#include "no_explode.h"
#include "trace_filter.h"
#include "trace_log_file.h"
#include "seal_events.h"
#include "ceremony_rows.h"
#include "data_area_max.h"
#include "map_editor.h"
#include "top_bar_income.h"
#include "square_panel_wrap.h"
#include "computed_hooks.h"
#include "battle_script_traits.h"
#include "commander_lines.h"
#include "lua_scripts.h"
#include "lua_determinism.h"
#include "lua_game_data.h"
#include "content_writes.h"
#include "lua_get_set.h"
#include "strength_index.h"
#include "lua_sites.h"
#include "lua_split_chain.h"
#include "mac_copy_hooks.h"
#include "lua_coe5_table.h"
#include "command_alters.h"
#include "game_code_claims.h"
#include "font_fallback.h"
#include "drawn_text.h"
#include "stored_text.h"
#include "text_wrap.h"
#include "random_events.h"
#include "mod_events.h"
#include "game_events.h"
#include "trait_lines.h"
#include "portal_crossing.h"
#include "lua_ai.h"
#include "lua_play_as.h"
#include "lua_seat_sight.h"
#include "battle_report_seat.h"
#include "shop_offers.h"
#include "rec_bonus.h"
#include "rec_flags.h"
#include "terrain_recruits.h"
#include "class_shop_heroes.h"
#include "lua_units.h"
#include "lua_content_origin.h"
#include "lua_data_files.h"
#include "lua_test_battle.h"
#include "lua_test_unit_state.h"
#include "lua_battle_view.h"
#include "lua_test_field_preview.h"
#include "lua_ui.h"
#include "translation_templates.h"
#include "lua_test_field_input.h"
#include "lua_test_field_final.h"
#include "lua_test_field_inspect.h"
#ifndef __APPLE__
#include "lua_test_field_report.h"
#include "lua_test_field_names.h"
#include "lua_test_field_actor_state.h"
#include "lua_test_field_log.h"
#include "lua_test_field_zoom.h"
#endif
#include "lua_mod_export.h"
#include "lua_game_calls.h"
#include "lua_battle_banish.h"
#include "lua_battle_summon.h"
#include "read_filter.h"
#include "preview_world.h"
#ifndef __APPLE__
#include "lua_test_field_monster_inspect.h"
#endif
#ifndef __APPLE__
#include "lua_test_field_scenery.h"
#endif
#include "lua_loading.h"
#include "game_data.h"
#include "content_travel.h"
#include "plane_words.h"
#include "class_names.h"
#include "language_records.h"
#include "ai_class.h"
#include "plane_pieces.h"
#include "preview_lines.h"
#include "terrain_looks.h"
#include "terrain_scatter.h"
#include "forest_words.h"
#include "tree_starter.h"
#include "terrain_dump.h"
#include "battle_maps.h"
#ifndef __APPLE__
#include "lua_test_field_environment.h"
#include "lua_test_field_actor_body.h"
#include "lua_test_field_deployment.h"
#include "lua_test_field_unique_policy.h"
#endif
#include "lua_transport.h"
#include "transport_deck.h"
#include "transport_site.h"
#include "battle_token_size.h"
#include "event_finders.h"
#include "drown_search.h"
#include "far_summon_count.h"
#include "battle_snapshot.h"
#include "fanpatch/fanpatch_host.h"
#include "transport_carry.h"
#include "forest_move.h"
#include "item_slot_hooks.h"
#include "item_slot_card.h"
#include "attack_init.h"
#include "item_slot_battle.h"
#include "item_slot_weapons.h"
#include "lua_test_field_loadout.h"
#include "item_slot_net.h"
#include "item_slot_replay.h"
#include "battle_replays.h"
#include "monster_growth.h"
#include "custom_afflictions.h"
#include "affliction_words.h"
#include "item_indestructible.h"
#include "item_spell_paths.h"
#include "item_scry.h"
#include "affliction_effects.h"
#include "bless_effects.h"
#include "bless_pools.h"
#include "bless_draws.h"
#include "lan_join_notice.h"
#include "faction_words.h"
#include "faction_movers.h"
#include "faction_saves.h"
#include "faction_names.h"
#include "ritual_menus.h"
#include "copied_ritual.h"
#include "reform_banish_planes.h"

static void logHeaderEnd(void) {
    static char order[16384];
    size_t n = 0;
    order[0] = '\0';
    for (int k = 0; k < orderedModCount; k++)
        appendText(order, sizeof order, &n, "%s%s", k ? "," : "", orderedMods[loadOrder[k]].name);
    writeLog("log_header_mods", "count=%d order=%s", orderedModCount, order);
    writeLog(LOG_HEADER_END_EVENT, "game_build=%s game_version=%s api=%d", gameBuildId, gameBuild ? gameBuild->gameVersion : "unknown",
             PLUGIN_API_VERSION);
}

BOOL WINAPI DllMain(HINSTANCE dll, DWORD reason, LPVOID reserved) {
    (void)reserved;
    if (reason != DLL_PROCESS_ATTACH) return TRUE;
    DisableThreadLibraryCalls(dll);
    commonInit("coe5se");
#ifndef __APPLE__
    if (!GetModuleHandleA(LOADER_DLL_NAME)) {
        notStartedByLoader = 1;
        writeLogError("coe5se_inactive", "reason=not_started_by_loader loader=%s", LOADER_DLL_NAME);
    }
#endif
    return TRUE;
}

__declspec(dllexport) void coe5seStart(void) {
    startCoe5se("coe5se_start");
}

static void startCoe5se(const char *via) {
    static int started;
    if (started || notStartedByLoader) return;
    started = 1;
    writeLog("coe5se_start", "via=%s", via);
    if (isOfficialLaunch()) {
        startOfficialMode();
        return;
    }
#ifndef __APPLE__
    installCrashFilter();
#endif
    identifyGameBuild();
    writeVersionLog();
    if (!gameBuild) {
        int blockFound = findOfficialLobbyCall();
        pluginsDeclined = !askLoadOnUnknownGame(blockFound);
        writeLog("unknown_game_answer", "load=%d", !pluginsDeclined);
        if (pluginsDeclined) {
            installOfficialBlock();
            int modCommand = wrapSite(SITE_MOD_COMMAND, (void *)declinedModCommandHook, (void **)&nextModCommand);
            writeResultLog(modCommand, "mod_command_hook_installed", "ok=%d declined=1", modCommand);
            int eventLine = wrapSite(SITE_EVENT_LINE, (void *)declinedEventLineHook, (void **)&nextEventLine);
            writeResultLog(eventLine, "event_line_hook_installed", "ok=%d declined=1", eventLine);
            return;
        }
    }
    checkNameBoxCode();
    if (featureOn(FEATURE_EVENT_FINDERS)) eventFindersInit();
    if (featureOn(FEATURE_BATTLE_SNAPSHOT)) battleSnapshotInit();
    if (featureOn(FEATURE_STRENGTH_INDEX)) strengthIndexInit();
    if (featureOn(FEATURE_DROWN_SEARCH)) drownSearchInit();
    if (featureOn(FEATURE_FAR_SUMMON_COUNT)) farSummonCountInit();
#ifndef __APPLE__
    if (featureOn(FEATURE_TRACE_LOG_FILE)) traceLogFileInit();
    if (featureOn(FEATURE_STACK_COOKIE)) installStackCookieHook();
#endif
    if (featureOn(FEATURE_MAIN_MENU)) installMenuHook();
    if (featureOn(FEATURE_MAIN_MENU)) installTitleVersionLine();
    int modErrorHook = wrapSite(SITE_MOD_ERROR_DIALOG, (void *)modErrorDialogWrapper, (void **)&nextModErrorDialog);
    writeResultLog(modErrorHook, "mod_error_hook_installed", "ok=%d", modErrorHook);
    int textFormat = wrapSite(SITE_TEXT_FORMAT, (void *)textFormatHook, (void **)&nextTextFormat);
    int textBuild = wrapSite(SITE_TEXT_BUILD, (void *)textBuildHook, (void **)&nextTextBuild);
    int modCommand = wrapSite(SITE_MOD_COMMAND, (void *)modCommandHook, (void **)&nextModCommand);
    int modsScreen = wrapSite(SITE_MAIN_MENU_MODS_SCREEN, (void *)modsScreenWrapper, (void **)&nextModsScreen);
    writeResultLog(modsScreen, "restart_prompt_installed", "ok=%d", modsScreen);
    writeResultLog(modCommand, "mod_command_hook_installed", "ok=%d", modCommand);
    writeLog("translation_reach_installed", "text_format=%d text_build=%d", textFormat, textBuild);
    if (featureOn(FEATURE_GAME_MENU)) installGameMenuHooks();
    if (featureOn(FEATURE_GAME_MENU)) installFileBrowserBounds();
    if (featureOn(FEATURE_GAME_MENU)) installWaitIdBounds();
    if (featureOn(FEATURE_GAME_MENU)) installInlinedButtonRows();
    if (featureOn(FEATURE_MAP_EDITOR)) installMapEditorHooks();
    if (featureOn(FEATURE_COMMANDER_LINES)) installCommanderLineHooks();
#ifndef __aarch64__
    if (featureOn(FEATURE_GAME_SAVE)) gameSaveInit();
#endif
    if (featureOn(FEATURE_KEY_ACTIONS)) keyRebindInit();
    if (featureOn(FEATURE_FONT_FALLBACK)) fontFallbackInit();
    int textWrapIn = featureOn(FEATURE_TEXT_WRAP) && textWrapInit();
    if (featureOn(FEATURE_DRAWN_TEXT)) drawnTextInit(textWrapIn);
    if (drawnText.installed) storedTextInit();
    if (featureOn(FEATURE_NEEDS_WORD)) needsCoe5seInit();
    fallbackFontWordInit();
    if (featureOn(FEATURE_RITUAL_EXPANSION)) ritualExpansionInit();
    if (featureOn(FEATURE_SPELL_TABLE_MOVE)) spellTableMoveInit();
    if (featureOn(FEATURE_TABLE_MOVES)) tableMovesInit();
    if (featureOn(FEATURE_SPELL_PATH_EXPANSION)) spellPathExpansionInit();
    if (featureOn(FEATURE_FANPATCH)) fanpatchInstall();
    installMessageBoxOneButton();
    installOfficialBlock();
    saveTailInit();
    if (featureOn(FEATURE_MISSING_MODS)) missingModsInit();
    if (featureOn(FEATURE_SAVE_COUNT)) installSaveCountHook();
    if (featureOn(FEATURE_MOD_VERSIONS)) modVersionsInit();
    if (featureOn(FEATURE_SPELL_WORDS)) spellWordsInit();
    if (featureOn(FEATURE_SPELL_PATH_WORDS)) spellPathWordsInit();
    if (featureOn(FEATURE_PLANE_WORDS)) planeWordsInit();
    if (featureOn(FEATURE_FACTION_WORDS)) factionWordsInit();
    if (featureOn(FEATURE_TERRAIN_LOOKS)) terrainLooksWordsInit();
    if (featureOn(FEATURE_TERRAIN_LOOKS)) terrainScatterWordsInit();
    if (featureOn(FEATURE_FOREST_WORDS)) forestWordsInit();
    if (featureOn(FEATURE_TERRAIN_LOOKS)) terrainDumpInit();
    if (featureOn(FEATURE_BATTLE_MAPS)) battleMapWordsInit();
    if (featureOn(FEATURE_MONSTER_FLAGS)) monsterFlagWordsInit();
    if (featureOn(FEATURE_HATES)) hatesWordsInit();
    if (featureOn(FEATURE_ABILITY_WORDS)) abilityWordsInit();
    if (featureOn(FEATURE_PLANE_WORDS)) reformBanishWordsInit();
    if (featureOn(FEATURE_UNIQUE_GROUPS)) uniqueGroupsInit();
    if (featureOn(FEATURE_RITUAL_WORDS)) ritualWordsInit();
    if (featureOn(FEATURE_RITUAL_WORDS)) itemScryInit();
    if (featureOn(FEATURE_CORPSE_KINDS)) corpseKindsInit();
    if (featureOn(FEATURE_CORPSE_KINDS)) killTransformsInit();
    if (featureOn(FEATURE_RITUAL_WORDS)) commanderCastsInit();
    if (featureOn(FEATURE_RITUAL_WORDS)) installRitualMenus();
    if (featureOn(FEATURE_ITEM_SLOTS)) itemSlotsInit();
    carrierWordsInit();
    transportWordsInit();
    if (featureOn(FEATURE_CUSTOM_AFFLICTIONS)) customAfflictionsInit();
    if (featureOn(FEATURE_BLESS_POOLS)) blessPoolsInit();
    if (featureOn(FEATURE_WEAPON_TRAITS)) weaponTraitsInit();
    if (featureOn(FEATURE_SPELL_WORDS)) healArmyInit();
    if (featureOn(FEATURE_GROWTH)) growthInit();
    if (featureOn(FEATURE_BATTLE_TOKENS)) battleTokenWordsInit();
    if (featureOn(FEATURE_WEAPON_TRAITS)) beamWidthInit();
    if (featureOn(FEATURE_WEAPON_TRAITS)) minRangeInit();
    if (featureOn(FEATURE_WEAPON_TRAITS)) chainInit();
    if (featureOn(FEATURE_WEAPON_TRAITS)) lookColorInit();
    if (featureOn(FEATURE_WEAPON_TRAITS)) traitLinesInit();
    if (featureOn(FEATURE_NO_EXPLODE)) noExplodeInit();
    if (featureOn(FEATURE_RANDOM_EVENTS)) randomEventsInit();
    if (featureOn(FEATURE_NAME_LISTS)) nameListsInit();
    if (featureOn(FEATURE_AI_CLASS)) aiClassInit();
    if (featureOn(FEATURE_AI_CLASS)) classWordsInit();
    if (featureOn(FEATURE_MAXDATA)) maxdataWordInit();
    if (featureOn(FEATURE_PERSONALMOD)) modKindWordsInit();
    if (featureOn(FEATURE_LAN_SCRIPTS)) lanScriptsInit();
    if (featureOn(FEATURE_LAN_SCRIPTS)) gameDataInit();
    if (featureOn(FEATURE_SIDECAR)) sidecarInit();
    if (featureOn(FEATURE_PLUGIN_CHECKS)) pluginStartInit();
    if (featureOn(FEATURE_MOD_SETTINGS)) modSettingsInit();
#ifdef _WIN32
    if (featureOn(FEATURE_MOD_SETTINGS)) initPlayerNumberCache(nextModsRun != NULL);
#endif
    if (featureOn(FEATURE_LOAD_ORDER)) loadOrderInit();
#ifdef __APPLE__
    static const GraphicsMacHost graphicsHost = {.pointCall = pointCustomPlaneCall, .makeDataWritable = makeGameDataWritable};
    if (featureOn(FEATURE_MAP_RENDERING)) coe5seGraphicsMacHost(&graphicsHost);
#endif
    if (featureOn(FEATURE_MAP_RENDERING)) { applySavedGraphicsVendor(); coe5seGraphicsInit(&API, userDir()); }
    if (featureOn(FEATURE_STEAM_RELAY)) steamRelayInit();
#ifdef COE5SE_EXTRA_START
    COE5SE_EXTRA_START();
#endif
}
