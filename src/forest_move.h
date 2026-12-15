#pragma once

#define MOVE_WORD_POINT         1000
#define MOVE_WORD_STEP          2000
#define MOVE_WORD_WALL          99000
#define MOVE_WORD_AIR_FLAGS     0x1000008000000081ULL
#define MOVE_WORD_WIDEN         0x8000000081ULL

static int gameTerrainMoveTaken(unsigned long long bits, unsigned long long army) {
    const unsigned long long swamp = 1ULL << 29, mountain = 1ULL << 16, desert = 1ULL << 3, mountainOrHuge = 1ULL << 57;
    if ((bits & swamp) && (army & 0x20)) return 1;
    if ((bits & mountain) && (army & 0x100)) return 1;
    if (army & 0x2) return 0;
    if (bits & mountain) return (army & mountainOrHuge) != 0;
    return (bits & desert) && (army & 0x400);
}

static const struct {
    const char *word;
    unsigned long long terrains;
    const char *label, *text;
    int icon;
    const char *file;
} MOVE_WORDS[MOVE_WORD_COUNT] = {
    {FOREST_MOVE_WORD, TERRAIN_FLAG_FOREST, "Forest Move", "The cost of entering a forest square is reduced by two for units with forest move.",
     TRAIT_LINE_DEFAULT_ICON, "./icons/forest_move.tga"},
    {JUNGLE_MOVE_WORD, TERRAIN_FLAG_JUNGLE, "Jungle Move", "The cost of entering a jungle square is reduced by two for units with jungle move.",
     TRAIT_LINE_DEFAULT_ICON, "./icons/jungle_move.tga"},
};

static struct {
    unsigned char *flags[2];
    int counts[2];
    int any;
} moveWords;
static int moveWordsWrapState;
typedef int (*SquareMoveCostFn)(int commander, int x, int y, int flag);
static SquareMoveCostFn nextMoveWordsCost;
static unsigned long long (*moveWordsArmyFlagsForTests)(int commander);
static unsigned long long (*moveWordsUnitFlagsForTests)(int unit);

static int moveWordNumber(const char *word) {
    for (int w = 0; w < MOVE_WORD_COUNT; w++)
        if (!strcmp(word, MOVE_WORDS[w].word)) return w;
    return -1;
}

static unsigned moveWordsOf(int kind, int index) {
    return index >= 0 && index < moveWords.counts[kind] && moveWords.flags[kind] ? moveWords.flags[kind][index] : 0;
}

static int moveWordOf(int word, int kind, int index) {
    return (moveWordsOf(kind, index) >> word) & 1;
}

static void installMoveWordsWrap(void);

static int setMoveWord(int word, int kind, int index, int on) {
    int records = tableRecords(kind == MOVE_WORD_MONSTER ? TABLE_MONSTER : TABLE_ITEM);
    if (word < 0 || word >= MOVE_WORD_COUNT || index < 0 || index >= records) return 0;
    if (index >= moveWords.counts[kind]) {
        if (!on) return 1;
        unsigned char *grown = realloc(moveWords.flags[kind], (size_t)records);
        if (!grown) return 0;
        memset(grown + moveWords.counts[kind], 0, (size_t)(records - moveWords.counts[kind]));
        moveWords.flags[kind] = grown;
        moveWords.counts[kind] = records;
    }
    unsigned char bit = (unsigned char)(1u << word);
    moveWords.flags[kind][index] = (unsigned char)(on ? moveWords.flags[kind][index] | bit : moveWords.flags[kind][index] & ~bit);
    if (on) {
        moveWords.any = 1;
        installMoveWordsWrap();
    }
    return 1;
}

static void copyMoveWords(int kind, int source, int target) {
    if (!moveWords.any && !moveWordsOf(kind, target)) return;
    for (int w = 0; w < MOVE_WORD_COUNT; w++)
        if (!setMoveWord(w, kind, target, moveWordOf(w, kind, source)))
            writeLogWarning("move_word_copy_refused", "word=%s kind=%d target=%d reason=out_of_memory", MOVE_WORDS[w].word, kind, target);
}

static void moveWordsBeforePass(int level) {
    if (level != 2) return;
    for (int kind = 0; kind < 2; kind++)
        if (moveWords.flags[kind]) memset(moveWords.flags[kind], 0, (size_t)moveWords.counts[kind]);
    moveWords.any = 0;
}

static void moveWordsClearLineHook(const char *line, size_t len, int level) {
    if (level != 2 || !moveWords.any || len != sizeof "clearmove" - 1 || strncmp(line, "clearmove", len)) return;
    int monster = G32(RVA_MONSTER_CURRENT), item = G32(RVA_ITEM_CURRENT);
    for (int w = 0; w < MOVE_WORD_COUNT; w++) {
        if (monster >= 0) setMoveWord(w, MOVE_WORD_MONSTER, monster, 0);
        else if (item >= 0) setMoveWord(w, MOVE_WORD_ITEM, item, 0);
    }
}

static int moveWordLineHook(const char *line, size_t len, int mod, int level) {
    int word = -1;
    for (int w = 0; w < MOVE_WORD_COUNT && word < 0; w++)
        if (len == strlen(MOVE_WORDS[w].word) && !strncmp(line, MOVE_WORDS[w].word, len)) word = w;
    if (word < 0) return 0;
    if (level != 2) return word == MOVE_WORD_JUNGLE;
    int monster = G32(RVA_MONSTER_CURRENT), item = G32(RVA_ITEM_CURRENT);
    if (monster < 0 && item < 0) {
        if (word != MOVE_WORD_JUNGLE) return 0;
        refuseC5mLine(MOVE_WORDS[word].word, spellModName(mod), "no_monster_or_item", "line=%d", G32(RVA_MOD_LINE));
        return 1;
    }
    int on = !isFlagOff(line + len);
    int kind = monster >= 0 ? MOVE_WORD_MONSTER : MOVE_WORD_ITEM, index = monster >= 0 ? monster : item;
    if (!setMoveWord(word, kind, index, on)) {
        refuseC5mLine(MOVE_WORDS[word].word, spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
        return 1;
    }
    writeLog("move_word", "word=%s kind=%s index=%d on=%d mod=%d", MOVE_WORDS[word].word, kind ? "item" : "monster", index, on, mod);
    return 1;
}

static unsigned unitMoveWords(int u) {
    unsigned words = moveWordsOf(MOVE_WORD_MONSTER, unitMonsterNumber(u));
    int positions = unitExtraItemCount(u) ? ITEM_POSITION_MAX : UNIT_ITEM_SLOTS;
    for (int i = 0; i < positions; i++) words |= moveWordsOf(MOVE_WORD_ITEM, unitItemAt(u, i));
    return words;
}

static int armyMoveWords(int commander, unsigned words) {
    if (commander < 0 || commander >= COMMANDER_TABLE_MAX || commander > G32(RVA_LAST_COMMANDER)) return 0;
    int unit = G32(RVA_COMMANDERS + (size_t)commander * COMMANDER_SIZE), last = G32(RVA_UNIT_COUNT);
    if (unit < 0 || unit > last || unit >= UNIT_TABLE_MAX) return 0;
    CarriedArmy a;
    int carried = carriersDeclared() && carriedArmy(commander, &a);
    for (int u = 0; u <= last && u < UNIT_TABLE_MAX; u++) {
        size_t at = (size_t)u * UNIT_SIZE;
        if (u != unit && ((int)G32(RVA_UNIT_LEADER + at) != commander || (short)G16(RVA_UNIT_HP + at) < 1)) continue;
        if ((short)G16(RVA_UNIT_MONSTER + at) < 0 || (carried && !carrierPlaces(u, a.need))) continue;
        unsigned long long flags = moveWordsUnitFlagsForTests ? moveWordsUnitFlagsForTests(u) : GAME_FN(unsigned long long (*)(int), RVA_UNIT_FLAGS)(u);
        if (!(unitMoveWords(u) & words) && !(flags & MOVE_WORD_WIDEN)) return 0;
    }
    return 1;
}

static unsigned long long moveWordsArmyFlags(int commander) {
    if (moveWordsArmyFlagsForTests) return moveWordsArmyFlagsForTests(commander);
    return ((unsigned long long (*)(int))siteEntry(SITE_COMMANDER_MOVE_FLAGS, GAME_PTR(RVA_ARMY_MOVE_FLAGS)))(commander);
}

static int moveWordsCost(int commander, int x, int y, int flag) {
    int cost = nextMoveWordsCost(commander, x, y, flag);
    if (!moveWords.any || cost <= MOVE_WORD_POINT || cost >= MOVE_WORD_WALL || x < 0 || x >= MAP_COLUMNS_MAX || y < 0 || y >= MAP_COLUMN_SQUARES) return cost;
    int terrain = *(const short *)(squareRecordAt(x, y) + SQUARE_TERRAIN_TYPE);
    if (terrain < 0 || terrain >= TERRAIN_TABLE_MAX) return cost;
    const unsigned char *record = GAME_PTR(RVA_TERRAIN_TABLE) + (size_t)terrain * TERRAIN_SIZE;
    unsigned long long bits;
    memcpy(&bits, record + TERRAIN_FLAGS, sizeof bits);
    short apcost = *(const short *)(record + TERRAIN_APCOST);
    unsigned words = 0;
    for (int w = 0; w < MOVE_WORD_COUNT; w++)
        if (bits & MOVE_WORDS[w].terrains) words |= 1u << w;
    if (!words || apcost == 9 || apcost >= 99) return cost;
    unsigned long long army = moveWordsArmyFlags(commander);
    if (army & MOVE_WORD_AIR_FLAGS) return cost;
    if (gameTerrainMoveTaken(bits, army)) return cost;
    if (!armyMoveWords(commander, words)) return cost;
    cost -= (army & 0x2) ? MOVE_WORD_STEP - MOVE_WORD_POINT : MOVE_WORD_STEP;
    return cost < MOVE_WORD_POINT ? MOVE_WORD_POINT : cost;
}

static int squareMoveCostThroughSite(int commander, int x, int y, int flag) {
    return ((SquareMoveCostFn)siteEntry(SITE_SQUARE_MOVE_COST, GAME_PTR(RVA_SQUARE_MOVE_COST)))(commander, x, y, flag);
}

static void installMoveWordsWrap(void) {
    if (moveWordsWrapState) return;
    const char *reason = NULL;
    int ok = insertWrap(SITE_SQUARE_MOVE_COST, (void *)moveWordsCost, (void **)&nextMoveWordsCost, (WrapPlace){.priority = INT_MIN}, "coe5se", &reason);
    moveWordsWrapState = ok ? 1 : -1;
    writeResultLog(ok, "move_words_installed", "site=square_move_cost reason=%s", ok ? "none" : reason);
}

static void addMoveWordTraitLines(void) {
    for (int w = 0; w < MOVE_WORD_COUNT; w++) {
        int id = addTraitLine(MOVE_WORDS[w].label, MOVE_WORDS[w].text, MOVE_WORDS[w].icon, -1, 0, -1);
        if (id >= 0) traitLines[id].file = MOVE_WORDS[w].file;
    }
}

static unsigned moveWordCardLines(int unit, int item) {
    unsigned words = item >= 0 ? moveWordsOf(MOVE_WORD_ITEM, item) : unitMoveWords(unit), count = 0;
    if (!words) return 0;
    findOwnTraitPictures();
    for (int w = 0; w < MOVE_WORD_COUNT; w++) {
        if (!(words & (1u << w))) continue;
        int line = -1;
        for (int i = 0; i < traitLineCount && line < 0; i++)
            if (traitLines[i].lua < 0 && !traitLines[i].resBit && !strcmp(traitLines[i].label, MOVE_WORDS[w].label)) line = i;
        if (GAME_FN(AbilityLineFn, RVA_ABILITY_LIST)(line >= 0 ? traitLineIcon(&traitLines[line]) : MOVE_WORDS[w].icon, "%s", MOVE_WORDS[w].label)) count++;
    }
    return count;
}
