#pragma once

// ---- AI routes: coe5.route --------------------------------------------------------------------
static const CallSite AI_MOVE_SITES[] = {SITE_AI_RALLY, SITE_AI_FRIENDLY_MOVE, SITE_AI_CONQUER, SITE_AI_EXPLORE, SITE_AI_FAR_EXPLORE,
                                         SITE_AI_MOVE_BATTLE_STRENGTH};
static int aiMoveSiteRunning(void) {
    for (size_t i = 0; i < sizeof AI_MOVE_SITES / sizeof AI_MOVE_SITES[0]; i++)
        if (luaSiteDepth[AI_MOVE_SITES[i]]) return 1;
    return 0;
}

#define ROUTE_CALL_STEPS 10000
static const char *routeRefusal(int inAiSite, lua_Integer commander, lua_Integer x, lua_Integer y, lua_Integer comstr, int mapDepth,
                                int mapH) {
    if (!inAiSite) return "outside_ai_site";
    if (commander < 0 || commander >= COMMANDER_TABLE_MAX) return "bad_commander";
    if (x < 0 || y < 0 || x >= mapDepth || y >= mapH || x >= MAP_COLUMNS_MAX || y >= MAP_COLUMN_SQUARES) return "off_map";
    if (comstr < -1 || comstr > ROUTE_COMSTR_MAX) return "out_of_range";
    return NULL;
}

static int lRoute(lua_State *L) {
    coe5seChargeLuaSteps(L, ROUTE_CALL_STEPS);
    lua_Integer commander = luaL_checkinteger(L, 1), x = luaL_checkinteger(L, 2), y = luaL_checkinteger(L, 3);
    int ownStrength = lua_isnoneornil(L, 4);
    lua_Integer comstr = ownStrength ? 0 : luaL_checkinteger(L, 4);
    const char *reason = routeRefusal(aiMoveSiteRunning(), commander, x, y, comstr, G32(RVA_MAP_DEPTH), G32(RVA_MAP_H));
    if (portalHandlerRunning) reason = "inside_portal_handler";
    if (reason) {
        LuaScript *s = luaScriptOf(L);
        refuseLuaCall(s ? s->mod : "?", "coe5.route", reason, "commander=%lld x=%lld y=%lld comstr=%lld", (long long)commander,
                      (long long)x, (long long)y, (long long)comstr);
        lua_pushnil(L);
        return 1;
    }
    int unit = G32(RVA_COMMANDERS + (size_t)commander * COMMANDER_SIZE);
    int fromX = -1, fromY = -1;
    if (unit >= 0 && unit < UNIT_TABLE_MAX && G16(RVA_UNIT_HP + (size_t)unit * UNIT_SIZE) > 0)
        fromX = G32(RVA_UNIT_X + (size_t)unit * UNIT_SIZE), fromY = G32(RVA_UNIT_X + (size_t)unit * UNIT_SIZE + 4);
    if (fromX < 0 || fromY < 0) {
        lua_pushnil(L);
        return 1;
    }
    if (ownStrength) comstr = commanderStrength((int)commander);
    int randomIndex = G32(RVA_RANDOM_INDEX), randomShift = G32(RVA_RANDOM_SHIFT), randomXor = G32(RVA_RANDOM_XOR);
    int stepX = 0, stepY = 0;
#ifdef __APPLE__
    int length = GAME_FN(int (*)(int, int, int, int, int, int, int *, int *), RVA_WAYTOGO2)((int)commander, fromX, fromY, (int)x, (int)y,
                                                                                         (int)comstr, &stepX, &stepY);
#else
    int length = GAME_FN(int (*)(int, int, int, int, int, int, int, int *, int *), RVA_WAYTOGO2)(
        (int)commander, fromX, fromY, (int)x, (int)y, (int)comstr, 0, &stepX, &stepY);
#endif
    G32(RVA_RANDOM_INDEX) = randomIndex, G32(RVA_RANDOM_SHIFT) = randomShift, G32(RVA_RANDOM_XOR) = randomXor;
    if (length < 0) lua_pushnil(L);
    else lua_pushinteger(L, length);
    return 1;
}

// ---- AI ritual plans: coe5.scrapRitualPlan --------------------------------------------------------
static int aiSiteRunning(void) {
    return aiMoveSiteRunning() || luaSiteDepth[SITE_AI_RITUAL_CANDIDATE] || luaSiteDepth[SITE_AI_GATHER_TROOPS] ||
           luaSiteDepth[SITE_AI_PICK_UP_LONER] || luaSiteDepth[SITE_AI_SPLIT_ARMY] || luaObserving[SITE_AI_TURN] != NULL;
}

static const char *ritualPlanScrapRefusal(int inAiSite, lua_Integer commander, int owner, int controller, int plan) {
    if (!inAiSite) return "outside_ai_site";
    if (commander < 0 || commander >= COMMANDER_TABLE_MAX) return "bad_commander";
    if (owner < 0) return "no_unit";
    if (controller != CONTROLLER_AI) return "not_ai";
    if (plan < 0) return "not_ritual";
    return NULL;
}

enum { AI_ACTION_BUY, AI_ACTION_PLAN, AI_ACTION_SCRAP };
static void noteAiAction(int player, const char *mod, int call, int a, int b, int c, int d, int e, int f);
static int lScrapRitualPlan(lua_State *L) {
    lua_Integer commander = luaL_checkinteger(L, 1);
    int owner = -1, controller = CONTROLLER_REMOVED, plan = 0;
    if (commander >= 0 && commander < COMMANDER_TABLE_MAX) {
        int unit = G32(RVA_COMMANDERS + (size_t)commander * COMMANDER_SIZE);
        if (unit >= 0 && unit < UNIT_TABLE_MAX && G16(RVA_UNIT_HP + (size_t)unit * UNIT_SIZE) > 0) {
            int player = G16(RVA_UNIT_PLAYER + (size_t)unit * UNIT_SIZE);
            if (player >= 0 && player < playerSlotCount()) owner = player, controller = (*(short *)playerSlotAddress(RVA_SLOT_CONTROLLER, player, 2));
        }
        plan = G16(RVA_COMMANDER_AI_PLAN + (size_t)commander * COMMANDER_SIZE);
    }
    LuaScript *s = luaScriptOf(L);
    const char *reason = ritualPlanScrapRefusal(aiSiteRunning(), commander, owner, controller, plan);
    if (reason) {
        refuseLuaCall(s ? s->mod : "?", "coe5.scrapRitualPlan", reason, "commander=%lld player=%d controller=%d plan=%d",
                      (long long)commander, owner, controller, plan);
        lua_pushboolean(L, 0);
        return 1;
    }
    if (plan > 0) {
        G16(RVA_COMMANDER_AI_PLAN + (size_t)commander * COMMANDER_SIZE) = 0;
        noteAiAction(owner, s ? s->mod : "?", AI_ACTION_SCRAP, (int)commander, plan, 0, 0, 0, 0);
        writeLog("ai_plan_scrapped", "mod=%s commander=%lld player=%d ritual=%d", s ? s->mod : "?", (long long)commander, owner, plan);
    }
    lua_pushboolean(L, 1);
    return 1;
}

// ---- AI armies: coe5.releaseFollower -------------------------------------------------------------
static const char *followerReleaseRefusal(int inAiSite, int network, lua_Integer unit, int owner, int controller, int activePlayer) {
    if (!inAiSite) return "outside_ai_site";
    if (network) return "network_game";
    if (unit < 0 || unit >= UNIT_TABLE_MAX) return "bad_unit";
    if (owner < 0) return "no_unit";
    if (controller != CONTROLLER_AI) return "not_ai";
    if (owner != activePlayer) return "not_moving_player";
    return NULL;
}

static int lReleaseFollower(lua_State *L) {
    lua_Integer unit = luaL_checkinteger(L, 1);
    int owner = -1, controller = CONTROLLER_REMOVED, leader = -1;
    if (unit >= 0 && unit < UNIT_TABLE_MAX && G16(RVA_UNIT_HP + (size_t)unit * UNIT_SIZE) > 0) {
        int player = G16(RVA_UNIT_PLAYER + (size_t)unit * UNIT_SIZE);
        if (player >= 0 && player < playerSlotCount()) owner = player, controller = (*(short *)playerSlotAddress(RVA_SLOT_CONTROLLER, player, 2));
        leader = G32(RVA_UNITS + (size_t)unit * UNIT_SIZE + UNIT_COMMANDER);
    }
    int active = G32(RVA_ACTIVE_PLAYER);
    LuaScript *s = luaScriptOf(L);
    const char *reason = followerReleaseRefusal(aiSiteRunning(), netShutsGameCalls(), unit, owner, controller, active);
    if (reason) {
        refuseLuaCall(s ? s->mod : "?", "coe5.releaseFollower", reason, "unit=%lld player=%d controller=%d active=%d commander=%d",
                      (long long)unit, owner, controller, active, leader);
        lua_pushboolean(L, 0);
        return 1;
    }
    if (leader >= 0) {
        G32(RVA_UNITS + (size_t)unit * UNIT_SIZE + UNIT_COMMANDER) = -1;
        flushCommanderCache(leader);
        writeLog("ai_follower_released", "mod=%s unit=%lld commander=%d player=%d", s ? s->mod : "?", (long long)unit, leader, owner);
    }
    lua_pushboolean(L, 1);
    return 1;
}

// ---- AI armies: coe5.transferFollower --------------------------------------------------------------
static const char *followerTransferRefusal(int inAiSite, int network, lua_Integer unit, int owner, int controller, int activePlayer,
                                           lua_Integer commander, int commanderOwner, int commanderUnit, int leader, int sameSquare) {
    const char *reason = followerReleaseRefusal(inAiSite, network, unit, owner, controller, activePlayer);
    if (reason) return reason;
    if (commander < 0 || commander >= COMMANDER_TABLE_MAX) return "bad_commander";
    if (commanderOwner < 0) return "no_commander";
    if (commanderOwner != owner) return "other_player";
    if (commanderUnit == unit) return "same_unit";
    if (leader < 0) return "not_following";
    if (leader == commander) return "already_following";
    if (!sameSquare) return "not_same_square";
    return NULL;
}

static int unitAiSkips(int u) {
    if (u < 0 || u >= UNIT_TABLE_MAX) return 0;
    if ((short)G16(RVA_UNIT_MONSTER + (size_t)u * UNIT_SIZE) < 0) return 1;
    return (GAME_FN(unsigned long long (*)(int), RVA_UNIT_FLAGS)(u) & UNIT_FLAGS_AI_SKIP) != 0;
}
static int commanderOwnerOf(int c) {
    if (c < 0 || c > G32(RVA_LAST_COMMANDER) || c >= COMMANDER_TABLE_MAX) return -1;
    int unit = G32(RVA_COMMANDERS + (size_t)c * COMMANDER_SIZE);
    return unit < 0 || unit >= UNIT_TABLE_MAX ? -1 : (short)G16(RVA_UNIT_PLAYER + (size_t)unit * UNIT_SIZE);
}
static int unitMayJoinCommander(int c, int u) {
    if (c < 0 || u < 0 || u >= UNIT_TABLE_MAX) return -1;
    int own = c <= G32(RVA_LAST_COMMANDER) && c < COMMANDER_TABLE_MAX ? G32(RVA_COMMANDERS + (size_t)c * COMMANDER_SIZE) : -1;
    if (own == u) return -1;
    if ((GAME_FN(unsigned long long (*)(int), RVA_UNIT_FLAGS)(u) >> MONSTER_FLAG_NO_COMMANDER) & 1) return -1;
    int owner = u <= G32(RVA_UNIT_COUNT) ? (short)G16(RVA_UNIT_PLAYER + (size_t)u * UNIT_SIZE) : -1;
    if (owner != commanderOwnerOf(c)) return -1;
    return !unitAiSkips(u);
}
static int unitMayLeaveLeader(int u) {
    if (u < 0 || u >= UNIT_TABLE_MAX) return 0;
    int leader = G32(RVA_UNIT_LEADER + (size_t)u * UNIT_SIZE);
    if (leader < 0) return 1;
    if (leader >= COMMANDER_TABLE_MAX) return 0;
    int leaderUnit = G32(RVA_COMMANDERS + (size_t)leader * COMMANDER_SIZE);
    if (leaderUnit < 0 || leaderUnit >= UNIT_TABLE_MAX || (short)G16(RVA_UNIT_HP + (size_t)leaderUnit * UNIT_SIZE) <= 0) return 1;
    if (leaderUnit <= G32(RVA_UNIT_COUNT) && (short)G16(RVA_UNIT_MONSTER + (size_t)leaderUnit * UNIT_SIZE) >= 0 &&
        unitAbilityTotal(leaderUnit, ABILITY_WANDER, 1) > 0)
        return 0;
    return !unitAiSkips(leaderUnit);
}
static int transferUnitToCommander(int u, int c) {
    if (u < 0 || u >= UNIT_TABLE_MAX) return 0;
    size_t at = (size_t)u * UNIT_SIZE;
    if (c >= 0) {
        if (unitMayJoinCommander(c, u) <= 0) return 0;
        int last = G32(RVA_LAST_COMMANDER);
        for (int k = 0; k <= last && k < COMMANDER_TABLE_MAX; k++)
            if (G32(RVA_COMMANDERS + (size_t)k * COMMANDER_SIZE) == u) {
                if (G32(RVA_UNITS + at) & UNIT_INSANE) return 0;
                break;
            }
    }
    if (!unitMayLeaveLeader(u)) return 0;
    int old = G32(RVA_UNIT_LEADER + at);
    G32(RVA_UNIT_LEADER + at) = c;
    if (old >= 0) flushCommanderCache(old);
    if (c >= 0) flushCommanderCache(c);
    return 1;
}
static int (*transferUnitGame)(int unit, int commander) = transferUnitToCommander;

static int lTransferFollower(lua_State *L) {
    lua_Integer unit = luaL_checkinteger(L, 1), commander = luaL_checkinteger(L, 2);
    int owner = -1, controller = CONTROLLER_REMOVED, leader = -1, ux = -1, uy = -1;
    if (unit >= 0 && unit < UNIT_TABLE_MAX && G16(RVA_UNIT_HP + (size_t)unit * UNIT_SIZE) > 0) {
        int player = G16(RVA_UNIT_PLAYER + (size_t)unit * UNIT_SIZE);
        if (player >= 0 && player < playerSlotCount()) owner = player, controller = (*(short *)playerSlotAddress(RVA_SLOT_CONTROLLER, player, 2));
        leader = G32(RVA_UNITS + (size_t)unit * UNIT_SIZE + UNIT_COMMANDER);
        ux = G32(RVA_UNIT_X + (size_t)unit * UNIT_SIZE), uy = G32(RVA_UNIT_X + (size_t)unit * UNIT_SIZE + 4);
    }
    int commanderOwner = -1, commanderUnit = -1, cx = -2, cy = -2;
    if (commander >= 0 && commander < COMMANDER_TABLE_MAX) {
        commanderUnit = G32(RVA_COMMANDERS + (size_t)commander * COMMANDER_SIZE);
        if (commanderUnit >= 0 && commanderUnit < UNIT_TABLE_MAX && G16(RVA_UNIT_HP + (size_t)commanderUnit * UNIT_SIZE) > 0) {
            int player = G16(RVA_UNIT_PLAYER + (size_t)commanderUnit * UNIT_SIZE);
            if (player >= 0 && player < playerSlotCount()) commanderOwner = player;
            cx = G32(RVA_UNIT_X + (size_t)commanderUnit * UNIT_SIZE), cy = G32(RVA_UNIT_X + (size_t)commanderUnit * UNIT_SIZE + 4);
        }
    }
    int active = G32(RVA_ACTIVE_PLAYER);
    LuaScript *s = luaScriptOf(L);
    const char *reason = followerTransferRefusal(aiSiteRunning(), netShutsGameCalls(), unit, owner, controller, active, commander,
                                                 commanderOwner, commanderUnit, leader, ux == cx && uy == cy);
    if (!reason && !transferUnitGame((int)unit, (int)commander)) reason = "game_refused";
    if (reason) {
        refuseLuaCall(s ? s->mod : "?", "coe5.transferFollower", reason,
                      "unit=%lld commander=%lld player=%d commander_player=%d active=%d follows=%d", (long long)unit,
                      (long long)commander, owner, commanderOwner, active, leader);
        lua_pushboolean(L, 0);
        return 1;
    }
    int now = G32(RVA_UNITS + (size_t)unit * UNIT_SIZE + UNIT_COMMANDER);
    writeLog("ai_follower_transferred", "mod=%s unit=%lld from=%d to=%lld player=%d follows=%d", s ? s->mod : "?", (long long)unit, leader,
             (long long)commander, owner, now);
    lua_pushboolean(L, now == commander);
    return 1;
}

// ---- AI recruiting: coe5.shopOffers, classRecruits, recruitSquares, aiBuyOffer -------------------

typedef struct AiRecruitCalls {
    int (*offerAvailable)(int player, int offer, int x, int y);
    int (*citadelFor)(int player, int x, int y);
    int (*squareAbilityTotal)(int player, int x, int y, int ability, int sum);
    int (*countMonsterAt)(int x, int y, int monster, int player);
    int (*seaAreaSize)(int x, int y, int limit);
    int (*squareHasFort)(int x, int y);
    void (*buyTroops)(int player, int offer, int x, int y);
    int (*buyCommander)(int player, int offer, int x, int y);
    void (*makeSpawnbooster)(int commander);
} AiRecruitCalls;
static AiRecruitCalls aiRecruitCalls;

#if defined(__APPLE__) || defined(COE5SE_BUY_SELFCHECK) || defined(COE5SE_COPY_SELFCHECK)
static const char *commanderTheName(int commander) {
    if (commander < 0 || commander > G32(RVA_LAST_COMMANDER) || commander >= COMMANDER_TABLE_MAX) return "John Doe";
    int ring = G32(RVA_COMMANDER_THE_NAME_INDEX);
    ring = ring >= 9 ? 0 : ring + 1;
    G32(RVA_COMMANDER_THE_NAME_INDEX) = ring;
    const char *shown = GAME_FN(const char *(*)(int), RVA_UNIT_SHOWN_NAME)(G32(RVA_COMMANDERS + (size_t)commander * COMMANDER_SIZE));
    char *out = (char *)GAME_PTR(RVA_COMMANDER_THE_NAME_RING + (size_t)ring * 100);
    snprintf(out, 100, "%.47s the %.50s", (const char *)GAME_PTR(RVA_COMMANDER_NAMES + (size_t)commander * COMMANDER_SIZE), shown);
    return out;
}
#endif

// ---- The AI's buys, as CoE5SE's code ------------------------------------------------------------
#if defined(__APPLE__) || defined(COE5SE_BUY_SELFCHECK)
#define AI_SPAWN_ABILITY_MINO 403
#define AI_SPAWN_ABILITY_CENT 402
#define AI_SPAWN_ABILITY_SATYR 400
#define AI_SPAWNBOOSTER_TERRAIN (-65)
#define AI_PAID_COSTS 14
#define FORT_PART_CITADEL_WALLS 0x1800

static int unitAt(int unit, int x, int y) {
    return G32(RVA_UNIT_X + (size_t)unit * UNIT_SIZE) == x && G32(RVA_UNIT_X + (size_t)unit * UNIT_SIZE + 4) == y;
}
static int commanderOfUnit(int unit) {
    int last = G32(RVA_LAST_COMMANDER);
    for (int c = 0; c <= last && c < COMMANDER_TABLE_MAX; c++)
        if (G32(RVA_COMMANDERS + (size_t)c * COMMANDER_SIZE) == unit) return c;
    return -1;
}
static int buyTerrainAt(int x, int y) {
    if (x < 0 || y < 0 || x >= G32(RVA_MAP_W) || y >= G32(RVA_MAP_H) || x >= MAP_COLUMNS_MAX || y >= MAP_COLUMN_SQUARES) return -1;
    return (short)G16(RVA_SQUARES + ((size_t)x * MAP_COLUMN_SQUARES + (size_t)y) * SQUARE_SIZE);
}
static int countAiFreeBoatPlaces(int player, int x, int y) {
    int places = 0, sailors = 0, last = G32(RVA_UNIT_COUNT);
    for (int u = 0; u <= last && u < UNIT_TABLE_MAX; u++) {
        size_t rec = (size_t)u * UNIT_SIZE;
        if ((short)G16(RVA_UNIT_PLAYER + rec) != player || x < 0 || (short)G16(RVA_UNIT_HP + rec) <= 0 || !unitAt(u, x, y)) continue;
        int ship = (short)G16(RVA_UNIT_MONSTER + rec) >= 0 ? unitAbilityTotal(u, MONSTER_ABILITY_SHIP, 1) : 0;
        if (ship > 0) places += ship;
        else if (*(const unsigned long long *)GAME_PTR(RVA_UNITS + rec) & UNIT_AI_SAILOR) sailors++;
    }
    return places - sailors;
}
static int findAiBestBoosterAt(int player, int x, int y, int ability) {
    int best = 0, found = -1, last = G32(RVA_UNIT_COUNT);
    for (int u = 0; u <= last && u < UNIT_TABLE_MAX; u++) {
        size_t rec = (size_t)u * UNIT_SIZE;
        if ((short)G16(RVA_UNIT_PLAYER + rec) != player || x < 0 || (short)G16(RVA_UNIT_HP + rec) <= 0 || !unitAt(u, x, y)) continue;
        int value = ability > 0 && (short)G16(RVA_UNIT_MONSTER + rec) >= 0 ? unitAbilityTotal(u, ability, 1) : 0;
        if (value <= best) continue;
        int c = commanderOfUnit(u);
        unsigned long long flags = GAME_FN(unsigned long long (*)(int), RVA_UNIT_FLAGS)(u);
        if ((flags >> MONSTER_FLAG_NO_COMMANDER) & 1 || (c >= 0 && (short)G16(RVA_COMMANDER_AI_PLAN + (size_t)c * COMMANDER_SIZE) == -1))
            best = value, found = u;
    }
    return found;
}
static void freeAiSpawnboosters(int player, int x, int y, int ability) {
    int freed = 0, last = G32(RVA_LAST_COMMANDER);
    for (int c = 0; c <= last && c < COMMANDER_TABLE_MAX; c++) {
        int u = G32(RVA_COMMANDERS + (size_t)c * COMMANDER_SIZE);
        if (u < 0 || u >= UNIT_TABLE_MAX) continue;
        size_t rec = (size_t)u * UNIT_SIZE;
        if ((short)G16(RVA_UNIT_PLAYER + rec) != player || x < 0 || (short)G16(RVA_UNIT_HP + rec) <= 0 || !unitAt(u, x, y)) continue;
        short *plan = (short *)GAME_PTR(RVA_COMMANDER_AI_PLAN + (size_t)c * COMMANDER_SIZE);
        if (unitAbilityTotal(u, ability, 1) > 0 && *plan == -1) *plan = 0, freed++;
    }
    GAME_FN(void (*)(const char *, ...), RVA_TRACE)("ailog: removed %d old spawnboosters at %d,%d\n", freed, x, y);
}
static void payAiOffer(int player, int offer, int sign) {
    const int *costs = (const int *)playerSlotAddress(RVA_SHOP_COSTS + (size_t)offer * SHOP_COST_COUNT * 4, player, PLAYER_BLOCK_SIZE);
    for (int i = 0; i < AI_PAID_COSTS; i++) GAME_FN(void (*)(int, int, int, int, int), RVA_PAY_RESOURCE_AT)(player, i, sign * costs[i], -1, -1);
}
static void aiOfferLimiter(int player, int offer, char out[SHOP_OFFER_TEXT_SIZE + 1]) {
    memcpy(out, playerSlotAddress(RVA_SHOP_OFFER_LIMITS + (size_t)offer * SHOP_OFFER_TEXT_SIZE, player, PLAYER_BLOCK_SIZE), SHOP_OFFER_TEXT_SIZE);
    out[SHOP_OFFER_TEXT_SIZE] = 0;
}
static void upgradeAiUnit(int u, int monster, int free) {
    size_t rec = (size_t)u * UNIT_SIZE;
    int (*maxHp)(int) = GAME_FN(int (*)(int), RVA_UNIT_MAX_HP);
    int wounds = maxHp(u) - (short)G16(RVA_UNIT_HP + rec);
    G16(RVA_UNIT_MONSTER + rec) = (short)monster;
    if (free) G32(RVA_UNIT_LEADER + rec) = -1;
    int hp = maxHp(u) - wounds;
    G16(RVA_UNIT_HP + rec) = (short)(hp < 1 ? 1 : hp);
}

static void buyAiTroops(int player, int offer, int x, int y) {
    if (x < 0 || y < 0 || player < 0) return;
    int monster = PSLOT32(RVA_SHOP_OFFERS + (size_t)offer * 4, player, PLAYER_BLOCK_SIZE), count = PSLOT32(RVA_SHOP_OFFER_COUNTS + (size_t)offer * 4, player, PLAYER_BLOCK_SIZE);
    char limiter[SHOP_OFFER_TEXT_SIZE + 1];
    aiOfferLimiter(player, offer, limiter);
    int terrain = buyTerrainAt(x, y);
    if (terrain < 0) return;
    unsigned parts = squareFortParts(x, y);
    const unsigned char *t = GAME_PTR(RVA_TERRAIN_TABLE + (size_t)terrain * TERRAIN_SIZE);
    int gold = *(const short *)(t + TERRAIN_GOLD), trade = *(const short *)(t + TERRAIN_TRADE), fort = (parts & FORT_PART_FORT) != 0;
    int worth;
    if (x == (short)(*(short *)playerSlotAddress(RVA_PLAYER_HOME_X, player, 2)) && y == (short)(*(short *)playerSlotAddress(RVA_PLAYER_HOME_Y, player, 2))) worth = fort + 1;
    else if (gold >= 4 && trade >= 1 && fort) worth = 1;
    else worth = gold > 1 && fort && (parts & FORT_PART_CITADEL_WALLS);
    if (GAME_FN(int (*)(int, int, int), RVA_AI_REFORMS_HERE)(player, x, y) > 0) worth++;
    int places = countAiFreeBoatPlaces(player, x, y);
    GAME_FN(void (*)(const char *, ...), RVA_TRACE)("cbm: %d %d @ %d,%d\n", count, monster, x, y);
    int (*random)(int) = GAME_FN(int (*)(int), RVA_RANDOM);
    for (int i = 0; i < count; i++) {
        int u = limiter[0] ? GAME_FN(int (*)(int, int, int, const char *), RVA_FIND_UPGRADE_UNIT)(player, x, y, limiter) : -1;
        if (u < 0) {
            u = GAME_FN(int (*)(int, int, int, int, int), RVA_NEW_UNIT)(x, y, player, -1, monster);
        } else {
            upgradeAiUnit(u, monster, 1);
        }
        if (u < 0 || u >= UNIT_TABLE_MAX) continue;
        unsigned long long *flags = (unsigned long long *)GAME_PTR(RVA_UNITS + (size_t)u * UNIT_SIZE);
        int ship = monsterAbility(monster, MONSTER_ABILITY_SHIP);
        if (ship > 0) {
            *flags |= UNIT_AI_SAILOR;
            places += ship;
        } else if (GAME_FN(int (*)(int), RVA_UNIT_BOAT_SIZE)(u) == 1 && places > 2) {
            *flags |= UNIT_AI_SAILOR;
            places--;
        } else if (GAME_FN(int (*)(int), RVA_AI_UNIT_MAY_GUARD)(u)) {
            int guard = 0;
            if (count > 2 && i == 0 && worth > 1) guard = 1;
            else if (count > 4 && i == 1 && worth != 0) guard = random(100) < 50;
            else if (count > 4 && i == 2 && worth > 2) guard = 1;
            if (count > 9 && (i == 2 || i == 3) && worth > 1) guard = 1;
            if (count > 14 && (i == 4 || i == 5) && worth > 1) guard = 1;
            if (guard) *flags |= UNIT_AI_GUARD;
        }
    }
    payAiOffer(player, offer, -1);
    rebuildSquareArmyHook(x, y);
}

static int buyAiCommander(int player, int offer, int x, int y) {
    if (x < 0 || y < 0 || player < 0) return -1;
    int monster = PSLOT32(RVA_SHOP_OFFERS + (size_t)offer * 4, player, PLAYER_BLOCK_SIZE), commander = -1, upgraded = -1;
    char limiter[SHOP_OFFER_TEXT_SIZE + 1];
    aiOfferLimiter(player, offer, limiter);
    if (limiter[0]) {
        upgraded = GAME_FN(int (*)(int, int, int, const char *), RVA_FIND_UPGRADE_UNIT)(player, x, y, limiter);
        GAME_FN(void (*)(const char *, ...), RVA_TRACE_C)("upgrading from %s (du %d)\n", limiter, upgraded);
        if (upgraded < 0) return -1;
        commander = commanderOfUnit(upgraded);
        if (commander >= 0) upgradeAiUnit(upgraded, monster, 0);
    }
    if (commander < 0) {
        commander = GAME_FN(int (*)(int, int, int, int), RVA_NEW_COMMANDER)(x, y, player, monster);
        if (commander >= 0 && commander < COMMANDER_TABLE_MAX) {
            char *name = (char *)GAME_PTR(RVA_COMMANDER_NAMES + (size_t)commander * COMMANDER_SIZE);
            const char *offered = (const char *)playerSlotAddress(RVA_SHOP_OFFER_NAMES + (size_t)offer * SHOP_OFFER_TEXT_SIZE, player, PLAYER_BLOCK_SIZE);
            size_t n = 0;
            while (n < COMMANDER_NAME_SIZE - 1 && offered[n]) name[n] = offered[n], n++;
            name[n] = 0;
            int made = G32(RVA_COMMANDERS + (size_t)commander * COMMANDER_SIZE);
            if (upgraded >= 0 && made >= 0 && made < UNIT_TABLE_MAX) {
                G32(RVA_COMMANDERS + (size_t)commander * COMMANDER_SIZE) = upgraded;
                G16(RVA_UNIT_MONSTER + (size_t)upgraded * UNIT_SIZE) = (short)monster;
                G32(RVA_UNIT_LEADER + (size_t)upgraded * UNIT_SIZE) = -1;
                G16(RVA_UNIT_HP + (size_t)made * UNIT_SIZE) = -1;
                G32(RVA_UNIT_X + (size_t)made * UNIT_SIZE) = -1;
                G32(RVA_UNIT_X + (size_t)made * UNIT_SIZE + 4) = -1;
                G32(RVA_UNIT_LEADER + (size_t)made * UNIT_SIZE) = -1;
            }
        } else {
            commander = -1;
        }
    }
    payAiOffer(player, offer, 1);
    rebuildSquareArmyHook(x, y);
    return commander;
}

static void makeAiSpawnbooster(int commander) {
    if (commander < 0 || commander > G32(RVA_LAST_COMMANDER) || commander >= COMMANDER_TABLE_MAX) return;
    int u = G32(RVA_COMMANDERS + (size_t)commander * COMMANDER_SIZE);
    if (u < 0 || u >= UNIT_TABLE_MAX) return;
    int ability = unitAbilityTotal(u, AI_SPAWN_ABILITY_MINO, 1) > 0   ? AI_SPAWN_ABILITY_MINO
                  : unitAbilityTotal(u, AI_SPAWN_ABILITY_CENT, 1) > 0 ? AI_SPAWN_ABILITY_CENT
                  : unitAbilityTotal(u, AI_SPAWN_ABILITY_SATYR, 1) > 0 ? AI_SPAWN_ABILITY_SATYR
                                                                       : 0;
    if (!ability) return;
    int (*random)(int) = GAME_FN(int (*)(int), RVA_RANDOM), level;
    if (commanderRitpowOf(commander, &level) > 0 && random(100) < 50) return;
    if (GAME_FN(int (*)(int), RVA_UNIT_HAS_SPELL_WEAPON)(u) && random(100) < 50) return;
    size_t rec = (size_t)u * UNIT_SIZE;
    int player = u > G32(RVA_UNIT_COUNT) ? -1 : (short)G16(RVA_UNIT_PLAYER + rec);
    int x = G32(RVA_UNIT_X + rec), y = G32(RVA_UNIT_X + rec + 4);
    if (!GAME_FN(int (*)(int, int, int), RVA_TERRAIN_MATCH)(AI_SPAWNBOOSTER_TERRAIN, x, y)) return;
    int best = findAiBestBoosterAt(player, x, y, ability);
    if (best != u) {
        int theirs = best >= 0 && best <= G32(RVA_UNIT_COUNT) && (short)G16(RVA_UNIT_MONSTER + (size_t)best * UNIT_SIZE) >= 0
                         ? unitAbilityTotal(best, ability, 1)
                         : 0;
        if (unitAbilityTotal(u, ability, 1) <= theirs) return;
    }
    GAME_FN(void (*)(const char *, ...), RVA_TRACE)("ailog: turn %s into spawnbooster at %d,%d\n", commanderTheName(commander), x, y);
    freeAiSpawnboosters(player, x, y, ability);
    G16(RVA_COMMANDER_AI_PLAN + (size_t)commander * COMMANDER_SIZE) = -1;
}
#endif

static const AiRecruitCalls *aiRecruitGame(void) {
#ifdef __APPLE__
    // @platform-split ai_recruit_buys: Mac's buys are CoE5SE's copies; Windows calls the game's
    if (!aiRecruitCalls.offerAvailable) {
        aiRecruitCalls.offerAvailable = GAME_FN(int (*)(int, int, int, int), RVA_SHOP_OFFER_AVAILABLE);
        aiRecruitCalls.citadelFor = squareCitadelFor;
        aiRecruitCalls.squareAbilityTotal = GAME_FN(int (*)(int, int, int, int, int), RVA_SQUARE_ABILITY_TOTAL);
        aiRecruitCalls.countMonsterAt = GAME_FN(int (*)(int, int, int, int), RVA_COUNT_MONSTER_AT);
        aiRecruitCalls.seaAreaSize = GAME_FN(int (*)(int, int, int), RVA_SEA_AREA_SIZE);
        aiRecruitCalls.squareHasFort = squareHasFort;
        aiRecruitCalls.buyTroops = buyAiTroops;
        aiRecruitCalls.buyCommander = buyAiCommander;
        aiRecruitCalls.makeSpawnbooster = makeAiSpawnbooster;
    }
#else
    if (!aiRecruitCalls.offerAvailable) {
        aiRecruitCalls.offerAvailable = GAME_FN(int (*)(int, int, int, int), RVA_SHOP_OFFER_AVAILABLE);
        aiRecruitCalls.citadelFor = GAME_FN(int (*)(int, int, int), RVA_SQUARE_IS_CITADEL_FOR);
        aiRecruitCalls.squareAbilityTotal = GAME_FN(int (*)(int, int, int, int, int), RVA_SQUARE_ABILITY_TOTAL);
        aiRecruitCalls.countMonsterAt = GAME_FN(int (*)(int, int, int, int), RVA_COUNT_MONSTER_AT);
        aiRecruitCalls.seaAreaSize = GAME_FN(int (*)(int, int, int), RVA_SEA_AREA_SIZE);
        aiRecruitCalls.squareHasFort = GAME_FN(int (*)(int, int), RVA_SQUARE_HAS_FORT);
        aiRecruitCalls.buyTroops = GAME_FN(void (*)(int, int, int, int), RVA_AI_BUY_TROOPS);
        aiRecruitCalls.buyCommander = GAME_FN(int (*)(int, int, int, int), RVA_AI_BUY_COMMANDER);
        aiRecruitCalls.makeSpawnbooster = GAME_FN(void (*)(int), RVA_AI_MAKE_SPAWNBOOSTER);
    }
#endif
    return aiRecruitCalls.offerAvailable ? &aiRecruitCalls : NULL;
}

#define SHOP_SQUARES_MAX 100
#define SHIP_SEA_SQUARES 50

static int monsterMoves(int monster) {
    const unsigned char *record = monsterRecord(monster);
    if (!record) return 0;
    unsigned long long flags = *(const unsigned long long *)(record + (RVA_MONSTER_FLAGS - RVA_MONSTER_TABLE));
    return flags & UNIT_FLAG_FAST ? 4 : flags & UNIT_FLAG_SLOW ? 2 : 3;
}

static int monsterSpellLevel(int monster) {
    if (!monsterRecord(monster)) return 0;
    const unsigned char *rows = monsterRecord(monster) + MONSTER_ATTACKS;
    int best = 0;
    for (int i = 0; i < MONSTER_ATTACK_MAX; i++) {
        const int *row = (const int *)(rows + (size_t)i * MONSTER_ATTACK_SIZE);
        if (row[0] < 1 || row[2] < 0) break;
        if ((row[0] == 3 || row[0] == 6 || row[0] == 14 || row[0] == 15 || row[0] == 19) && row[4] > best) best = row[4];
    }
    return best;
}

static void setIntField(lua_State *L, const char *key, lua_Integer value) {
    lua_pushinteger(L, value);
    lua_setfield(L, -2, key);
}
static void setBoolField(lua_State *L, const char *key, int value) {
    lua_pushboolean(L, value);
    lua_setfield(L, -2, key);
}

static void pushRecordText(lua_State *L, const char *text, size_t size) {
    size_t len = 0;
    while (len < size && text[len]) len++;
    lua_pushlstring(L, text, len);
}

static void setOfferMonster(lua_State *L, int monster, const char *name) {
    if (monster >= 0) setIntField(L, "monster", monster);
    pushRecordText(L, name, MONSTER_NAME_SIZE);
    lua_setfield(L, -2, "name");
    setIntField(L, "moves", monster >= 0 ? monsterMoves(monster) : 0);
    setIntField(L, "spellLevel", monster >= 0 ? monsterSpellLevel(monster) : 0);
}

static void setOfferCosts(lua_State *L, const int *costs) {
    lua_createtable(L, 0, SHOP_COST_COUNT);
    for (int t = 0; t < SHOP_COST_COUNT; t++) {
        lua_pushinteger(L, costs[t]);
        lua_rawseti(L, -2, t);
    }
    lua_setfield(L, -2, "costs");
}

static int lShopOffers(lua_State *L) {
    lua_Integer player = luaCheckPlayer(L, 1);
    lua_createtable(L, 0, 0);
    if (player < 0 || player >= playerSlotCount()) {
        LuaScript *s = luaScriptOf(L);
        refuseLuaCall(s ? s->mod : "?", "coe5.shopOffers", "bad_player", "player=%lld", (long long)player);
        return 1;
    }
    int last = PSLOT32(RVA_SHOP_LAST, player, PLAYER_BLOCK_SIZE), n = 0;
    for (int i = 0; i <= last && i < SHOP_OFFERS_MAX; i++) {
        int count = PSLOT32(RVA_SHOP_OFFER_COUNTS + (size_t)i * 4, player, PLAYER_BLOCK_SIZE);
        if (count <= 0) continue;
        int monster = PSLOT32(RVA_SHOP_OFFERS + (size_t)i * 4, player, PLAYER_BLOCK_SIZE);
        int flags = PSLOT32(RVA_SHOP_OFFER_FLAGS + (size_t)i * 4, player, PLAYER_BLOCK_SIZE);
        const int *costs = (const int *)playerSlotAddress(RVA_SHOP_COSTS + (size_t)i * SHOP_COST_COUNT * 4, player, PLAYER_BLOCK_SIZE);
        const char *named = (const char *)playerSlotAddress(RVA_SHOP_OFFER_NAMES + (size_t)i * SHOP_OFFER_TEXT_SIZE, player, PLAYER_BLOCK_SIZE);
        const char *limiter = (const char *)playerSlotAddress(RVA_SHOP_OFFER_LIMITS + (size_t)i * SHOP_OFFER_TEXT_SIZE, player, PLAYER_BLOCK_SIZE);
        if (!monsterRecord(monster)) continue;
        lua_createtable(L, 0, 16);
        setIntField(L, "offer", i);
        setOfferMonster(L, monster, (const char *)monsterRecord(monster));
        setIntField(L, "count", count);
        setBoolField(L, "commander", named[0] != 0);
        setOfferCosts(L, costs);
        setIntField(L, "gold", costs[0]);
        setIntField(L, "iron", costs[1]);
        setIntField(L, "flags", flags);
        setBoolField(L, "oncePerOffer", (flags & SHOP_FLAG_ONCE) != 0);
        setBoolField(L, "extra", (flags & SHOP_FLAG_EXTRA) != 0);
        setBoolField(L, "aiNever", (flags & SHOP_FLAG_AI_NEVER) != 0);
        setIntField(L, "terrain", PSLOT32(RVA_SHOP_OFFER_TERRAIN + (size_t)i * 4, player, PLAYER_BLOCK_SIZE));
        if (limiter[0]) {
            pushRecordText(L, limiter, SHOP_OFFER_TEXT_SIZE);
            lua_setfield(L, -2, "limiter");
        }
        lua_rawseti(L, -2, ++n);
    }
    return 1;
}

static int lClassRecruits(lua_State *L) {
    lua_Integer cls = luaL_checkinteger(L, 1);
    lua_createtable(L, 0, 0);
    if (cls < 0 || cls >= tableRecords(TABLE_CLASS_RECRUITS)) {
        LuaScript *s = luaScriptOf(L);
        refuseLuaCall(s ? s->mod : "?", "coe5.classRecruits", "bad_class", "class=%lld", (long long)cls);
        return 1;
    }
    const unsigned char *list = tableAddress(TABLE_CLASS_RECRUITS) + (size_t)cls * CLASS_RECRUITS_SIZE;
    for (int i = 0; i < CLASS_RECRUITS_MAX; i++) {
        const unsigned char *rec = list + (size_t)i * CLASS_RECRUIT_SIZE;
        if (!rec[RECRUIT_MONSTER_NAME]) break;
        char name[MONSTER_NAME_SIZE];
        memcpy(name, rec + RECRUIT_MONSTER_NAME, MONSTER_NAME_SIZE - 1);
        name[MONSTER_NAME_SIZE - 1] = 0;
        int count = *(const int *)(rec + RECRUIT_COUNT);
        int costs[SHOP_COST_COUNT] = {0};
        costs[0] = *(const int *)(rec + RECRUIT_GOLD);
        costs[1] = *(const int *)(rec + RECRUIT_IRON);
        const short *extra = (const short *)(rec + RECRUIT_EXTRA_COSTS);
        for (int k = 0; k < 2 && extra[2 * k] >= 0; k++)
            if (extra[2 * k] < SHOP_COST_COUNT) costs[extra[2 * k]] = extra[2 * k + 1];
        lua_createtable(L, 0, 14);
        setOfferMonster(L, monsterByName(name), name);
        setIntField(L, "chance", *(const int *)(rec + RECRUIT_CHANCE));
        setIntField(L, "count", count);
        setBoolField(L, "commander", count == -1);
        setOfferCosts(L, costs);
        setIntField(L, "gold", costs[0]);
        setIntField(L, "goldDie", *(const int *)(rec + RECRUIT_GOLD_DIE));
        setIntField(L, "iron", costs[1]);
        setIntField(L, "flags", *(const int *)(rec + RECRUIT_FLAGS));
        setIntField(L, "terrain", *(const int *)(rec + RECRUIT_TERRAIN));
        lua_createtable(L, 0, 0);
        for (int k = 0, n = 0; k < RECRUIT_LIMITERS_MAX; k++) {
            const char *line = (const char *)(rec + RECRUIT_LIMITERS + (size_t)k * MONSTER_NAME_SIZE);
            if (!line[0]) break;
            pushRecordText(L, line, MONSTER_NAME_SIZE);
            lua_rawseti(L, -2, ++n);
        }
        lua_setfield(L, -2, "limiters");
        lua_rawseti(L, -2, i + 1);
    }
    return 1;
}

static int recruitSquaresOf(const AiRecruitCalls *g, int player, int *xs, int *ys) {
    int depth = G32(RVA_MAP_DEPTH), height = G32(RVA_MAP_H), n = 0;
    for (int y = 0; y < height && y < MAP_COLUMN_SQUARES; y++)
        for (int x = 0; x < depth && x < MAP_COLUMNS_MAX && n < SHOP_SQUARES_MAX; x++) {
            size_t rec = ((size_t)x * MAP_COLUMN_SQUARES + (size_t)y) * SQUARE_SIZE;
            if ((signed char)G8(RVA_SQUARE_RECORDS + rec + SQUARE_OWNER) != player) continue;
            if (G16(RVA_SQUARE_RECORDS + rec + SQUARE_TERRAIN_TYPE) < 0 || !g->citadelFor(player, x, y)) continue;
            xs[n] = x, ys[n] = y, n++;
        }
    return n;
}

static const char *aiOfferSquareRefusal(const AiRecruitCalls *g, int player, int offer, int x, int y) {
    int count = PSLOT32(RVA_SHOP_OFFER_COUNTS + (size_t)offer * 4, player, PLAYER_BLOCK_SIZE);
    int flags = PSLOT32(RVA_SHOP_OFFER_FLAGS + (size_t)offer * 4, player, PLAYER_BLOCK_SIZE);
    int monster = PSLOT32(RVA_SHOP_OFFERS + (size_t)offer * 4, player, PLAYER_BLOCK_SIZE);
    if (count < 0) return "item";
    if (count == 0) return "sold_out";
    if (flags & SHOP_FLAG_AI_NEVER) return "not_for_ai";
    int available = g->offerAvailable(player, offer, x, y);
    if (!(available > 1 || (available > 0 && (flags & SHOP_FLAG_AI_IMPORTANT))))
        return available == -1 ? "cannot_pay" : available == 1 ? "too_few_to_upgrade" : "not_here";
    if (G32(RVA_SQUARE_FLAGS + ((size_t)x * MAP_COLUMN_SQUARES + (size_t)y) * SQUARE_SIZE) & SQUARE_FLAG_RECRUITED) return "square_used";
    for (int level = 1; level <= 3; level++) {
        int power = monsterAbility(monster, MONSTER_ABILITY_AIPOWCOM1 + level - 1);
        if (power > 0 && g->squareAbilityTotal(player, x, y, power, 0) < level) return "aipowcom";
    }
    int most = monsterAbility(monster, MONSTER_ABILITY_AIMAXSHOP);
    if (most == -1 || (most > 0 && g->countMonsterAt(x, y, monster, player) >= most)) return "aimaxshop";
    if (monsterAbility(monster, MONSTER_ABILITY_SHIP) > 0 && g->seaAreaSize(x, y, SHIP_SEA_SQUARES) < SHIP_SEA_SQUARES) return "no_sea";
    if (monsterAbility(monster, MONSTER_ABILITY_AIHOLD) == 1 && !g->squareHasFort(x, y)) return "aihold";
    return NULL;
}

static int aiRecruitPlayer(void) {
    for (const LuaFrame *f = luaFrames; f; f = f->up)
        if (f->wrap && luaSites[f->wrap->site].site == SITE_AI_RECRUIT) return (int)f->args->a[0];
    return -1;
}

// ---- coe5.aiActions: which mod bought or planned for an AI ---------------------------------------
#define AI_ACTIONS_MAX 64
typedef struct {
    const char *mod;
    int call;
    int a, b, c, d, e, f;
} AiAction;
static struct { AiAction list[AI_ACTIONS_MAX]; int count, dropped, turn; } aiActions[PLAYER_SLOTS_MOVED];

static void noteAiAction(int player, const char *mod, int call, int a, int b, int c, int d, int e, int f) {
    if (player < 0 || player >= PLAYER_SLOTS_MOVED) return;
    int turn = G32(RVA_TURN);
    if (aiActions[player].turn != turn) aiActions[player].count = aiActions[player].dropped = 0, aiActions[player].turn = turn;
    if (aiActions[player].count >= AI_ACTIONS_MAX) {
        aiActions[player].dropped++;
        return;
    }
    aiActions[player].list[aiActions[player].count++] = (AiAction){mod, call, a, b, c, d, e, f};
}

static int lAiActions(lua_State *L) {
    lua_Integer player = luaCheckPlayer(L, 1);
    lua_createtable(L, 0, 0);
    if (player < 0 || player >= PLAYER_SLOTS_MOVED || aiActions[player].turn != G32(RVA_TURN)) {
        lua_pushinteger(L, 0);
        return 2;
    }
    static const char *const CALLS[] = {"aiBuyOffer", "planRitual", "scrapRitualPlan"};
    for (int i = 0; i < aiActions[player].count; i++) {
        const AiAction *x = &aiActions[player].list[i];
        lua_createtable(L, 0, 8);
        lua_pushstring(L, x->mod);
        lua_setfield(L, -2, "mod");
        lua_pushstring(L, CALLS[x->call]);
        lua_setfield(L, -2, "call");
        if (x->call == AI_ACTION_BUY) {
            setIntField(L, "offer", x->a);
            setIntField(L, "monster", x->b);
            setIntField(L, "count", x->c);
            setIntField(L, "x", x->d);
            setIntField(L, "y", x->e);
            if (x->f >= 0) setIntField(L, "commander", x->f);
        } else {
            setIntField(L, "commander", x->a);
            setIntField(L, "ritual", x->b);
        }
        lua_rawseti(L, -2, i + 1);
    }
    lua_pushinteger(L, aiActions[player].dropped);
    return 2;
}

static const char *aiBuyRefusal(int sitePlayer, int humanTurn, lua_Integer player, int controller, lua_Integer offer, int shopLast) {
    if (sitePlayer < 0) return "outside_ai_recruit";
    if (player < 0 || player >= playerSlotCount()) return "bad_player";
    if (player != sitePlayer) return "other_player";
    if (!humanTurn && controller != CONTROLLER_AI) return "not_ai";
    if (offer < 0 || offer > shopLast || offer >= SHOP_OFFERS_MAX) return "bad_offer";
    return NULL;
}

static int lRecruitSquares(lua_State *L) {
    lua_Integer player = luaCheckPlayer(L, 1);
    int withOffer = !lua_isnoneornil(L, 2);
    lua_Integer offer = withOffer ? luaL_checkinteger(L, 2) : -1;
    lua_createtable(L, 0, 0);
    const AiRecruitCalls *g = aiRecruitGame();
    const char *reason = player < 0 || player >= playerSlotCount() ? "bad_player" : NULL;
    if (!reason && withOffer && (offer < 0 || offer >= SHOP_OFFERS_MAX || offer > PSLOT32(RVA_SHOP_LAST, player, PLAYER_BLOCK_SIZE)))
        reason = "bad_offer";
    if (!reason && !g) reason = "windows_only";
    if (reason) {
        LuaScript *s = luaScriptOf(L);
        refuseLuaCall(s ? s->mod : "?", "coe5.recruitSquares", reason, "player=%lld offer=%lld", (long long)player, (long long)offer);
        return 1;
    }
    int xs[SHOP_SQUARES_MAX], ys[SHOP_SQUARES_MAX], found = recruitSquaresOf(g, (int)player, xs, ys), n = 0;
    for (int i = 0; i < found; i++) {
        if (withOffer && aiOfferSquareRefusal(g, (int)player, (int)offer, xs[i], ys[i])) continue;
        size_t rec = ((size_t)xs[i] * MAP_COLUMN_SQUARES + (size_t)ys[i]) * SQUARE_SIZE;
        lua_createtable(L, 0, 3);
        setIntField(L, "x", xs[i]);
        setIntField(L, "y", ys[i]);
        setBoolField(L, "used", (G32(RVA_SQUARE_FLAGS + rec) & SQUARE_FLAG_RECRUITED) != 0);
        lua_rawseti(L, -2, ++n);
    }
    return 1;
}

typedef const char *(*AiBuySquareRule)(const AiRecruitCalls *g, int player, int offer, int x, int y);
typedef void (*AiBuyAfter)(int player, int x, int y);
static int aiBuyHumanTurn(int *x, int *y, AiBuySquareRule *rule, AiBuyAfter *after);
static int lAiBuyOffer(lua_State *L) {
    lua_Integer player = luaCheckPlayer(L, 1), offer = luaL_checkinteger(L, 2);
    lua_Integer x = luaL_checkinteger(L, 3), y = luaL_checkinteger(L, 4);
    LuaScript *s = luaScriptOf(L);
    const char *mod = s ? s->mod : "?";
    int inRange = player >= 0 && player < playerSlotCount();
    int controller = inRange ? (*(short *)playerSlotAddress(RVA_SLOT_CONTROLLER, player, 2)) : CONTROLLER_REMOVED;
    int shopLast = inRange ? PSLOT32(RVA_SHOP_LAST, player, PLAYER_BLOCK_SIZE) : -1;
    const AiRecruitCalls *g = aiRecruitGame();
    int sitePlayer = aiRecruitPlayer(), humanTurn = 0, onlyX = -1, onlyY = -1;
    AiBuySquareRule humanRule = NULL;
    AiBuyAfter humanAfter = NULL;
    if (sitePlayer < 0) humanTurn = (sitePlayer = aiBuyHumanTurn(&onlyX, &onlyY, &humanRule, &humanAfter)) >= 0;
    const char *reason = aiBuyRefusal(sitePlayer, humanTurn, player, controller, offer, shopLast);
    if (!reason && !g) reason = "windows_only";
    if (!reason && (x < 0 || y < 0 || x >= G32(RVA_MAP_DEPTH) || y >= G32(RVA_MAP_H) || x >= MAP_COLUMNS_MAX || y >= MAP_COLUMN_SQUARES))
        reason = "off_map";
    if (!reason && humanTurn && (x != onlyX || y != onlyY)) reason = "not_screen_square";
    if (!reason && humanTurn && humanRule) {
        reason = humanRule(g, (int)player, (int)offer, (int)x, (int)y);
    } else if (!reason) {
        int xs[SHOP_SQUARES_MAX], ys[SHOP_SQUARES_MAX], found = recruitSquaresOf(g, (int)player, xs, ys), mine = 0;
        for (int i = 0; i < found && !mine; i++) mine = xs[i] == x && ys[i] == y;
        reason = mine ? aiOfferSquareRefusal(g, (int)player, (int)offer, (int)x, (int)y) : "not_recruit_square";
    }
    if (reason) {
        refuseLuaCall(mod, "coe5.aiBuyOffer", reason, "player=%lld offer=%lld x=%lld y=%lld", (long long)player, (long long)offer,
                      (long long)x, (long long)y);
        lua_pushboolean(L, 0);
        lua_pushstring(L, reason);
        return 2;
    }
    int flags = PSLOT32(RVA_SHOP_OFFER_FLAGS + (size_t)offer * 4, player, PLAYER_BLOCK_SIZE);
    int monster = PSLOT32(RVA_SHOP_OFFERS + (size_t)offer * 4, player, PLAYER_BLOCK_SIZE);
    int count = PSLOT32(RVA_SHOP_OFFER_COUNTS + (size_t)offer * 4, player, PLAYER_BLOCK_SIZE);
    int commander = *(const char *)playerSlotAddress(RVA_SHOP_OFFER_NAMES + (size_t)offer * SHOP_OFFER_TEXT_SIZE, player, PLAYER_BLOCK_SIZE) != 0;
    int goldBefore = PSLOT32(RVA_PLAYER_INTS, player, PLAYER_BLOCK_SIZE), made = -1;
    if (commander) {
        made = g->buyCommander((int)player, (int)offer, (int)x, (int)y);
        g->makeSpawnbooster(made);
    } else {
        g->buyTroops((int)player, (int)offer, (int)x, (int)y);
    }
    size_t square = ((size_t)x * MAP_COLUMN_SQUARES + (size_t)y) * SQUARE_SIZE;
    if (!(flags & SHOP_FLAG_EXTRA)) G32(RVA_SQUARE_FLAGS + square) |= SQUARE_FLAG_RECRUITED;
    if (flags & SHOP_FLAG_ONCE) PSLOT32(RVA_SHOP_OFFER_COUNTS + (size_t)offer * 4, player, PLAYER_BLOCK_SIZE) = 0;
    if (humanTurn && humanAfter) humanAfter((int)player, (int)x, (int)y);
    noteAiAction((int)player, mod, AI_ACTION_BUY, (int)offer, monster, count, (int)x, (int)y, commander ? made : -1);
    writeLog("ai_offer_bought", "mod=%s player=%lld offer=%lld monster=%d count=%d commander=%d new_commander=%d x=%lld y=%lld "
             "gold_before=%d gold_after=%d flags=0x%x", mod, (long long)player, (long long)offer, monster, count, commander, made,
             (long long)x, (long long)y, goldBefore, PSLOT32(RVA_PLAYER_INTS, player, PLAYER_BLOCK_SIZE), flags);
    lua_pushboolean(L, !commander || made >= 0);
    return 1;
}

static const char *ritualPlanRefusal(int inAiSite, lua_Integer commander, int owner, int controller, int plan, int known) {
    const char *reason = ritualPlanScrapRefusal(inAiSite, commander, owner, controller, 0);
    if (reason) return reason;
    if (plan != 0) return "has_plan";
    if (!known) return "not_known";
    return NULL;
}

static int aiRitualTestArgs(lua_State *L, const char *call, int *commander, int *ritual) {
    lua_Integer c = luaL_checkinteger(L, 1), r = luaL_checkinteger(L, 2);
    const char *reason = G32(RVA_ACTIVE_PLAYER) < 0                                                  ? "no_game"
                         : c < 0 || c >= COMMANDER_TABLE_MAX || livingCommanderUnit((int)c) < 0      ? "dead_commander"
                         : r < 1 || r >= ritualSlotCount()                                           ? "bad_ritual"
                                                                                                     : NULL;
    if (reason) {
        refuseLuaCall(runningLuaMod(), call, reason, "commander=%lld ritual=%lld", (long long)c, (long long)r);
        return 0;
    }
    *commander = (int)c, *ritual = (int)r;
    return 1;
}
static int lAiRitualBad(lua_State *L) {
    int commander, ritual;
    if (!aiRitualTestArgs(L, "coe5.aiRitualBad", &commander, &ritual)) return 0;
    lua_pushboolean(L, GAME_FN(int (*)(int, int), RVA_AI_RITUAL_AI_BAD)(commander, ritual) != 0);
    return 1;
}
static int lAiRitualBadTime(lua_State *L) {
    int commander, ritual;
    if (!aiRitualTestArgs(L, "coe5.aiRitualShouldWait", &commander, &ritual)) return 0;
    lua_Integer x = luaL_optinteger(L, 3, -1), y = luaL_optinteger(L, 4, -1);
    int caster = x == -1 && y == -1;
    if (!caster && (x < 0 || y < 0 || x >= G32(RVA_MAP_DEPTH) || y >= G32(RVA_MAP_H) || x >= MAP_COLUMNS_MAX || y >= MAP_COLUMN_SQUARES)) {
        refuseLuaCall(runningLuaMod(), "coe5.aiRitualShouldWait", "off_map", "commander=%d ritual=%d x=%lld y=%lld", commander, ritual, (long long)x,
                      (long long)y);
        return 0;
    }
    lua_pushboolean(L, GAME_FN(int (*)(int, int, int, int), RVA_AI_RITUAL_BAD_TIME)(commander, ritual, (int)x, (int)y) != 0);
    return 1;
}

static int aiItemArgs(lua_State *L, const char *call, int *unit, int *item) {
    lua_Integer u = luaL_checkinteger(L, 1), it = luaL_checkinteger(L, 2);
    const char *reason = G32(RVA_ACTIVE_PLAYER) < 0                                                           ? "no_game"
                         : u < 0 || u > G32(RVA_UNIT_COUNT) || u >= UNIT_TABLE_MAX || G16(RVA_UNIT_HP + (size_t)u * UNIT_SIZE) <= 0 ? "dead_unit"
                         : it < 0 || it >= tableRecords(TABLE_ITEM) || !*(const char *)(tableAddress(TABLE_ITEM) + (size_t)it * ITEM_SIZE) ? "bad_item"
                                                                                                              : NULL;
    if (reason) {
        refuseLuaCall(runningLuaMod(), call, reason, "unit=%lld item=%lld", (long long)u, (long long)it);
        return 0;
    }
    *unit = (int)u, *item = (int)it;
    return 1;
}
static int lAiItemValue(lua_State *L) {
    int unit, item;
    if (!aiItemArgs(L, "coe5.aiItemValue", &unit, &item)) return 0;
    lua_pushinteger(L, GAME_FN(int (*)(int, int), RVA_AI_ITEM_VALUE)(unit, item));
    return 1;
}
static int lAiItemUseRating(lua_State *L) {
    int unit, item;
    if (!aiItemArgs(L, "coe5.aiItemUseRating", &unit, &item)) return 0;
    lua_pushinteger(L, GAME_FN(int (*)(int, int), RVA_AI_ITEM_USE_RATING)(unit, item));
    return 1;
}

static int lAiRandomEnemy(lua_State *L) {
    lua_Integer player = luaL_checkinteger(L, 1);
    const char *reason = G32(RVA_ACTIVE_PLAYER) < 0 ? "no_game" : player < 0 || player >= playerSlotCount() ? "bad_player" : NULL;
    if (reason) {
        refuseLuaCall(runningLuaMod(), "coe5.aiRandomEnemy", reason, "player=%lld", (long long)player);
        return 0;
    }
    lua_pushinteger(L, GAME_FN(int (*)(int), RVA_AI_RANDOM_ENEMY)((int)player));
    return 1;
}

static int lPlanRitual(lua_State *L) {
    lua_Integer commander = luaL_checkinteger(L, 1), ritual = luaL_checkinteger(L, 2);
    int owner = -1, controller = CONTROLLER_REMOVED, plan = 0, known = 0;
    if (commander >= 0 && commander < COMMANDER_TABLE_MAX) {
        int unit = G32(RVA_COMMANDERS + (size_t)commander * COMMANDER_SIZE);
        if (unit >= 0 && unit < UNIT_TABLE_MAX && G16(RVA_UNIT_HP + (size_t)unit * UNIT_SIZE) > 0) {
            int player = G16(RVA_UNIT_PLAYER + (size_t)unit * UNIT_SIZE);
            if (player >= 0 && player < playerSlotCount()) owner = player, controller = (*(short *)playerSlotAddress(RVA_SLOT_CONTROLLER, player, 2));
        }
        plan = G16(RVA_COMMANDER_AI_PLAN + (size_t)commander * COMMANDER_SIZE);
        for (int i = 0; i < COMMANDER_KNOWN_RITUALS_MAX && ritual > 0; i++) {
            int slot = G16(RVA_COMMANDER_KNOWN_RITUALS + (size_t)commander * COMMANDER_SIZE + (size_t)i * 2);
            if (slot < 1) break;
            if (slot == ritual) { known = 1; break; }
        }
    }
    LuaScript *s = luaScriptOf(L);
    const char *reason = ritualPlanRefusal(aiSiteRunning(), commander, owner, controller, plan, known);
    if (reason) {
        refuseLuaCall(s ? s->mod : "?", "coe5.planRitual", reason, "commander=%lld ritual=%lld player=%d controller=%d plan=%d",
                      (long long)commander, (long long)ritual, owner, controller, plan);
        lua_pushboolean(L, 0);
        return 1;
    }
    G16(RVA_COMMANDER_AI_PLAN + (size_t)commander * COMMANDER_SIZE) = (short)ritual;
    noteAiAction(owner, s ? s->mod : "?", AI_ACTION_PLAN, (int)commander, (int)ritual, 0, 0, 0, 0);
    writeLog("ai_plan_set", "mod=%s commander=%lld player=%d ritual=%lld", s ? s->mod : "?", (long long)commander, owner, (long long)ritual);
    lua_pushboolean(L, 1);
    return 1;
}

static int lTerrainMatch(lua_State *L) {
    lua_Integer code = luaL_checkinteger(L, 1), x = luaL_checkinteger(L, 2), y = luaL_checkinteger(L, 3);
    if (code < TERRAIN_MATCH_CODE_MIN || code >= TERRAIN_TABLE_MAX) {
        lua_pushnil(L);
        return 1;
    }
    if (x < 0 || y < 0 || x >= G32(RVA_MAP_DEPTH) || y >= G32(RVA_MAP_H) || x >= MAP_COLUMNS_MAX || y >= MAP_COLUMN_SQUARES) {
        lua_pushboolean(L, 0);
        return 1;
    }
    lua_pushboolean(L, ritualTerrainAt((int)code, (int)x, (int)y) > 0);
    return 1;
}

// ---- The trace: coe5.keepTraceLines -------------------------------------------------------------
static int lKeepTraceLines(lua_State *L) {
    LuaScript *s = luaScriptOf(L);
    const char *mod = s ? s->mod : "?";
    if (lua_isnoneornil(L, 1)) {
        setTraceKeepList(NULL, NULL, 0);
        writeLog("trace_filter_set", "mod=%s words=0", mod);
        lua_pushboolean(L, 1);
        return 1;
    }
    if (!lua_istable(L, 1)) {
        refuseLuaCall(mod, "coe5.keepTraceLines", "not_a_list", "type=%s", luaL_typename(L, 1));
        lua_pushboolean(L, 0);
        return 1;
    }
    lua_Unsigned n = lua_rawlen(L, 1);
    coe5seChargeLuaSteps(L, (size_t)n);
    if (n > INT_MAX) n = INT_MAX;
    const char **words = n ? calloc((size_t)n, sizeof *words) : NULL;
    size_t *lengths = n ? calloc((size_t)n, sizeof *lengths) : NULL;
    const char *reason = n && (!words || !lengths) ? "out_of_memory" : NULL;
    lua_Unsigned bad = 0;
    for (lua_Unsigned i = 1; !reason && i <= n; i++) {
        if (lua_rawgeti(L, 1, (lua_Integer)i) != LUA_TSTRING) reason = "not_a_string";
        else reason = traceKeepWordProblem(words[i - 1] = lua_tolstring(L, -1, &lengths[i - 1]), lengths[i - 1]);
        if (reason) bad = i;
        lua_pop(L, 1);
    }
    if (!reason && n && !installTraceFilter()) reason = "site_unavailable";
    if (!reason && !setTraceKeepList(words, lengths, (int)n)) reason = "out_of_memory";
    free(words);
    free(lengths);
    if (reason) {
        refuseLuaCall(mod, "coe5.keepTraceLines", reason, "words=%llu entry=%llu", (unsigned long long)n, (unsigned long long)bad);
        lua_pushboolean(L, 0);
        return 1;
    }
    writeLog("trace_filter_set", "mod=%s words=%llu", mod, (unsigned long long)n);
    lua_pushboolean(L, 1);
    return 1;
}
