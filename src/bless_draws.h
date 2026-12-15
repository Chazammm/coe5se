#pragma once

static int gameBlessRandom(int n) { return GAME_FN(int (*)(int), RVA_RANDOM)(n); }
static void gameBlessProgressText(const char *format, const char *word) {
    GAME_FN(unsigned long long (*)(int, const char *, ...), RVA_PROGRESS_TEXT)(2000, format, word);
}
static int gameBlessTableAdd(int player, int id, int add, int cap) {
    typedef unsigned long long (*AddFn)(unsigned long long, unsigned long long, unsigned long long, unsigned long long);
    return (int)((AddFn)siteEntry(SITE_ADD_PLAYER_BLESSING, gameBase + RVA_ADD_PLAYER_BLESSING))((unsigned)player, (unsigned)id, (unsigned)add, (unsigned)cap);
}
static int gameBlessGate(int unit);
static unsigned long long gameBlessBenefits(int unit) { return GAME_FN(unsigned long long (*)(int), RVA_UNIT_BENEFITS)(unit); }
static unsigned long long gameBlessResistances(int unit) { return GAME_FN(unsigned long long (*)(int), RVA_UNIT_RESISTANCES)(unit); }
static unsigned long long (*blessBenefitsOf)(int unit) = gameBlessBenefits;
static unsigned long long (*blessResistancesOf)(int unit) = gameBlessResistances;
static int (*blessRandom)(int n) = gameBlessRandom;
static void (*blessProgressText)(const char *format, const char *word) = gameBlessProgressText;
static int (*blessTableAdd)(int player, int id, int add, int cap) = gameBlessTableAdd;
static int (*blessGate)(int unit) = gameBlessGate;

static int blessDepth;

static int blessTableValue(int player, int id) {
    if (player < 0 || player >= playerSlotCount() || id <= 0) return 0;
    for (int i = 0; i < PLAYER_BLESSINGS_MAX; i++) {
        int at = PSLOT32(RVA_PLAYER_BLESSINGS + (size_t)i * 8, player, PLAYER_BLOCK_SIZE);
        if (!at) return 0;
        if (at == id) return PSLOT32(RVA_PLAYER_BLESSINGS + (size_t)i * 8 + 4, player, PLAYER_BLOCK_SIZE);
    }
    return 0;
}

static int blessEffectOfGameId(int id) {
    for (int e = 0; id > 0 && e < BLESS_EFFECT_COUNT; e++)
        if (BLESS_EFFECTS[e].gameId == id) return e;
    return -1;
}

static long long blessJoined(int player, int e) {
    long long n = blessListAmount(player, e);
    if (BLESS_EFFECTS[e].gameId) n += blessTableValue(player, BLESS_EFFECTS[e].gameId);
    return n;
}

static int giveBlessLine(int player, int pool, const BlessLine *l) {
    long long n = blessJoined(player, l->effect);
    if (n >= l->cap) return 0;
    long long after = n + l->amount < l->cap ? n + l->amount : l->cap;
    return addBlessEntry(player, pool, l->effect, (int)(after - n));
}

// ---- The gain message ----------------------------------------------------------------------------
static void blessGainText(int e, char *out, size_t size) {
    static const char *const SAY[] = {"receive ", "receive a ", "receive an ", "be ", "cause ", "cause a ", "deal "};
    _Static_assert(sizeof SAY / sizeof SAY[0] == BLESS_SAY_DEAL + 1, "one word per BlessSay");
    const BlessEffect *x = &BLESS_EFFECTS[e];
    char label[64];
    snprintf(label, sizeof label, "%s", x->label);
    for (char *c = label; x->say == BLESS_SAY_BE && *c; c++) *c = (char)tolower((unsigned char)*c);
    snprintf(out, size, "%%s units will now %s%s", SAY[x->say], label);
}

static void showBlessGain(int e) {
    const char *word = (const char *)GAME_PTR(RVA_STR_BLESSED);
    if (BLESS_EFFECTS[e].gameMessage) {
        blessProgressText((const char *)GAME_PTR(BLESS_GAME_MESSAGES[BLESS_EFFECTS[e].gameMessage - 1]), word);
        return;
    }
    char text[160];
    blessGainText(e, text, sizeof text);
    blessProgressText(text, word);
}

// ---- The draw -------------------------------------------------------------------------------------
static int drawBlessPool(int player, int pool, int show) {
    const BlessPool *p = pool >= 0 && pool < blessPoolCount ? &blessPools[pool] : NULL;
    int total = 0;
    for (int i = 0; p && p->declared && i < p->lineCount; i++) total += p->lines[i].chance;
    if (!total) {
        writeLog("bless_drawn", "player=%d pool=%.63s result=empty", player, p ? p->name : "?");
        return 0;
    }
    for (int tries = 1; tries <= BLESS_DRAW_TRIES; tries++) {
        int r = blessRandom(total), i = 0;
        while (i < p->lineCount - 1 && r >= p->lines[i].chance) r -= p->lines[i++].chance;
        const BlessLine *l = &p->lines[i];
        const BlessEffect *x = &BLESS_EFFECTS[l->effect];
        if (!(l->game ? blessTableAdd(player, x->gameId, l->amount, l->cap) : giveBlessLine(player, pool, l))) continue;
        PSLOT32(RVA_PLAYER_BOLSTERS, player, PLAYER_BLOCK_SIZE) += 1;
        if (show) showBlessGain(l->effect);
        writeLog("bless_drawn", "player=%d pool=%.63s effect=%s amount=%d cap=%d to=%s number=%lld tries=%d", player, p->name, x->name, l->amount,
                 l->cap, l->game ? "game_table" : "list", blessJoined(player, l->effect), tries);
        return 1;
    }
    writeLog("bless_drawn", "player=%d pool=%.63s result=all_capped tries=%d", player, p->name, BLESS_DRAW_TRIES);
    return 0;
}

static u64 (*nextBlessDraw)(u64, u64, u64);
static u64 blessDrawHook(u64 playerArg, u64 kindArg, u64 showArg) {
    int player = (int)playerArg, kind = (int)kindArg, show = (int)showArg, pool = -1;
    if (kind >= BLESS_KIND_FIRST && blessPools) {
        int code = kind - BLESS_KIND_FIRST, percent = code % BLESS_KIND_STEP;
        pool = code / BLESS_KIND_STEP;
        if (player < 0 || player >= playerSlotCount()) return 0;
        if (percent != BLESS_KIND_NO_ROLL && blessRandom(100) >= percent) return 0;
    } else if ((kind == BLESS_KIND_EL || kind == BLESS_KIND_DARK) && blessPools && blessPools[kind].touched) {
        pool = kind;
        if (player < 0 || player >= playerSlotCount()) return 0;
    } else {
        return nextBlessDraw(playerArg, kindArg, showArg);
    }
    drawBlessPool(player, pool, show);
    return 0;
}

static u64 (*nextBlessAdd)(u64, u64, u64, u64);
static u64 blessAddHook(u64 playerArg, u64 idArg, u64 addArg, u64 capArg) {
    int player = (int)playerArg, id = (int)idArg, add = (int)addArg, cap = (int)capArg, e = blessEffectOfGameId(id);
    int list = e >= 0 ? blessListAmount(player, e) : 0;
    if (!list || add <= 0 || cap <= 0) return nextBlessAdd(playerArg, idArg, addArg, capArg);
    long long table = blessTableValue(player, id);
    if (table + list >= cap) return 0;
    long long room = cap - list - table;
    return nextBlessAdd(playerArg, idArg, (unsigned)(add < room ? add : room), (unsigned)(cap - list));
}

static void runGameBlessDraw(int player, int kind, int show) {
    void (*fn)(int, int, int) = GAME_FN(void (*)(int, int, int), RVA_BOLSTER_BLESSING);
#ifdef __APPLE__
    if (macRedirectedHook(RVA_BOLSTER_BLESSING)) fn = (void (*)(int, int, int))macRedirectedHook(RVA_BOLSTER_BLESSING);
#endif
    fn(player, kind, show);
}

static void runBlessDraw(int player, int kind, int show) {
    if (blessPoolsState > 0) blessDrawHook((unsigned)player, (unsigned)kind, (unsigned)show);
    else runGameBlessDraw(player, kind, show);
}

// ---- To each sacred unit ----------------------------------------------------------------------------
static int blessUnitOwner(int unit) {
    return unit >= 0 && unit < UNIT_TABLE_MAX ? (short)G16(RVA_UNIT_PLAYER + (size_t)unit * UNIT_SIZE) : -1;
}
static int blessOwnerHolds(int owner, BlessRoute route) {
    return owner >= 0 && owner < BLESS_PLAYERS && (blessPlayerRoutes[owner] >> route & 1);
}

static int gameBlessGate(int unit) {
    int monster = (short)G16(RVA_UNIT_MONSTER + (size_t)unit * UNIT_SIZE);
    if (monster < 0) return 0;
    return (blessResistancesOf(unit) >> 14 & 1) || (blessBenefitsOf(unit) >> 16 & 1) || itemStatMonsterPair(monster, ITEM_STAT_BLESS_A) > 0 ||
           itemStatMonsterPair(monster, ITEM_STAT_BLESS_B) > 0;
}

static int blessUnitTakes(int unit) {
    blessDepth++;
    int takes = blessGate(unit);
    blessDepth--;
    return takes;
}

#define BLESS_ABILITY_IDS 0x600
static short blessAbilityEffect[BLESS_ABILITY_IDS], blessAbilityBeside[BLESS_ABILITY_IDS];
static void mapBlessAbilities(void) {
    for (int e = 0; e < BLESS_EFFECT_COUNT; e++) {
        const BlessEffect *x = &BLESS_EFFECTS[e];
        if (x->route != BLESS_ROUTE_ABILITY) continue;
        if (x->gameId > 0 && x->gameId < BLESS_ABILITY_IDS) blessAbilityEffect[x->gameId] = (short)(e + 1);
        if (x->ability2 > 0 && x->ability2 < BLESS_ABILITY_IDS) blessAbilityBeside[x->ability2] = (short)(e + 1);
    }
}

static int blessAbilityHolder(int unit) { return blessOwnerHolds(blessUnitOwner(unit), BLESS_ROUTE_ABILITY); }

static int blessAbilityAmount(int unit, int ability) {
    if (blessDepth || ability <= 0 || ability >= BLESS_ABILITY_IDS) return 0;
    int owner = blessUnitOwner(unit), e = blessAbilityEffect[ability] - 1, beside = blessAbilityBeside[ability] - 1;
    if (!blessOwnerHolds(owner, BLESS_ROUTE_ABILITY)) return 0;
    int amount = (e >= 0 ? blessSums[owner][e] : 0) + (beside >= 0 && blessSums[owner][beside] > 0);
    return amount && blessUnitTakes(unit) ? amount : 0;
}

static u64 (*nextBlessResistances)(u64);
static u64 blessResistancesHook(u64 unitArg) {
    u64 word = nextBlessResistances(unitArg);
    int unit = (int)unitArg, owner = blessUnitOwner(unit);
    if (blessDepth || owner < 0 || owner >= BLESS_PLAYERS || !blessPlayerFlags[owner]) return word;
    int monster = (short)G16(RVA_UNIT_MONSTER + (size_t)unit * UNIT_SIZE);
    if (monster < 0) return word;
    blessDepth++;
    int takes = (word >> 14 & 1) || (blessBenefitsOf(unit) >> 16 & 1) || itemStatMonsterPair(monster, ITEM_STAT_BLESS_A) > 0 ||
                itemStatMonsterPair(monster, ITEM_STAT_BLESS_B) > 0;
    blessDepth--;
    return takes ? word | blessPlayerFlags[owner] : word;
}

static u64 (*nextBlessMoves)(u64);
static u64 blessMovesHook(u64 unitArg) {
    u64 word = nextBlessMoves(unitArg);
    int unit = (int)unitArg, owner = blessUnitOwner(unit);
    if (blessDepth || owner < 0 || owner >= BLESS_PLAYERS || !blessPlayerMoves[owner]) return word;
    int monster = (short)G16(RVA_UNIT_MONSTER + (size_t)unit * UNIT_SIZE);
    const unsigned char *r = monsterRecord(monster);
    if (!r) return word;
    unsigned long long flags;
    memcpy(&flags, r + (RVA_MONSTER_FLAGS - RVA_MONSTER_TABLE), sizeof flags);
    int takes = (flags >> 14 & 1) || (*(const unsigned long long *)(gameBase + RVA_UNIT_BENEFIT_BITS + (size_t)unit * UNIT_SIZE) >> 16 & 1) ||
                itemStatMonsterPair(monster, ITEM_STAT_BLESS_A) > 0 || itemStatMonsterPair(monster, ITEM_STAT_BLESS_B) > 0;
    return takes ? word | blessPlayerMoves[owner] : word;
}

static int blessWeaponOfUnit(int unit, int weapon) {
    const unsigned char *r = monsterRecord((short)G16(RVA_UNIT_MONSTER + (size_t)unit * UNIT_SIZE));
    for (int row = 0; r && row < MONSTER_ATTACK_MAX; row++) {
        const unsigned char *a = r + MONSTER_ATTACKS + (size_t)row * MONSTER_ATTACK_SIZE;
        long long type = *(const long long *)a;
        int w = (int)*(const long long *)(a + MONSTER_ATTACK_WEAPON);
        if (type < 1 || w < 0) break;
        if (type == 3 || type == 6 || type == 14 || type == 15 || type == 19) continue;
        if (w == weapon) return 1;
    }
    for (int place = 0; place < ITEM_POSITION_MAX; place++) {
        const unsigned char *item = itemStatRecord(unitItemAt(unit, place));
        if (item && *(const int *)(item + ITEM_WEAPON) == weapon) return 1;
    }
    return 0;
}

static u64 (*nextBlessHit)(u64, u64, u64, u64, u64, u64);
static u64 blessHitHook(u64 attackerArg, u64 targetArg, u64 weaponArg, u64 damageArg, u64 valueArg, u64 typeArg) {
    int dealt = (int)nextBlessHit(attackerArg, targetArg, weaponArg, damageArg, valueArg, typeArg);
    int attacker = (int)attackerArg, target = (int)targetArg, type = (int)typeArg, owner = blessUnitOwner(attacker);
    if (dealt <= 0 || blessDepth || !blessOwnerHolds(owner, BLESS_ROUTE_HIT) || target < 0 || target >= UNIT_TABLE_MAX) return (unsigned)dealt;
    if (type == 13 || type == 18 || type == 21 || type == 25 || type == 26) return (unsigned)dealt;
    int doubles = 0;
    unsigned long long targetFlags = 0;
    int flagsRead = 0;
    blessDepth++;
    for (int e = 0; e < BLESS_EFFECT_COUNT && !doubles; e++) {
        const BlessEffect *x = &BLESS_EFFECTS[e];
        if (x->route != BLESS_ROUTE_HIT || blessSums[owner][e] <= 0) continue;
        if (x->bit < 0) doubles = 1;
        else {
            if (!flagsRead) targetFlags = blessResistancesOf(target), flagsRead = 1;
            doubles = (int)(targetFlags >> x->bit & 1);
        }
    }
    doubles = doubles && blessGate(attacker) && blessWeaponOfUnit(attacker, (int)weaponArg);
    blessDepth--;
    return (unsigned)(doubles ? dealt * 2 : dealt);
}

// ---- The Bless Effects window -----------------------------------------------------------------------------
#define BLESS_WINDOW_UNITS 8
static int blessWindowUnits[BLESS_WINDOW_UNITS], blessWindowUnitCount;
typedef struct { int at, id, value; } BlessWindowPair;
static struct {
    int player, count;
    BlessWindowPair saved[PLAYER_BLESSINGS_MAX];
    unsigned char drawn[BLESS_EFFECT_COUNT];
} blessWindow = {-1, 0, {{0}}, {0}};

static int *blessPairAt(int player, int i, int field) {
    return (int *)playerSlotAddress(RVA_PLAYER_BLESSINGS + (size_t)i * 8 + (size_t)field * 4, player, PLAYER_BLOCK_SIZE);
}

static void restoreBlessWindowPairs(void) {
    for (int i = blessWindow.count - 1; i >= 0; i--) {
        const BlessWindowPair *s = &blessWindow.saved[i];
        *blessPairAt(blessWindow.player, s->at, 0) = s->id, *blessPairAt(blessWindow.player, s->at, 1) = s->value;
    }
    blessWindow.count = 0;
}

static int keepBlessWindowPair(int player, int at) {
    if (blessWindow.count >= PLAYER_BLESSINGS_MAX) return 0;
    blessWindow.saved[blessWindow.count++] = (BlessWindowPair){at, *blessPairAt(player, at, 0), *blessPairAt(player, at, 1)};
    return 1;
}

static void patchBlessWindowPairs(int player) {
    restoreBlessWindowPairs();
    memset(blessWindow.drawn, 0, sizeof blessWindow.drawn);
    blessWindow.player = player;
    if (player < 0 || player >= BLESS_PLAYERS || !blessPlayerRoutes[player]) return;
    for (int e = 0; e < BLESS_EFFECT_COUNT; e++) {
        int amount = blessSums[player][e], id = BLESS_EFFECTS[e].gameId;
        if (amount <= 0 || !blessWindowKnows(id)) continue;
        int at = 0;
        while (at < PLAYER_BLESSINGS_MAX && *blessPairAt(player, at, 0) && *blessPairAt(player, at, 0) != id) at++;
        if (at >= PLAYER_BLESSINGS_MAX) continue;
        if (*blessPairAt(player, at, 0) == id) {
            if (!keepBlessWindowPair(player, at)) continue;
            *blessPairAt(player, at, 1) += amount;
        } else {
            if (!keepBlessWindowPair(player, at) || (at + 1 < PLAYER_BLESSINGS_MAX && !keepBlessWindowPair(player, at + 1))) continue;
            *blessPairAt(player, at, 0) = id, *blessPairAt(player, at, 1) = amount;
            if (at + 1 < PLAYER_BLESSINGS_MAX) *blessPairAt(player, at + 1, 0) = 0;
        }
        blessWindow.drawn[e] = 1;
    }
}

static void blessWindowLine(int e, long long number, char *out, size_t size) {
    const BlessEffect *x = &BLESS_EFFECTS[e];
    if (x->line) snprintf(out, size, x->line, (int)number);
    else snprintf(out, size, "%s", x->label);
}

static int blessWindowStartHook(void) {
    patchBlessWindowPairs(blessWindowUnitCount ? blessUnitOwner(blessWindowUnits[blessWindowUnitCount - 1]) : -1);
    return GAME_FN(int (*)(void), RVA_LAYOUT_NEW)();
}

static int blessWindowEndHook(void) {
    int player = blessWindow.player;
    restoreBlessWindowPairs();
    for (int e = 0; player >= 0 && player < BLESS_PLAYERS && blessPlayerRoutes[player] && e < BLESS_EFFECT_COUNT; e++) {
        if (blessSums[player][e] <= 0 || blessWindow.drawn[e]) continue;
        char line[96];
        blessWindowLine(e, blessJoined(player, e), line, sizeof line);
        textButtonAsIs(0, line);
    }
    blessWindow.player = -1;
    return GAME_FN(int (*)(void), RVA_LAYOUT_NEW)();
}

static u64 (*nextBlessStatsScreen)(u64, u64, u64, u64, u64, u64, u64, u64);
static u64 blessStatsScreenHook(u64 a1, u64 a2, u64 a3, u64 a4, u64 a5, u64 a6, u64 a7, u64 a8) {
    if (blessWindowUnitCount < BLESS_WINDOW_UNITS) blessWindowUnits[blessWindowUnitCount] = (int)a1;
    blessWindowUnitCount++;
    u64 r = nextBlessStatsScreen(a1, a2, a3, a4, a5, a6, a7, a8);
    blessWindowUnitCount--;
    return r;
}

// ---- A new world and the game's reset ---------------------------------------------------------------
static u64 (*nextBlessNewWorld)(u64);
static u64 blessNewWorldHook(u64 mode) {
    if (blessEntryCount) clearBlessEntries(-1);
    return nextBlessNewWorld(mode);
}

static int installGameResetHook(void);
static int blessResetHookState;
static void clearBlessListAtReset(void) {
    if (!blessEntryCount) return;
    writeLog("bless_list_cleared", "at=reset entries=%d", blessEntryCount);
    clearBlessEntries(-1);
}

// ---- Installing ----------------------------------------------------------------------------------------
static int installBlessPools(void) {
    if (blessPoolsState) return blessPoolsState > 0;
    blessPoolsState = -1;
    if (!ensureBlessPools()) return 0;
    mapBlessAbilities();
    int sites = wrapInnermost(SITE_PLAYER_RANDOM_BLESSING, (void *)blessDrawHook, (void **)&nextBlessDraw) +
                wrapInnermost(SITE_ADD_PLAYER_BLESSING, (void *)blessAddHook, (void **)&nextBlessAdd) +
                wrapInnermost(SITE_PLAY_GAME_NEW_WORLD, (void *)blessNewWorldHook, (void **)&nextBlessNewWorld) +
                wrapInnermost(SITE_UNIT_STATS_SCREEN, (void *)blessStatsScreenHook, (void **)&nextBlessStatsScreen);
    int window = redirectBattleCall(RVA_BLESS_WINDOW_PAIRS_START_CALL, RVA_LAYOUT_NEW, (void *)blessWindowStartHook, "bless_window_start") +
                 redirectBattleCall(RVA_BLESS_WINDOW_PAIRS_END_CALL, RVA_LAYOUT_NEW, (void *)blessWindowEndHook, "bless_window_end");
    int reset = installGameResetHook();
    blessResetHookState = reset ? 1 : -1;
    blessPoolsState = sites == 4 && window == 2 ? 1 : -1;
    writeInstallLogFields("bless_pools_installed", sites + window + reset, 7, "sites=%d window=%d reset=%d", sites, window, reset);
    return blessPoolsState > 0;
}

static int blessRouteState[4];
static void installBlessRoutes(unsigned routes) {
    static const char *const NAMES[] = {"ability", "flag", "move", "hit"};
    for (int r = 0; r < 4; r++) {
        if (!(routes >> r & 1) || blessRouteState[r]) continue;
        int ok = 0;
        if (r == BLESS_ROUTE_ABILITY) {
            blessFoldHolder = blessAbilityHolder, blessFoldAmount = blessAbilityAmount;
            ok = featureOn(FEATURE_ITEM_SLOT_STATS) && installItemSlotStats();
            if (ok) openItemStatSitesToScripts();
        } else if (r == BLESS_ROUTE_FLAG) ok = wrapInnermost(SITE_UNIT_TRAIT_FLAGS, (void *)blessResistancesHook, (void **)&nextBlessResistances);
        else if (r == BLESS_ROUTE_MOVE) ok = wrapInnermost(SITE_UNIT_MOVE_FLAGS, (void *)blessMovesHook, (void **)&nextBlessMoves);
        else ok = wrapInnermost(SITE_WEAPON_HIT, (void *)blessHitHook, (void **)&nextBlessHit);
        blessRouteState[r] = ok ? 1 : -1;
        writeInstallLogFields("bless_route_installed", ok, 1, "route=%s", NAMES[r]);
    }
}

static void blessPoolsInit(void) {
    int words = apiAddModCommand("newblesspool", newblesspoolLine) + apiAddModCommand("selectblesspool", selectblesspoolLine) +
                apiAddModCommand("addbless", addblessLine) + apiAddModCommand("removebless", removeblessLine) +
                apiAddModCommand("clearblesspool", clearblesspoolLine);
    writeResultLog(words == 5, "bless_pools_ready", "words=%d of 5", words);
}

// ---- Lua: coe5.giveRandomBlessing --------------------------------------------------------------------------
static int lBolsterBlessing(lua_State *L) {
    lua_Integer player = luaL_checkinteger(L, 1), show = luaL_checkinteger(L, 3);
    const char *reason = gameCallArgProblem('p', player);
    int kind = -1;
    if (lua_type(L, 2) == LUA_TSTRING) {
        const char *name = lua_tostring(L, 2);
        int pool = reason ? -1 : findBlessPool(name);
        if (!reason && (pool < 0 || !blessPools[pool].declared)) reason = "unknown_pool";
        if (!reason) kind = pool < BLESS_GAME_POOLS ? pool : BLESS_KIND_FIRST + pool * BLESS_KIND_STEP + BLESS_KIND_NO_ROLL;
    } else {
        lua_Integer k = luaL_checkinteger(L, 2);
        if (!reason && (k < BLESS_KIND_EL || k > BLESS_KIND_TATTOO_LAST)) reason = "bad_kind";
        kind = (int)k;
    }
    if (!reason && G32(RVA_ACTIVE_PLAYER) < 0) reason = "no_game";
    if (reason) {
        refuseLuaCall(runningLuaMod(), "coe5.giveRandomBlessing", reason, "player=%lld", (long long)player);
        return lua_pushnil(L), 1;
    }
    if (kind <= BLESS_KIND_DARK || kind >= BLESS_KIND_FIRST) runBlessDraw((int)player, kind, (int)show);
    else runGameBlessDraw((int)player, kind, (int)show);
    lua_pushboolean(L, 1);
    return 1;
}
