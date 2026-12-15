#pragma once

#define BLESS_POOLS_MAX        200
#define BLESS_GAME_POOLS       2
#define BLESS_POOL_SLOTS       (BLESS_GAME_POOLS + BLESS_POOLS_MAX)
#define BLESS_POOL_LINES_MAX   200
#define BLESS_CHANCE_MAX       1000
#define BLESS_POOL_NAME_SIZE   64
#define BLESS_DRAW_TRIES       1000
#define BLESS_KIND_FIRST       0x10000
#define BLESS_KIND_STEP        102
#define BLESS_KIND_NO_ROLL     101
#define BLESS_POOLS_VERSION    1
#define BLESS_GAIN_LINES_MAX   10000
#define BLESS_PLAYERS          PLAYER_SLOTS_MOVED

typedef struct { short effect, chance; int amount, cap; unsigned char game; } BlessLine;

typedef struct {
    char name[BLESS_POOL_NAME_SIZE];
    char mod[64];
    int declared;
    int touched;
    int lineCount;
    BlessLine lines[BLESS_POOL_LINES_MAX];
} BlessPool;

static BlessPool *blessPools;
static int blessPoolCount;

typedef struct { short player, pool, effect; int amount; } BlessEntry;
static BlessEntry *blessEntries;
static int blessEntryCount, blessEntryCapacity;
static int (*blessSums)[BLESS_EFFECT_COUNT];
static unsigned blessPlayerRoutes[BLESS_PLAYERS];
static unsigned long long blessPlayerFlags[BLESS_PLAYERS], blessPlayerMoves[BLESS_PLAYERS];
static int blessEntryPlayers;
static int blessPoolsState;
static int installBlessPools(void);
static void installBlessRoutes(unsigned routes);

// ---- The pools ----------------------------------------------------------------------------------
static const char *const BLESS_GAME_POOL_NAMES[BLESS_GAME_POOLS] = {"Blessed", "Dark Blessing"};

typedef struct { const char *effect; short chance; int amount, cap; } BlessSeed;
static const BlessSeed BLESS_EL_SEEDS[] = {
    {"morale", 126, 1, 3}, {"hp", 252, 1, 50}, {"mr", 126, 1, 3}, {"str", 126, 1, 1},
    {"str", 10, 1, 2}, {"protection", 10, 1, 2}, {"awe", 10, 1, 3}, {"fireaura", 10, 2, 3}, {"pierceres", 10, 1, 1},
    {"Divine Protection", 10, 3, 6}, {"holyvengeance", 10, 1, 3},
};
static const BlessSeed BLESS_DARK_SEEDS[] = {
    {"str", 1, 1, 4}, {"protection", 1, 1, 3}, {"fear", 1, 1, 1}, {"fireaura", 1, 2, 6}, {"fireres", 1, 50, 100}, {"coldres", 1, 50, 100},
    {"shockres", 1, 50, 50}, {"poisonres", 1, 50, 50}, {"varregen", 1, 5, 10}, {"acutesenses", 1, 1, 1}, {"hp", 3, 2, 80},
};

static void seedGameBlessPool(int pool) {
    const BlessSeed *seeds = pool == 0 ? BLESS_EL_SEEDS : BLESS_DARK_SEEDS;
    int n = pool == 0 ? (int)(sizeof BLESS_EL_SEEDS / sizeof BLESS_EL_SEEDS[0]) : (int)(sizeof BLESS_DARK_SEEDS / sizeof BLESS_DARK_SEEDS[0]);
    BlessPool *p = &blessPools[pool];
    p->lineCount = 0, p->touched = 0, p->declared = 1;
    for (int i = 0; i < n; i++) {
        const char *name = seeds[i].effect;
        int e = blessEffectNamed(name, strchr(name, ' ') || (name[0] >= 'A' && name[0] <= 'Z'));
        if (e < 0) continue;
        p->lines[p->lineCount++] = (BlessLine){(short)e, seeds[i].chance, seeds[i].amount, seeds[i].cap, 1};
    }
}

static int ensureBlessPools(void) {
    if (blessPools) return 1;
    blessPools = calloc(BLESS_POOL_SLOTS, sizeof *blessPools);
    blessSums = calloc(BLESS_PLAYERS, sizeof *blessSums);
    if (!blessPools || !blessSums) {
        free(blessPools), free(blessSums);
        blessPools = NULL, blessSums = NULL;
        writeLogError("bless_pools_refused", "reason=out_of_memory");
        return 0;
    }
    for (int g = 0; g < BLESS_GAME_POOLS; g++) {
        snprintf(blessPools[g].name, sizeof blessPools[g].name, "%s", BLESS_GAME_POOL_NAMES[g]);
        seedGameBlessPool(g);
    }
    blessPoolCount = BLESS_GAME_POOLS;
    return 1;
}

static int findBlessPool(const char *name) {
    for (int p = 0; blessPools && p < blessPoolCount; p++)
        if (!strcasecmp(blessPools[p].name, name)) return p;
    return -1;
}

static int addBlessPool(const char *name) {
    if (!ensureBlessPools() || blessPoolCount >= BLESS_POOL_SLOTS) return -1;
    BlessPool *p = &blessPools[blessPoolCount];
    memset(p, 0, sizeof *p);
    snprintf(p->name, sizeof p->name, "%s", name);
    return blessPoolCount++;
}

// ---- The store: each player's amounts -----------------------------------------------------------------
static int blessListAmount(int player, int e) {
    return blessSums && player >= 0 && player < BLESS_PLAYERS && e >= 0 ? blessSums[player][e] : 0;
}

static void sumBlessPlayer(int player) {
    if (!blessSums || player < 0 || player >= BLESS_PLAYERS) return;
    int held = blessPlayerRoutes[player] != 0;
    memset(blessSums[player], 0, sizeof blessSums[player]);
    blessPlayerRoutes[player] = 0, blessPlayerFlags[player] = blessPlayerMoves[player] = 0;
    for (int i = 0; i < blessEntryCount; i++)
        if (blessEntries[i].player == player) blessSums[player][blessEntries[i].effect] += blessEntries[i].amount;
    for (int e = 0; e < BLESS_EFFECT_COUNT; e++) {
        if (blessSums[player][e] <= 0) continue;
        const BlessEffect *x = &BLESS_EFFECTS[e];
        blessPlayerRoutes[player] |= 1u << x->route;
        if (x->route == BLESS_ROUTE_FLAG) blessPlayerFlags[player] |= 1ULL << x->bit;
        if (x->route == BLESS_ROUTE_MOVE) blessPlayerMoves[player] |= 1ULL << x->bit;
    }
    blessEntryPlayers += (blessPlayerRoutes[player] != 0) - held;
    if (blessPlayerRoutes[player]) installBlessRoutes(blessPlayerRoutes[player]);
}

static int addBlessEntry(int player, int pool, int e, int amount) {
    for (int i = 0; i < blessEntryCount; i++)
        if (blessEntries[i].player == player && blessEntries[i].pool == pool && blessEntries[i].effect == e) {
            blessEntries[i].amount += amount;
            sumBlessPlayer(player);
            return 1;
        }
    if (!growList((void **)&blessEntries, &blessEntryCapacity, blessEntryCount + 1, sizeof blessEntries[0])) {
        writeLogError("bless_entry_refused", "reason=out_of_memory player=%d entries=%d", player, blessEntryCount);
        return 0;
    }
    blessEntries[blessEntryCount++] = (BlessEntry){(short)player, (short)pool, (short)e, amount};
    sumBlessPlayer(player);
    return 1;
}

static void clearBlessEntries(int player) {
    int kept = 0;
    for (int i = 0; i < blessEntryCount; i++)
        if (player >= 0 && blessEntries[i].player != player) blessEntries[kept++] = blessEntries[i];
    blessEntryCount = kept;
    for (int p = 0; p < BLESS_PLAYERS; p++)
        if (player < 0 || p == player) sumBlessPlayer(p);
}

// ---- The block and its words ----------------------------------------------------------------------
static struct {
    int open, pool, mod;
    unsigned fileId;
    int refused;
    int line;
} blessBlock = {0, -1, -1, 0, 0, 0};

typedef struct { int ritual, pool, line; char mod[64]; } BlessGainLine;
static BlessGainLine *blessGainLines;
static int blessGainLineCount, blessGainLineCapacity;

static void finishBlessBlock(void) { blessBlock.open = 0, blessBlock.pool = -1; }

static void openBlessBlock(int mod, int pool, int refused) {
    blessBlock.open = 1, blessBlock.pool = pool, blessBlock.mod = mod, blessBlock.refused = refused;
    blessBlock.fileId = modFileNow(), blessBlock.line = G32(RVA_MOD_LINE);
}

static int readBlessPoolName(const char *word, const char *args, int mod, char *name) {
    const char *p = args;
    int length = readSpellQuoted(&p, name, BLESS_POOL_NAME_SIZE);
    const char *reason = length <= 0 ? "no_name" : length >= BLESS_POOL_NAME_SIZE ? "name_too_long" : !isLineEnd(p) ? "bad_value" : NULL;
    if (!reason) return 1;
    refuseC5mLine(word, spellModName(mod), reason, "line=%d text=%.60s max=%d", G32(RVA_MOD_LINE), args, BLESS_POOL_NAME_SIZE - 1);
    return 0;
}

static void newblesspoolLine(const char *args, int mod, int level) {
    if (level != 2) return;
    finishSpellBlock();
    finishBlessBlock();
    clearParserCurrentRecords();
    char name[BLESS_POOL_NAME_SIZE];
    if (!readBlessPoolName("newblesspool", args, mod, name)) return openBlessBlock(mod, -1, 1);
    if (!ensureBlessPools()) return openBlessBlock(mod, -1, 1);
    int pool = findBlessPool(name);
    if (pool >= 0 && pool < BLESS_GAME_POOLS) {
        refuseC5mLine("newblesspool", spellModName(mod), "game_pool", "line=%d name=%.63s", G32(RVA_MOD_LINE), name);
        return openBlessBlock(mod, -1, 1);
    }
    if (pool < 0 && (pool = addBlessPool(name)) < 0) {
        refuseC5mLine("newblesspool", spellModName(mod), "too_many_pools", "line=%d name=%.63s max=%d", G32(RVA_MOD_LINE), name, BLESS_POOLS_MAX);
        return openBlessBlock(mod, -1, 1);
    }
    BlessPool *p = &blessPools[pool];
    if (!p->declared) {
        p->declared = 1, p->lineCount = 0;
        snprintf(p->mod, sizeof p->mod, "%s", spellModName(mod));
    }
    openBlessBlock(mod, pool, 0);
    installBlessPools();
}

static void selectblesspoolLine(const char *args, int mod, int level) {
    if (level != 2) return;
    finishSpellBlock();
    finishBlessBlock();
    clearParserCurrentRecords();
    char name[BLESS_POOL_NAME_SIZE];
    if (!readBlessPoolName("selectblesspool", args, mod, name)) return openBlessBlock(mod, -1, 1);
    if (!ensureBlessPools()) return openBlessBlock(mod, -1, 1);
    int pool = findBlessPool(name);
    if (pool < 0 || !blessPools[pool].declared) {
        refuseC5mLine("selectblesspool", spellModName(mod), "unknown_pool", "line=%d name=%.63s", G32(RVA_MOD_LINE), name);
        return openBlessBlock(mod, -1, 1);
    }
    openBlessBlock(mod, pool, 0);
    installBlessPools();
}

static BlessPool *blessBlockPool(const char *word, int mod, int level) {
    if (level != 2) return NULL;
    if (blessBlock.open && !blessBlock.refused && blessBlock.pool >= 0) return &blessPools[blessBlock.pool];
    refuseC5mLine(word, spellModName(mod), "no_bless_pool", "line=%d", G32(RVA_MOD_LINE));
    return NULL;
}

static int readBlessEffect(const char **p, const char *word, int mod, const char *args) {
    char name[64];
    skipSpaces(p);
    int quoted = **p == '"';
    if (quoted) {
        if (readSpellQuoted(p, name, sizeof name) <= 0) {
            refuseC5mLine(word, spellModName(mod), "no_effect", "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
            return -1;
        }
    } else {
        size_t len = strcspn(*p, " \t\r\n");
        if (!len) {
            refuseC5mLine(word, spellModName(mod), "no_effect", "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
            return -1;
        }
        snprintf(name, sizeof name, "%.*s", (int)(len < sizeof name ? len : sizeof name - 1), *p);
        *p += len;
    }
    int e = blessEffectNamed(name, quoted);
    if (e >= 0) return e;
    for (size_t i = 0; !quoted && i < sizeof BLESS_LEFT_OUT / sizeof BLESS_LEFT_OUT[0]; i++)
        if (!strcmp(BLESS_LEFT_OUT[i].name, name)) {
            refuseC5mLine(word, spellModName(mod), "left_out", "line=%d effect=%s why=%s", G32(RVA_MOD_LINE), name, BLESS_LEFT_OUT[i].why);
            return -1;
        }
    refuseC5mLine(word, spellModName(mod), "unknown_effect", "line=%d effect=%.63s", G32(RVA_MOD_LINE), name);
    return -1;
}

static void touchBlessPool(BlessPool *p) {
    if (p - blessPools < BLESS_GAME_POOLS) p->touched = 1;
}

static void addblessLine(const char *args, int mod, int level) {
    BlessPool *p = blessBlockPool("addbless", mod, level);
    if (!p) return;
    const char *at = args;
    int e = readBlessEffect(&at, "addbless", mod, args);
    if (e < 0) return;
    const BlessEffect *x = &BLESS_EFFECTS[e];
    long long chance = 0, amount = x->fixed, cap = x->fixed;
    const char *reason = NULL;
    if (!readSpellNumber(&at, &chance)) reason = "no_chance";
    else if (chance < 1 || chance > BLESS_CHANCE_MAX) reason = "bad_chance";
    else if (x->fixed) {
        skipSpaces(&at);
        if (!isLineEnd(at)) reason = "takes_no_amount";
    } else if (!readSpellNumber(&at, &amount) || !readSpellNumber(&at, &cap)) reason = "no_amount";
    else if (skipSpaces(&at), !isLineEnd(at)) reason = "bad_value";
    else if (amount < 1 || amount > INT_MAX) reason = "bad_amount";
    else if (cap < 1 || cap > INT_MAX) reason = "bad_cap";
    else if (x->capMax && cap > x->capMax) reason = "cap_too_high";
    if (!reason && p->lineCount >= BLESS_POOL_LINES_MAX) reason = "too_many_lines";
    if (reason) {
        refuseC5mLine("addbless", spellModName(mod), reason, "line=%d pool=%.63s effect=%s text=%.60s chance_max=%d lines_max=%d cap_max=%d", G32(RVA_MOD_LINE),
                      p->name, x->name, args, BLESS_CHANCE_MAX, BLESS_POOL_LINES_MAX, x->capMax);
        return;
    }
    p->lines[p->lineCount++] = (BlessLine){(short)e, (short)chance, (int)amount, (int)cap, 0};
    touchBlessPool(p);
}

static void removeblessLine(const char *args, int mod, int level) {
    BlessPool *p = blessBlockPool("removebless", mod, level);
    if (!p) return;
    const char *at = args;
    int e = readBlessEffect(&at, "removebless", mod, args);
    if (e < 0) return;
    skipSpaces(&at);
    if (!isLineEnd(at)) {
        refuseC5mLine("removebless", spellModName(mod), "bad_value", "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
        return;
    }
    int kept = 0;
    for (int i = 0; i < p->lineCount; i++)
        if (p->lines[i].effect != e) p->lines[kept++] = p->lines[i];
    if (kept == p->lineCount) {
        refuseC5mLine("removebless", spellModName(mod), "not_in_pool", "line=%d pool=%.63s effect=%s", G32(RVA_MOD_LINE), p->name, BLESS_EFFECTS[e].name);
        return;
    }
    p->lineCount = kept;
    touchBlessPool(p);
}

static void clearblesspoolLine(const char *args, int mod, int level) {
    BlessPool *p = blessBlockPool("clearblesspool", mod, level);
    if (!p) return;
    skipSpaces(&args);
    if (!isLineEnd(args)) {
        refuseC5mLine("clearblesspool", spellModName(mod), "bad_value", "line=%d text=%.60s", G32(RVA_MOD_LINE), args);
        return;
    }
    p->lineCount = 0;
    touchBlessPool(p);
}

static const char *gainblessPoolLine(const char *args, int mod) {
    static char gameLine[48];
    const char *p = args;
    char name[BLESS_POOL_NAME_SIZE];
    long long percent = -1;
    int length = readSpellQuoted(&p, name, sizeof name);
    const char *reason = length <= 0 ? "no_name" : length >= BLESS_POOL_NAME_SIZE ? "name_too_long"
                       : !readSpellNumber(&p, &percent) || (skipSpaces(&p), !isLineEnd(p)) || percent < 0 || percent > 100 ? "bad_value" : NULL;
    int record = G32(RVA_RITUAL_CURRENT);
    if (!reason && (record < 0 || record >= ritualSlotCount())) reason = "no_ritual";
    if (!reason && !ensureBlessPools()) reason = "out_of_memory";
    int pool = reason ? -1 : findBlessPool(name);
    if (!reason && pool >= 0 && pool < BLESS_GAME_POOLS) {
        snprintf(gameLine, sizeof gameLine, "%s %lld", pool == 0 ? "gainbless" : "gaindarkbless", percent);
        return gameLine;
    }
    if (!reason && pool < 0 && (pool = addBlessPool(name)) < 0) reason = "too_many_pools";
    if (!reason && !growList((void **)&blessGainLines, &blessGainLineCapacity, blessGainLineCount + 1, sizeof blessGainLines[0])) reason = "out_of_memory";
    if (!reason && blessGainLineCount >= BLESS_GAIN_LINES_MAX) reason = "too_many_lines";
    if (!reason && !addRitualWordEffect(record, RITUAL_FX_BLESS_KIND, BLESS_KIND_FIRST + (long long)pool * BLESS_KIND_STEP + percent)) reason = "too_many_effects";
    if (reason) {
        refuseC5mLine("gainbless", spellModName(mod), reason, "line=%d text=%.60s name_max=%d pools_max=%d", G32(RVA_MOD_LINE), args,
                      BLESS_POOL_NAME_SIZE - 1, BLESS_POOLS_MAX);
        return NULL;
    }
    BlessGainLine *g = &blessGainLines[blessGainLineCount++];
    g->ritual = record, g->pool = pool, g->line = G32(RVA_MOD_LINE);
    snprintf(g->mod, sizeof g->mod, "%s", spellModName(mod));
    installBlessPools();
    return NULL;
}

static int isBlessBlockWord(const char *line, size_t len) {
    return spellWordIs(line, len, "addbless") || spellWordIs(line, len, "removebless") || spellWordIs(line, len, "clearblesspool") ||
           spellWordIs(line, len, "newblesspool") || spellWordIs(line, len, "selectblesspool");
}

static int isGainblessPoolLine(const char *line, size_t len) {
    if (!spellWordIs(line, len, "gainbless")) return 0;
    const char *args = line + len;
    skipSpaces(&args);
    return *args == '"';
}

static const char *blessPoolLineHook(const char *line, size_t len, int mod, int level) {
    if (level != 2) return line;
    if (blessBlock.open && (blessBlock.mod != mod || blessBlock.fileId != modFileNow())) finishBlessBlock();
    if (blessBlock.open && !isBlessBlockWord(line, len)) {
        int end = spellWordIs(line, len, "end");
        finishBlessBlock();
        if (end) return NULL;
    }
    if (blessBlock.open && blessBlock.refused && isBlessBlockWord(line, len) && !spellWordIs(line, len, "newblesspool") &&
        !spellWordIs(line, len, "selectblesspool")) {
        char word[16];
        snprintf(word, sizeof word, "%.*s", (int)(len < sizeof word ? len : sizeof word - 1), line);
        refuseC5mLine(word, spellModName(mod), "no_bless_pool", "line=%d declaration_line=%d", G32(RVA_MOD_LINE), blessBlock.line);
        return NULL;
    }
    if (isGainblessPoolLine(line, len)) {
        const char *args = line + len;
        skipSpaces(&args);
        return gainblessPoolLine(args, mod);
    }
    return line;
}

static int declinedBlessPoolLine(const char *line, size_t len) { return isGainblessPoolLine(line, len); }

static void blessPoolsBeforePass(int level) {
    if (level != 2) return;
    finishBlessBlock();
    blessBlock.refused = 0;
    blessGainLineCount = 0;
    if (!blessPools) return;
    for (int p = BLESS_GAME_POOLS; p < blessPoolCount; p++) blessPools[p].declared = 0, blessPools[p].lineCount = 0, blessPools[p].touched = 0;
    for (int g = 0; g < BLESS_GAME_POOLS; g++) seedGameBlessPool(g);
}

static void blessPoolsAfterPass(int level) {
    if (level != 2) return;
    finishBlessBlock();
    for (int i = 0; i < blessGainLineCount; i++) {
        const BlessGainLine *g = &blessGainLines[i];
        if (blessPools[g->pool].declared) continue;
        refuseC5mLine("gainbless", g->mod, "unknown_pool", "line=%d pool=%.63s ritual=%.48s", g->line, blessPools[g->pool].name,
                      (const char *)ritualWordRecord(g->ritual));
    }
    for (int p = 0; blessPools && p < blessPoolCount; p++)
        if (blessPools[p].declared && (p >= BLESS_GAME_POOLS ? 1 : blessPools[p].touched))
            writeLog("bless_pool_read", "pool=%.63s lines=%d game_pool=%d mod=%s", blessPools[p].name, blessPools[p].lineCount, p < BLESS_GAME_POOLS,
                     p < BLESS_GAME_POOLS ? "-" : blessPools[p].mod);
}

// ---- Saves and turn files: BLSS -----------------------------------------------------------------------
static int turnFileReadPlayer(void);

static int blessEntryWritten(const BlessEntry *e) { return saveTailPlayer < 0 || e->player == saveTailPlayer; }

static void addBlessPoolsChunk(SaveList *list) {
    int turn = saveTailPlayer >= 0;
    if (turn && netRoleNow() != NET_ROLE_CLIENT) return;
    int entries = 0;
    for (int i = 0; i < blessEntryCount; i++) entries += blessEntryWritten(&blessEntries[i]);
    if (!entries) return;
    SaveBuffer chunk = {0};
    saveBufferInt(&chunk, BLESS_POOLS_VERSION);
    saveBufferInt(&chunk, blessPoolCount);
    for (int p = 0; p < blessPoolCount; p++) saveBufferString(&chunk, blessPools[p].name);
    saveBufferInt(&chunk, BLESS_EFFECT_COUNT);
    for (int e = 0; e < BLESS_EFFECT_COUNT; e++) saveBufferString(&chunk, BLESS_EFFECTS[e].name);
    saveBufferInt(&chunk, entries);
    for (int i = 0; i < blessEntryCount; i++) {
        const BlessEntry *e = &blessEntries[i];
        if (!blessEntryWritten(e)) continue;
        saveBufferInt(&chunk, e->player);
        saveBufferInt(&chunk, e->pool);
        saveBufferInt(&chunk, e->effect);
        saveBufferInt(&chunk, e->amount);
    }
    writeLog("bless_pools_written", "file=%s entries=%d bytes=%zu", turn ? "turn" : "save", entries, chunk.size);
    saveListAdd(list, SAVE_TAG_BLSS, &chunk);
}

static void useBlessPoolsChunk(const SaveChunk *chunk, SaveFile kind) {
    int turn = kind == SAVE_FILE_TURN, player = turn ? turnFileReadPlayer() : -1;
    if (turn && !chunk) return;
    if (turn && (netRoleNow() != NET_ROLE_HOST || player < 0)) {
        writeLogWarning("bless_pools_refused", "reason=not_the_host_read");
        return;
    }
    if (!chunk) {
        if (blessEntryCount) clearBlessEntries(-1);
        return;
    }
    SaveCursor c = {chunk->payload, chunk->payload + chunk->size, 0};
    int version = saveCursorInt(&c), pools = saveCursorInt(&c);
    if (c.failed || version != BLESS_POOLS_VERSION || pools < 0 || pools > BLESS_POOL_SLOTS || !ensureBlessPools()) {
        writeLogWarning("bless_pools_read", "file=%s reason=%s version=%d", SAVE_FILE_NAMES[kind],
                        !c.failed && version != BLESS_POOLS_VERSION ? "other_version" : "bad_chunk", version);
        if (!turn) clearBlessEntries(-1);
        return;
    }
    int poolOf[BLESS_POOL_SLOTS], effectOf[BLESS_EFFECT_COUNT * 4];
    char name[SAVE_STRING_MAX + 1];
    for (int p = 0; p < pools && !c.failed; p++) {
        saveCursorString(&c, name, sizeof name);
        int at = findBlessPool(name);
        poolOf[p] = at >= 0 ? at : addBlessPool(name);
    }
    int effects = saveCursorInt(&c);
    if (effects < 0 || effects > BLESS_EFFECT_COUNT * 4) c.failed = 1;
    for (int e = 0; e < effects && !c.failed; e++) {
        saveCursorString(&c, name, sizeof name);
        int quoted = strpbrk(name, " ABCDEFGHIJKLMNOPQRSTUVWXYZ") != NULL;
        effectOf[e] = blessEffectNamed(name, quoted);
    }
    int entries = saveCursorInt(&c);
    if (c.failed || entries < 0 || entries > chunk->size / 16) {
        writeLogWarning("bless_pools_read", "file=%s reason=bad_chunk version=%d", SAVE_FILE_NAMES[kind], version);
        if (!turn) clearBlessEntries(-1);
        return;
    }
    clearBlessEntries(turn ? player : -1);
    int read = 0, skipped = 0;
    for (int i = 0; i < entries; i++) {
        int who = saveCursorInt(&c), pool = saveCursorInt(&c), effect = saveCursorInt(&c), amount = saveCursorInt(&c);
        if (c.failed) break;
        if (who < 0 || who >= BLESS_PLAYERS || pool < 0 || pool >= pools || poolOf[pool] < 0 || effect < 0 || effect >= effects ||
            effectOf[effect] < 0 || amount < 1 || (turn && who != player)) {
            skipped++;
            continue;
        }
        if (!addBlessEntry(who, poolOf[pool], effectOf[effect], amount)) break;
        read++;
    }
    if (read) installBlessPools();
    if (c.failed) writeLogWarning("bless_pools_read", "file=%s reason=bad_chunk read=%d", SAVE_FILE_NAMES[kind], read);
    else if (skipped) writeLogWarning("bless_pools_read", "file=%s reason=bad_entries read=%d skipped=%d player=%d", SAVE_FILE_NAMES[kind], read, skipped, player);
    else writeLog("bless_pools_read", "file=%s read=%d player=%d", SAVE_FILE_NAMES[kind], read, player);
}
