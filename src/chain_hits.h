#pragma once

#define CHAIN_WORD          "chain"
#define CHAIN_RANGE_MAX     999
#define CHAIN_LEVEL_MAX     10
#define CHAIN_STRIKE_CALLS  12
#define CHAIN_FLY_WEAPON    (-2)
#define CHAIN_FLY_STEPS     100
#define CHAIN_FLY_APART     10
#define CHAIN_FLY_LANDS     99999

enum { CHAIN_SIDE_ENEMY, CHAIN_SIDE_ALL, CHAIN_SIDE_FRIEND };
enum { CHAIN_ON, CHAIN_RANGE, CHAIN_CHANCE, CHAIN_SIDE, CHAIN_FIELD_COUNT };
static const char *const CHAIN_WORDS[] = {CHAIN_WORD, "chainrange", "chainchance", "chainall", "chainfriend"};

static struct {
    int (*weapons)[CHAIN_FIELD_COUNT];
    int size;
} chains;

typedef int (*ChainHitFn)(int attacker, int target, int weapon, unsigned long long value, int level, int type, int *left, int swept);
typedef int (*ChainStrikeFn)(int attacker, int weapon, unsigned long long value, int type, int x, int y, int aoe, int level, int found);
typedef int (*ChainInRangeFn)(int a, int b, int range, long long flags);
static ChainHitFn chainGameHit;
static ChainStrikeFn chainGameStrike;
static ChainInRangeFn chainGameInRange;
static int (*chainGameRandom)(int n);
static int (*chainGameDistance)(int unit, int other, int *cheb);
static int (*chainGameAddFly)(int attacker, int weapon, unsigned long long dmg, int type, int fromX, int fromY, int toX, int toY, int n);
static int (*chainGameStepAll)(int steps);
static void (*chainGameScreen)(int microseconds);
static int (*chainGameUnitAt)(int x, int y);
static void (*chainGameLog)(int attacker, int target, int weapon);

typedef struct ChainStrike {
    unsigned long long value;
    int x, y;
    int extra;
    struct ChainStrike *outer;
} ChainStrike;
static ChainStrike *chainStrikeNow;
static int chainRunning;

static const int CHAIN_DEFAULTS[CHAIN_FIELD_COUNT] = {0, 0, 100, CHAIN_SIDE_ENEMY};

static int chainFieldInRange(int field, long long value) {
    static const int LOW[CHAIN_FIELD_COUNT] = {0, 0, 1, CHAIN_SIDE_ENEMY}, HIGH[CHAIN_FIELD_COUNT] = {1, CHAIN_RANGE_MAX, 100, CHAIN_SIDE_FRIEND};
    return field >= 0 && field < CHAIN_FIELD_COUNT && value >= LOW[field] && value <= HIGH[field];
}

static int chainFieldGiven(int field, long long value) { return chainFieldInRange(field, value) && (field != CHAIN_RANGE || value > 0); }

static int chainFieldOf(int weapon, int field) {
    if (field < 0 || field >= CHAIN_FIELD_COUNT) return 0;
    return weapon >= 0 && weapon < chains.size ? chains.weapons[weapon][field] : CHAIN_DEFAULTS[field];
}
static int chainOf(int weapon) { return chainFieldOf(weapon, CHAIN_ON); }

static int chainReachOf(int weapon) {
    int reach = chainFieldOf(weapon, CHAIN_RANGE);
    const unsigned char *w = reach ? NULL : lookWeaponRecord(weapon);
    if (w) reach = *(const int *)(w + WEAPON_RANGE);
    return reach < 1 ? 1 : reach > CHAIN_RANGE_MAX ? CHAIN_RANGE_MAX : reach;
}

static int setChainField(int weapon, int field, int value) {
    int records = tableRecords(TABLE_WEAPON);
    if (weapon < 0 || weapon >= records || !chainFieldInRange(field, value)) return 0;
    if (weapon >= chains.size) {
        if (value == CHAIN_DEFAULTS[field]) return 1;
        int(*grown)[CHAIN_FIELD_COUNT] = realloc(chains.weapons, (size_t)records * sizeof *grown);
        if (!grown) return 0;
        for (int w = chains.size; w < records; w++) memcpy(grown[w], CHAIN_DEFAULTS, sizeof CHAIN_DEFAULTS);
        chains.weapons = grown;
        chains.size = records;
    }
    chains.weapons[weapon][field] = value;
    return 1;
}

static int chainWordField(const char *word, int *value) {
    static const int FIELDS[] = {CHAIN_ON, CHAIN_RANGE, CHAIN_CHANCE, CHAIN_SIDE, CHAIN_SIDE};
    static const int BARE[] = {1, 0, 0, CHAIN_SIDE_ALL, CHAIN_SIDE_FRIEND};
    *value = 0;
    for (size_t i = 0; i < sizeof CHAIN_WORDS / sizeof CHAIN_WORDS[0]; i++)
        if (!strcmp(word, CHAIN_WORDS[i])) {
            *value = BARE[i];
            return FIELDS[i];
        }
    return -1;
}

static void chainBeforePass(int level) {
    if (level != 2) return;
    for (int w = 0; w < chains.size; w++) memcpy(chains.weapons[w], CHAIN_DEFAULTS, sizeof CHAIN_DEFAULTS);
}

static void clearChainWords(int weapon) {
    if (weapon < 0 || weapon >= chains.size) return;
    chains.weapons[weapon][CHAIN_ON] = 0;
    chains.weapons[weapon][CHAIN_SIDE] = CHAIN_SIDE_ENEMY;
}

static void chainWordLine(const char *word, const char *args, int mod, int level) {
    if (level != 2) return;
    int bare, field = chainWordField(word, &bare), weapon = G32(RVA_WEAPON_CURRENT), value = bare;
    const char *p = args;
    if (weapon < 0 || weapon >= tableRecords(TABLE_WEAPON)) {
        refuseC5mLine(word, spellModName(mod), "no_weapon", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    if (!bare) {
        char number[16], *end = NULL;
        int len = readWord(&p, number, sizeof number);
        long long n = len > 0 && (size_t)len < sizeof number ? strtoll(number, &end, 10) : 0;
        if (!end || end == number || *end || !chainFieldGiven(field, n)) p = "bad";
        value = (int)n;
    }
    skipSpaces(&p);
    if (!isLineEnd(p)) {
        refuseC5mLine(word, spellModName(mod), "bad_value", "line=%d text=%.40s", G32(RVA_MOD_LINE), args);
        return;
    }
    if (!setChainField(weapon, field, value)) {
        refuseC5mLine(word, spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    writeLog("chain_word_set", "mod=%s weapon=%d word=%s value=%d line=%d", spellModName(mod), weapon, word, value, G32(RVA_MOD_LINE));
}
static void chainLine(const char *args, int mod, int level) { chainWordLine(CHAIN_WORDS[0], args, mod, level); }
static void chainrangeLine(const char *args, int mod, int level) { chainWordLine(CHAIN_WORDS[1], args, mod, level); }
static void chainchanceLine(const char *args, int mod, int level) { chainWordLine(CHAIN_WORDS[2], args, mod, level); }
static void chainallLine(const char *args, int mod, int level) { chainWordLine(CHAIN_WORDS[3], args, mod, level); }
static void chainfriendLine(const char *args, int mod, int level) { chainWordLine(CHAIN_WORDS[4], args, mod, level); }

static void chainHoverText(int range, int chance, int side, char *out, size_t size) {
    static const char *const NEXT_TO[] = {"another enemy", "another unit", "another friendly unit"};
    static const char *const CLOSEST[] = {"the closest other enemy", "the closest other unit", "the closest friendly unit"};
    char where[80], odds[48] = "it will";
    if (side < CHAIN_SIDE_ENEMY || side > CHAIN_SIDE_FRIEND) side = CHAIN_SIDE_ENEMY;
    if (range > 1) snprintf(where, sizeof where, "%s within %d squares of it", CLOSEST[side], range);
    else snprintf(where, sizeof where, "%s next to it", NEXT_TO[side]);
    if (chance < 100) snprintf(odds, sizeof odds, "it has a %d%% chance to", chance);
    snprintf(out, size, "If the attack wounds its target, %s carry on to a new attack against %s.", odds, where);
}

static void chainTextLine(int weapon) {
    if (!chainOf(weapon)) return;
    char hover[200];
    chainHoverText(chainReachOf(weapon), chainFieldOf(weapon, CHAIN_CHANCE), chainFieldOf(weapon, CHAIN_SIDE), hover, sizeof hover);
    textButton(0, "(chain)");
    tooltip(hover);
}

// ---- The strike and the hit ----------------------------------------------------------------------
typedef struct {
    int unit, x, y, distance;
} ChainCandidate;
typedef struct {
    ChainCandidate *list;
    int count, capacity;
    int fromX, fromY;
} ChainCandidates;

typedef struct {
    int slot;
    int attacker, weapon, type, level;
    unsigned long long value;
    int wounded, fromX, fromY;
    ChainCandidate target;
    ChainCandidates candidates;
    int mode;
    float boltX, boltY;
} ChainHop;
static struct {
    ChainHop *list;
    int count, capacity;
    int launched;
    int depth;
    int installed;
} chainHops;

enum { CHAIN_STRIKE_GAME, CHAIN_STRIKE_FLY, CHAIN_STRIKE_EXTRA };

static int chainStrikeRun(int attacker, int weapon, unsigned long long value, int type, int x, int y, int aoe, int level, int found, int kind) {
    ChainStrike here = {value, x, y, kind == CHAIN_STRIKE_EXTRA, chainStrikeNow};
    chainStrikeNow = &here;
    int answer = chainGameStrike(attacker, weapon, value, type, x, y, aoe, level, found);
    chainStrikeNow = here.outer;
    if (!here.outer && kind == CHAIN_STRIKE_GAME && chainHops.count) chainGameStepAll(-1);
    return answer;
}
static int chainStrikeCall(int attacker, int weapon, unsigned long long value, int type, int x, int y, int aoe, int level, int found) {
    return chainStrikeRun(attacker, weapon, value, type, x, y, aoe, level, found, CHAIN_STRIKE_GAME);
}
static int chainFlyStrikeCall(int attacker, int weapon, unsigned long long value, int type, int x, int y, int aoe, int level, int found) {
    return chainStrikeRun(attacker, weapon, value, type, x, y, aoe, level, found, CHAIN_STRIKE_FLY);
}
static int chainNextStrikeCall(int attacker, int weapon, unsigned long long value, int type, int x, int y, int aoe, int level, int found) {
    if (chainStrikeNow && chainStrikeNow->extra) {
        writeLog("chain_next_skipped", "attacker=%d weapon=%d x=%d y=%d level=%d", attacker, weapon, x, y, level);
        return 0;
    }
    return chainStrikeCall(attacker, weapon, value, type, x, y, aoe, level, found);
}

static int chainRoom(int level) { return level + 1 <= CHAIN_LEVEL_MAX; }

static int *chainGridUnit(int x, int y) {
    return (int *)(GAME_PTR(RVA_BATTLE_GRID) + ((size_t)x * BATTLE_ROWS + (size_t)y) * BATTLE_CELL_SIZE);
}

static int listChainCandidates(int attacker, int wounded, int weapon, ChainCandidates *out) {
    int width = G32(RVA_BATTLE_WIDTH), range = chainReachOf(weapon), side = chainFieldOf(weapon, CHAIN_SIDE);
    int attackerPlayer = attacker >= 0 && attacker < UNIT_TABLE_MAX ? (short)G16(RVA_UNIT_PLAYER + (size_t)attacker * UNIT_SIZE) : -1;
    long long flags;
    memcpy(&flags, tableAddress(TABLE_WEAPON) + (size_t)weapon * WEAPON_SIZE + WEAPON_FLAGS, sizeof flags);
    if (width > BATTLE_COLUMNS_MAX) width = BATTLE_COLUMNS_MAX;
    for (int x = 0; x < width; x++)
        for (int y = 0; y < BATTLE_ROWS; y++) {
            int u = *chainGridUnit(x, y);
            if (u == wounded && out->fromX < 0) out->fromX = x, out->fromY = y;
            if (u < 0 || u >= UNIT_TABLE_MAX || u == attacker || u == wounded) continue;
            size_t at = (size_t)u * UNIT_SIZE;
            if ((short)G16(RVA_UNIT_MONSTER + at) < 0 || (short)G16(RVA_UNIT_HP + at) < 0) continue;
            int same = playerSameTeam(attackerPlayer, (short)G16(RVA_UNIT_PLAYER + at));
            if ((side == CHAIN_SIDE_ENEMY && same) || (side == CHAIN_SIDE_FRIEND && !same)) continue;
            if (chainGameInRange(wounded, u, range, flags) <= 0 || !weaponTraitVerdict(weapon, u, NULL)) continue;
            int distance = chainGameDistance(wounded, u, NULL);
            if (distance < 0) continue;
            if (!growList((void **)&out->list, &out->capacity, out->count + 1, sizeof *out->list)) {
                writeLogError("chain_hit_skipped", "reason=out_of_memory weapon=%d", weapon);
                out->count = 0;
                return 0;
            }
            out->list[out->count++] = (ChainCandidate){u, x, y, distance};
        }
    return out->count > 0;
}

static int chainCandidateStands(const ChainCandidate *c) {
    return (short)G16(RVA_UNIT_HP + (size_t)c->unit * UNIT_SIZE) >= 0 && *chainGridUnit(c->x, c->y) == c->unit;
}

static int pickChainTarget(const ChainCandidates *c, ChainCandidate *pick) {
    int nearest = INT_MAX, ties = 0;
    for (int i = 0; i < c->count; i++) {
        if (c->list[i].distance > nearest || !chainCandidateStands(&c->list[i])) continue;
        if (c->list[i].distance < nearest) nearest = c->list[i].distance, ties = 0;
        ties++;
    }
    if (!ties) return 0;
    int at = ties > 1 ? chainGameRandom(ties) : 0;
    if (at < 0 || at >= ties) at = 0;
    for (int i = 0; i < c->count; i++)
        if (c->list[i].distance == nearest && chainCandidateStands(&c->list[i]) && !at--) {
            *pick = c->list[i];
            return 1;
        }
    return 0;
}

static void chainStrikeUnit(int attacker, int weapon, unsigned long long value, int type, int level, int x, int y) {
    chainRunning++;
    chainStrikeRun(attacker, weapon, value, type, x, y, 0, level + 1, 0, CHAIN_STRIKE_EXTRA);
    chainRunning--;
}

// ---- The flight ----------------------------------------------------------------------------------

static int isChainBoltLook(int look) {
    if (look < 1 || look >= VISUAL_FX_ROWS) return 0;
    int kind = G32(RVA_VISUAL_FX_TABLE + (size_t)look * VISUAL_FX_SIZE + VISUAL_FX_FLAGS) & 0xff;
    return kind == 22 || kind == 23;
}

static int isFlyPair(long long mode, long long look);

static void chainHopLooks(int weapon, int *mode, int *look) {
    const unsigned char *w = lookWeaponRecord(weapon);
    *mode = w ? *(const int *)(w + WEAPON_FLYMODE) : 0;
    *look = w ? *(const int *)(w + WEAPON_FLYLOOK) : 0;
    if (*mode >= 1 && (*mode == 1 || *look > 0) && isFlyPair(*mode, *look)) return;
    int bolt = w && isChainBoltLook(*(const int *)(w + WEAPON_LOOK));
    *mode = bolt ? 0 : 5;
    *look = bolt ? 0 : VISUAL_FX_TRACER;
}

static int chainFlySpeed(int mode, int square) {
    int base = mode == 3 || mode == 10 ? 240000 : mode == 4 || mode == 9 || mode == 11 || mode == 12 ? 340000 : mode == 1 ? 230000
               : mode == 8 ? 640000 : mode == 0 || mode == 5 || mode == 7 ? 1000000 : 140000;
    long long scaled = square > 0 ? 2500LL * square : 0, root = 0;
    for (long long bit = 1LL << 31; bit; bit >>= 1)
        if ((root + bit) * (root + bit) <= scaled) root += bit;
    int speed = (int)(base / (root > 1 ? root : 1));
    return speed > 1 ? speed : 1;
}

static void chainHopTiming(int mode, int look, int square, int *speed, int *wait) {
    if (look == VISUAL_FX_TRACER) mode = 1;
    *speed = chainFlySpeed(mode, square), *wait = 0;
    if (mode == 0 || mode == 4 || mode == 5 || mode == 7 || mode == 8 || mode == 12) {
        int steps = (CHAIN_FLY_LANDS + *speed) / *speed;
        if (steps < CHAIN_FLY_STEPS) *wait = CHAIN_FLY_STEPS - steps;
    } else if (*speed > (CHAIN_FLY_LANDS + 1) / CHAIN_FLY_STEPS) {
        *speed = (CHAIN_FLY_LANDS + 1) / CHAIN_FLY_STEPS;
    }
}

static int launchChainHop(ChainHop *hop) {
    if (!chainHops.installed || hop->fromX < 0 || hop->fromY < 0) return 0;
    int slot = 0, last = G32(RVA_FLY_WEAPONS_LAST);
    while (slot <= last && slot < FLY_WEAPONS_MAX && *flyField(slot, FLY_WEAPON_WEAPON) != -1) slot++;
    if (slot < FLY_WEAPONS_MAX) {
        if (slot > last) *flyField(slot, FLY_WEAPON_WEAPON) = -1;
        chainGameAddFly(hop->attacker, CHAIN_FLY_WEAPON, 0, 0, hop->fromX, hop->fromY, hop->target.x, hop->target.y, 0);
    }
    if (slot >= FLY_WEAPONS_MAX || *flyField(slot, FLY_WEAPON_WEAPON) != CHAIN_FLY_WEAPON || *flyField(slot, FLY_WEAPON_ATTACKER) != hop->attacker) {
        writeLog("chain_flight_skipped", "reason=no_free_entry attacker=%d weapon=%d target=%d", hop->attacker, hop->weapon, hop->target.unit);
        return 0;
    }
    int look, speed, wait, dx = *flyField(slot, FLY_WEAPON_TO_X) - *flyField(slot, FLY_WEAPON_FROM_X),
                           dy = *flyField(slot, FLY_WEAPON_TO_Y) - *flyField(slot, FLY_WEAPON_FROM_Y);
    chainHopLooks(hop->weapon, &hop->mode, &look);
    chainHopTiming(hop->mode, look, dx * dx + dy * dy, &speed, &wait);
    wait += chainHops.launched++ * CHAIN_FLY_APART % CHAIN_FLY_STEPS;
    *flyField(slot, FLY_WEAPON_LOOK) = look;
    *flyField(slot, FLY_WEAPON_SPEED) = speed;
    *flyField(slot, FLY_WEAPON_PROGRESS) = -wait * speed;
    hop->slot = slot;
    writeLog("chain_flight", "attacker=%d weapon=%d from=%d target=%d fx=%d fy=%d x=%d y=%d mode=%d look=%d wait=%d steps=%d", hop->attacker,
             hop->weapon, hop->wounded, hop->target.unit, hop->fromX, hop->fromY, hop->target.x, hop->target.y, hop->mode, look, wait,
             wait + CHAIN_FLY_LANDS / speed);
    return 1;
}

static void strikeChainHop(const ChainHop *hop) {
    int shown = G32(RVA_TEST_GAME_FLAG) != 0;
    float x = GF(RVA_VISUAL_FX_CHAIN_X), y = GF(RVA_VISUAL_FX_CHAIN_Y);
    if (shown) GF(RVA_VISUAL_FX_CHAIN_X) = hop->boltX, GF(RVA_VISUAL_FX_CHAIN_Y) = hop->boltY;
    chainStrikeUnit(hop->attacker, hop->weapon, hop->value, hop->type, hop->level, hop->target.x, hop->target.y);
    if (shown) GF(RVA_VISUAL_FX_CHAIN_X) = x, GF(RVA_VISUAL_FX_CHAIN_Y) = y;
}

static int landChainHop(ChainHop *hop) {
    if (!chainCandidateStands(&hop->target)) {
        int x = hop->target.x, y = hop->target.y;
        if (!pickChainTarget(&hop->candidates, &hop->target)) {
            int there = chainGameUnitAt(x, y), alive = there >= 0 && there < UNIT_TABLE_MAX && (short)G16(RVA_UNIT_HP + (size_t)there * UNIT_SIZE) >= 0;
            writeLog("chain_flight_empty", "attacker=%d weapon=%d from=%d x=%d y=%d struck=%d", hop->attacker, hop->weapon, hop->wounded, x, y, !alive);
            if (!alive) strikeChainHop(hop);
            return 1;
        }
        hop->fromX = x, hop->fromY = y;
        if (launchChainHop(hop)) return 0;
    }
    chainGameLog(hop->attacker, hop->target.unit, hop->weapon);
    writeLog("chain_hit", "attacker=%d weapon=%d from=%d target=%d x=%d y=%d level=%d value=%llu", hop->attacker, hop->weapon, hop->wounded,
             hop->target.unit, hop->target.x, hop->target.y, hop->level + 1, hop->value);
    strikeChainHop(hop);
    return 1;
}

static void freeChainEntry(int slot) {
    *flyField(slot, FLY_WEAPON_WEAPON) = -1;
    int last = G32(RVA_FLY_WEAPONS_LAST);
    while (last >= 0 && *flyField(last, FLY_WEAPON_WEAPON) == -1) last--;
    G32(RVA_FLY_WEAPONS_LAST) = last;
}

static void chainFlightStep(void) {
    chainHops.depth++;
    for (int i = 0; i < chainHops.count; i++) {
        ChainHop hop = chainHops.list[i];
        if (hop.slot < 0) continue;
        if (*flyField(hop.slot, FLY_WEAPON_WEAPON) != CHAIN_FLY_WEAPON || *flyField(hop.slot, FLY_WEAPON_ATTACKER) != hop.attacker ||
            *flyField(hop.slot, FLY_WEAPON_TO_X) != 2 * hop.target.x + 1 || *flyField(hop.slot, FLY_WEAPON_TO_Y) != 2 * hop.target.y + 1) {
            writeLogError("chain_flight_lost", "reason=entry_taken slot=%d attacker=%d weapon=%d target=%d", hop.slot, hop.attacker, hop.weapon, hop.target.unit);
            chainHops.list[i].slot = -1;
            free(hop.candidates.list);
            continue;
        }
        int progress = *flyField(hop.slot, FLY_WEAPON_PROGRESS), speed = *flyField(hop.slot, FLY_WEAPON_SPEED);
        if (progress >= 0) *flyField(hop.slot, FLY_WEAPON_MODE) = hop.mode;
        if (progress + speed <= CHAIN_FLY_LANDS) continue;
        freeChainEntry(hop.slot);
        chainHops.list[i].slot = hop.slot = -1;
        if (landChainHop(&hop)) free(hop.candidates.list);
        else chainHops.list[i] = hop;
    }
    chainHops.launched = 0;
    if (--chainHops.depth) return;
    int kept = 0;
    for (int i = 0; i < chainHops.count; i++)
        if (chainHops.list[i].slot >= 0) chainHops.list[kept++] = chainHops.list[i];
    chainHops.count = kept;
}

static void chainScreenCall(int microseconds) {
    if (chainHops.count) chainFlightStep();
    else chainHops.launched = 0;
    chainGameScreen(microseconds);
}

static int chainFlyWeapon(int index, int weapon) {
    if (weapon != CHAIN_FLY_WEAPON) return weapon;
    for (int i = 0; i < chainHops.count; i++)
        if (chainHops.list[i].slot == index) return chainHops.list[i].weapon;
    return weapon;
}

// ---- The wound -----------------------------------------------------------------------------------

static void chainAfterWound(int attacker, int wounded, int weapon, unsigned long long value, int type, int level, ChainCandidates *c) {
    int anyone = 0;
    for (int i = 0; i < c->count && !anyone; i++) anyone = chainCandidateStands(&c->list[i]);
    if (!anyone) return;
    int chance = chainFieldOf(weapon, CHAIN_CHANCE);
    if (chance < 100 && chainGameRandom(100) >= chance) return;
    ChainHop hop = {.slot = -1, .attacker = attacker, .weapon = weapon, .type = type, .level = level, .value = value, .wounded = wounded,
                    .fromX = c->fromX, .fromY = c->fromY, .candidates = *c,
                    .boltX = GF(RVA_VISUAL_FX_CHAIN_X), .boltY = GF(RVA_VISUAL_FX_CHAIN_Y)};
    if (!pickChainTarget(c, &hop.target)) return;
    if (hop.fromX < 0) hop.fromX = chainStrikeNow->x, hop.fromY = chainStrikeNow->y;
    if (growList((void **)&chainHops.list, &chainHops.capacity, chainHops.count + 1, sizeof *chainHops.list) && launchChainHop(&hop)) {
        chainHops.list[chainHops.count++] = hop;
        *c = (ChainCandidates){NULL, 0, 0, -1, -1};
        return;
    }
    landChainHop(&hop);
}

static int chainHitHook(int attacker, int target, int weapon, unsigned long long value, int level, int type, int *left, int swept) {
    ChainCandidates c = {NULL, 0, 0, -1, -1};
    unsigned long long start = chainStrikeNow ? chainStrikeNow->value : 0;
    int eligible = chainOf(weapon) && !chainRunning && chainStrikeNow && target >= 0 && target < UNIT_TABLE_MAX &&
                   chainRoom(level) && weaponChainFromCounts(weapon, target) && listChainCandidates(attacker, target, weapon, &c);
    int answer = chainGameHit(attacker, target, weapon, value, level, type, left, swept);
    if (eligible && answer > 0) chainAfterWound(attacker, target, weapon, start, type, level, &c);
    free(c.list);
    return answer;
}

// ---- The game's side -----------------------------------------------------------------------------
static int gameChainHit(int attacker, int target, int weapon, unsigned long long value, int level, int type, int *left, int swept) {
    return GAME_FN(ChainHitFn, RVA_WEAPON_HIT)(attacker, target, weapon, value, level, type, left, swept);
}
static int gameChainStrike(int attacker, int weapon, unsigned long long value, int type, int x, int y, int aoe, int level, int found) {
    return GAME_FN(ChainStrikeFn, RVA_DO_WEAPON_ATTACK)(attacker, weapon, value, type, x, y, aoe, level, found);
}
static int gameChainRandom(int n) { return GAME_FN(int (*)(int), RVA_RANDOM)(n); }
static int gameChainStepAll(int steps) { return GAME_FN(int (*)(int), RVA_FLY_WEAPONS_STEP)(steps); }
static void gameChainScreen(int microseconds) { GAME_FN(void (*)(int), RVA_BATTLE_SCREEN)(microseconds); }
static void gameChainLog(int attacker, int target, int weapon) {
    const unsigned char *w = lookWeaponRecord(weapon);
    GAME_FN(void (*)(int, int, int, const char *, ...), RVA_BATTLE_LOG)
    (attacker, target, 2, "%.40s chains to %.40s", w ? (const char *)w : "", GAME_FN(const char *(*)(int), RVA_UNIT_SHOWN_NAME)(target));
}

#ifndef __aarch64__
static int gameChainInRange(int a, int b, int range, long long flags) {
    return GAME_FN(ChainInRangeFn, RVA_BATTLE_IN_RANGE)(a, b, range, flags);
}

#define CHAIN_STUB_SIZE 0x20
static int installChainCalls(int *strikes) {
    static const struct {
        unsigned int rva;
        const char *name;
    } CALLS[CHAIN_STRIKE_CALLS] = {
        {RVA_DO_WEAPON_ATTACK_NEXT_CALL, "chain_strike_next"}, {RVA_DO_WEAPON_ATTACK_NEXT_EMPTY_CALL, "chain_strike_next_empty"},
        {RVA_DEATH_STRIKE_CALL_A, "chain_strike_death_a"},     {RVA_DEATH_STRIKE_CALL_B, "chain_strike_death_b"},
        {RVA_DEATH_STRIKE_CALL_C, "chain_strike_death_c"},     {RVA_DEATH_STRIKE_CALL_D, "chain_strike_death_d"},
        {RVA_DEATH_STRIKE_CALL_E, "chain_strike_death_e"},     {RVA_TRAP_STRIKE_CALL_A, "chain_strike_trap_a"},
        {RVA_TRAP_STRIKE_CALL_B, "chain_strike_trap_b"},       {RVA_TRAP_STRIKE_CALL_C, "chain_strike_trap_c"},
        {RVA_FLY_STRIKE_CALL, "chain_strike_fly"},             {RVA_FLY_ARRIVE_STRIKE_CALL, "chain_strike_fly_arrive"},
    };
    unsigned char *stubs = allocNear(gameBase + RVA_TEXT_SECTION);
    *strikes = 0;
    if (!stubs) {
        writeLog("hook_skipped", "site=chain reason=no_near_page");
        return 0;
    }
    makePagesReadExecute(stubs, 0x1000);
    for (int i = 0; i < CHAIN_STRIKE_CALLS; i++)
        *strikes += i < 2 ? redirectCall(CALLS[i].rva, RVA_DO_WEAPON_ATTACK, stubs + CHAIN_STUB_SIZE, (void *)chainNextStrikeCall, CALLS[i].name, NULL)
                    : i < CHAIN_STRIKE_CALLS - 2
                        ? redirectCall(CALLS[i].rva, RVA_DO_WEAPON_ATTACK, stubs, (void *)chainStrikeCall, CALLS[i].name, NULL)
                        : redirectCall(CALLS[i].rva, RVA_DO_WEAPON_ATTACK, stubs + 4 * CHAIN_STUB_SIZE, (void *)chainFlyStrikeCall, CALLS[i].name, NULL);
    if (*strikes != CHAIN_STRIKE_CALLS) return 0;
    chainHops.installed =
        redirectCall(RVA_FLY_STEP_SCREEN_CALL, RVA_BATTLE_SCREEN, stubs + 3 * CHAIN_STUB_SIZE, (void *)chainScreenCall, "chain_flight", NULL);
    return redirectCall(RVA_DO_WEAPON_ATTACK_HIT_CALL, RVA_WEAPON_HIT, stubs + 2 * CHAIN_STUB_SIZE, (void *)chainHitHook, "chain_hit", NULL);
}
#else
static int battleInRangeCopy(int a, int b, int range, long long flags);
static int gameChainInRange(int a, int b, int range, long long flags) { return battleInRangeCopy(a, b, range, flags); }

static int installChainCalls(int *strikes) {
    static const struct {
        unsigned int rva;
        const char *name;
    } CALLS[CHAIN_STRIKE_CALLS] = {
        {RVA_DO_WEAPON_ATTACK_NEXT_CALL, "chain_strike_next"}, {RVA_DO_WEAPON_ATTACK_NEXT_EMPTY_CALL, "chain_strike_next_empty"},
        {RVA_DEATH_STRIKE_CALL_A, "chain_strike_death_a"},     {RVA_DEATH_STRIKE_CALL_B, "chain_strike_death_b"},
        {RVA_DEATH_STRIKE_CALL_C, "chain_strike_death_c"},     {RVA_DEATH_STRIKE_CALL_D, "chain_strike_death_d"},
        {RVA_DEATH_STRIKE_CALL_E, "chain_strike_death_e"},     {RVA_TRAP_STRIKE_CALL_A, "chain_strike_trap_a"},
        {RVA_TRAP_STRIKE_CALL_B, "chain_strike_trap_b"},       {RVA_TRAP_STRIKE_CALL_C, "chain_strike_trap_c"},
        {RVA_FLY_STRIKE_CALL, "chain_strike_fly"},             {RVA_FLY_STRIKE_EMPTY_CALL, "chain_strike_fly_empty"},
    };
    unsigned char *strike = newTrampoline((void *)chainStrikeCall), *next = newTrampoline((void *)chainNextStrikeCall),
                  *fly = newTrampoline((void *)chainFlyStrikeCall);
    *strikes = 0;
    for (int i = 0; i < CHAIN_STRIKE_CALLS; i++)
        *strikes += pointMinRangeCall(CALLS[i].rva, RVA_DO_WEAPON_ATTACK, i < 2 ? next : i < CHAIN_STRIKE_CALLS - 2 ? strike : fly, CALLS[i].name);
    if (*strikes != CHAIN_STRIKE_CALLS) return 0;
    chainHops.installed = pointMinRangeCall(RVA_FLY_STEP_SCREEN_CALL, RVA_BATTLE_SCREEN, newTrampoline((void *)chainScreenCall), "chain_flight");
    return pointMinRangeCall(RVA_DO_WEAPON_ATTACK_HIT_CALL, RVA_WEAPON_HIT, newTrampoline((void *)chainHitHook), "chain_hit");
}
#endif

static void chainInit(void) {
    chainGameHit = gameChainHit;
    chainGameStrike = gameChainStrike;
    chainGameInRange = gameChainInRange;
    chainGameRandom = gameChainRandom;
    chainGameDistance = gameMinRangeDistance;
    chainGameAddFly = beamAddFlyWeapon;
    chainGameStepAll = gameChainStepAll;
    chainGameScreen = gameChainScreen;
    chainGameUnitAt = gameBeamUnitAt;
    chainGameLog = gameChainLog;
    int words = apiAddModCommand("chain", chainLine) + apiAddModCommand("chainrange", chainrangeLine) +
                apiAddModCommand("chainchance", chainchanceLine) + apiAddModCommand("chainall", chainallLine) +
                apiAddModCommand("chainfriend", chainfriendLine);
    int strikes = 0, hit = installChainCalls(&strikes);
    writeResultLog(words == 5 && strikes == CHAIN_STRIKE_CALLS && hit && chainHops.installed, "chain_installed",
                   "words=%d of 5 strikes=%d of %d hit=%d flight=%d", words, strikes, CHAIN_STRIKE_CALLS, hit, chainHops.installed);
}
