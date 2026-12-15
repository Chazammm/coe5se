#pragma once

#define MIN_RANGE_WORD "minrange"

static struct {
    int *squares;
    int size;
} minRanges;

static struct {
    int unit, weapon;
} minRangeAim = {-1, -1};
static int minRangeActive;

typedef int (*MinRangeDistanceFn)(int unit, int other, int *cheb);
typedef int (*MinRangeRandomTargetFn)(int unit, int trgrank, int range, int aoe, unsigned long long mode, unsigned long long flags);
typedef int (*MinRangeRangeFn)(int unit, int type, int weapon);
static MinRangeDistanceFn minRangeGameDistance;
static MinRangeRandomTargetFn minRangeGameRandomTarget;
static MinRangeRangeFn minRangeGameRangeFor;
#ifndef __aarch64__
static MinRangeRangeFn minRangeGameRangeTotal;
#endif

static void minRangeBeforePass(int level) {
    if (level != 2 || !minRanges.squares) return;
    memset(minRanges.squares, 0, (size_t)minRanges.size * sizeof minRanges.squares[0]);
}

static int minRangeOf(int weapon) { return weapon >= 0 && weapon < minRanges.size ? minRanges.squares[weapon] : 0; }

static int setMinRange(int weapon, int squares) {
    int records = tableRecords(TABLE_WEAPON);
    if (weapon < 0 || weapon >= records) return 0;
    if (weapon >= minRanges.size) {
        if (!squares) return 1;
        int *grown = realloc(minRanges.squares, (size_t)records * sizeof *grown);
        if (!grown) return 0;
        memset(grown + minRanges.size, 0, (size_t)(records - minRanges.size) * sizeof *grown);
        minRanges.squares = grown;
        minRanges.size = records;
    }
    minRanges.squares[weapon] = squares;
    return 1;
}

static void minrangeLine(const char *args, int mod, int level) {
    if (level != 2) return;
    const char *p = args;
    char word[16];
    int weapon = G32(RVA_WEAPON_CURRENT), len = readWord(&p, word, sizeof word);
    char *end = NULL;
    long long n = len > 0 && (size_t)len < sizeof word ? strtoll(word, &end, 10) : 0;
    skipSpaces(&p);
    if (weapon < 0 || weapon >= tableRecords(TABLE_WEAPON)) {
        refuseC5mLine(MIN_RANGE_WORD, spellModName(mod), "no_weapon", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    if (!end || end == word || *end || n < INT_MIN || n > INT_MAX || !isLineEnd(p)) {
        refuseC5mLine(MIN_RANGE_WORD, spellModName(mod), "bad_value", "line=%d text=%.40s", G32(RVA_MOD_LINE), args);
        return;
    }
    if (!setMinRange(weapon, (int)n)) {
        refuseC5mLine(MIN_RANGE_WORD, spellModName(mod), "out_of_memory", "line=%d", G32(RVA_MOD_LINE));
        return;
    }
    writeLog("min_range_set", "mod=%s weapon=%d squares=%lld line=%d", spellModName(mod), weapon, n, G32(RVA_MOD_LINE));
}

static int minRangeKeepsOff(int minimum, int distance) {
    return minimum > 1 && distance >= 0 && (long long)distance <= (long long)(minimum - 1) * minimum;
}

static void minRangeTextLine(int weapon) {
    int squares = minRangeOf(weapon);
    if (squares < 2) return;
    char line[48];
    snprintf(line, sizeof line, "Minimum range: %d", squares);
    textButton(0, line);
}

// ---- The search -----------------------------------------------------------------------------------
static int minRangeAimRangeFor(int unit, int type, int weapon) {
    minRangeAim.unit = unit, minRangeAim.weapon = weapon;
    return minRangeGameRangeFor(unit, type, weapon);
}
#ifndef __aarch64__
static int minRangeAimRangeTotal(int unit, int type, int weapon) {
    minRangeAim.unit = unit, minRangeAim.weapon = weapon;
    return minRangeGameRangeTotal(unit, type, weapon);
}
#endif

static int minRangePick(int unit, int trgrank, int range, int aoe, unsigned long long mode, unsigned long long flags) {
    int outer = minRangeActive, minimum = unit >= 0 && unit == minRangeAim.unit ? minRangeOf(minRangeAim.weapon) : 0;
    minRangeActive = minimum > 1 ? minimum : 0;
    int target = minRangeGameRandomTarget(unit, trgrank, range, aoe, mode, flags);
    if (minRangeActive)
        writeLog("min_range_pick", "unit=%d weapon=%d minimum=%d range=%d target=%d distance=%d", unit, minRangeAim.weapon, minimum, range,
                 target, target >= 0 ? minRangeGameDistance(unit, target, NULL) : -1);
    minRangeActive = outer;
    return target;
}

static int minRangeDistance(int unit, int other, int *cheb) {
    int distance = minRangeGameDistance(unit, other, cheb);
    return minRangeKeepsOff(minRangeActive, distance) ? INT_MAX : distance;
}

// ---- The game's side ------------------------------------------------------------------------------
#define MIN_RANGE_CALLS 6

#ifndef __aarch64__
#define MIN_RANGE_STUB_SIZE 0x20
static int installMinRangeCalls(void) {
    unsigned char *stubs = allocNear(gameBase + RVA_TEXT_SECTION);
    if (!stubs) {
        writeLog("hook_skipped", "site=min_range reason=no_near_page");
        return 0;
    }
    makePagesReadExecute(stubs, 0x1000);
    return redirectCall(RVA_RANDOM_TARGET_DISTANCE_CALL, RVA_BATTLE_UNIT_DISTANCE, stubs, (void *)minRangeDistance, "min_range_distance", NULL) +
           redirectCall(RVA_TARGET_SQUARE_PICK_CALL, RVA_BATTLE_RANDOM_TARGET, stubs + MIN_RANGE_STUB_SIZE, (void *)minRangePick,
                        "min_range_pick", NULL) +
           redirectCall(RVA_TARGET_SQUARE_REAR_PICK_CALL, RVA_BATTLE_RANDOM_TARGET, stubs + MIN_RANGE_STUB_SIZE, (void *)minRangePick,
                        "min_range_rear_pick", NULL) +
           redirectCall(RVA_TARGET_USEFUL_PICK_CALL, RVA_BATTLE_RANDOM_TARGET, stubs + MIN_RANGE_STUB_SIZE, (void *)minRangePick,
                        "min_range_useful_pick", NULL) +
           redirectCall(RVA_TARGET_SQUARE_RANGE_CALL, RVA_WEAPON_RANGE_FOR, stubs + 2 * MIN_RANGE_STUB_SIZE, (void *)minRangeAimRangeFor,
                        "min_range_aim_range", NULL) +
           redirectCall(RVA_TARGET_USEFUL_RANGE_CALL, RVA_UNIT_WEAPON_RANGE_TOTAL, stubs + 3 * MIN_RANGE_STUB_SIZE,
                        (void *)minRangeAimRangeTotal, "min_range_useful_range", NULL);
}
#else
static int pointMinRangeCall(unsigned int callRva, unsigned int targetRva, unsigned char *trampoline, const char *name) {
    if (!trampoline) {
        writeLog("hook_skipped", "site=%s reason=no_padding", name);
        return 0;
    }
    if (blTarget(gameBase + callRva) != gameBase + targetRva) {
        writeLog("hook_skipped", "site=%s reason=not_the_expected_call va=0x%llx", name, callRva + 0x100000000ULL);
        return 0;
    }
    uint32_t word = blTo(gameBase + callRva, trampoline);
    if (writeGameCode(gameBase + callRva, &word, 4)) return 1;
    writeLog("hook_skipped", "site=%s reason=code_unwritable", name);
    return 0;
}

static int installMinRangeCalls(void) {
    unsigned char *distance = newTrampoline((void *)minRangeDistance), *pick = newTrampoline((void *)minRangePick),
                  *aim = newTrampoline((void *)minRangeAimRangeFor);
    return pointMinRangeCall(RVA_RANDOM_TARGET_DISTANCE_CALL, RVA_BATTLE_UNIT_DISTANCE, distance, "min_range_distance") +
           pointMinRangeCall(RVA_TARGET_SQUARE_PICK_CALL, RVA_BATTLE_RANDOM_TARGET, pick, "min_range_pick") +
           pointMinRangeCall(RVA_TARGET_SQUARE_REAR_PICK_CALL, RVA_BATTLE_RANDOM_TARGET, pick, "min_range_rear_pick") +
           pointMinRangeCall(RVA_TARGET_USEFUL_PICK_CALL, RVA_BATTLE_RANDOM_TARGET, pick, "min_range_useful_pick") +
           pointMinRangeCall(RVA_TARGET_SQUARE_RANGE_CALL, RVA_WEAPON_RANGE_FOR, aim, "min_range_aim_range") +
           pointMinRangeCall(RVA_TARGET_USEFUL_RANGE_CALL, RVA_WEAPON_RANGE_FOR, aim, "min_range_useful_range");
}
#endif

static int gameMinRangeDistance(int unit, int other, int *cheb) { return GAME_FN(MinRangeDistanceFn, RVA_BATTLE_UNIT_DISTANCE)(unit, other, cheb); }
static int gameMinRangeRandomTarget(int unit, int trgrank, int range, int aoe, unsigned long long mode, unsigned long long flags) {
    return GAME_FN(MinRangeRandomTargetFn, RVA_BATTLE_RANDOM_TARGET)(unit, trgrank, range, aoe, mode, flags);
}
static int gameMinRangeRangeFor(int unit, int type, int weapon) { return GAME_FN(MinRangeRangeFn, RVA_WEAPON_RANGE_FOR)(unit, type, weapon); }
#ifndef __aarch64__
static int gameMinRangeRangeTotal(int unit, int type, int weapon) {
    return GAME_FN(MinRangeRangeFn, RVA_UNIT_WEAPON_RANGE_TOTAL)(unit, type, weapon);
}
#endif

static void minRangeInit(void) {
    minRangeGameDistance = gameMinRangeDistance;
    minRangeGameRandomTarget = gameMinRangeRandomTarget;
    minRangeGameRangeFor = gameMinRangeRangeFor;
#ifndef __aarch64__
    minRangeGameRangeTotal = gameMinRangeRangeTotal;
#endif
    int words = apiAddModCommand("minrange", minrangeLine);
    int calls = installMinRangeCalls();
    writeResultLog(words == 1 && calls == MIN_RANGE_CALLS, "min_range_installed", "words=%d of 1 calls=%d of %d", words, calls, MIN_RANGE_CALLS);
}
