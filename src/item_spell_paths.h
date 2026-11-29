// ---- newspell1 to newspell3 with a path, on an item -------------------------------------------------------------
#pragma once

#define ITEM_SPELL_LEVELS 3

static short (*itemSpellPaths)[ITEM_SPELL_LEVELS];
static int itemSpellPathsSize;
static int itemSpellPathHooks;

static int itemSpellPath(int item, int level) {
    if (item < 0 || item >= itemSpellPathsSize || level < 1 || level > ITEM_SPELL_LEVELS) return 0;
    return itemSpellPaths[item][level - 1];
}

static int growItemSpellPaths(void) {
    int records = tableRecords(TABLE_ITEM);
    if (itemSpellPathsSize >= records) return 1;
    short (*grown)[ITEM_SPELL_LEVELS] = realloc(itemSpellPaths, (size_t)records * sizeof *grown);
    if (!grown) return 0;
    memset(grown + itemSpellPathsSize, 0, (size_t)(records - itemSpellPathsSize) * sizeof *grown);
    itemSpellPaths = grown;
    itemSpellPathsSize = records;
    return 1;
}

static int setItemSpellPath(int item, int level, int path) {
    if (!path && item >= itemSpellPathsSize) return 1;
    if (item < 0 || level < 1 || level > ITEM_SPELL_LEVELS || !growItemSpellPaths() || item >= itemSpellPathsSize) return 0;
    itemSpellPaths[item][level - 1] = (short)path;
    return 1;
}

static void itemSpellPathsBeforePass(int level) {
    if (level == 2 && itemSpellPaths) memset(itemSpellPaths, 0, (size_t)itemSpellPathsSize * sizeof *itemSpellPaths);
}

static void itemSpellPathsCopy(int source, int target) {
    for (int level = 1; level <= ITEM_SPELL_LEVELS; level++)
        setItemSpellPath(target, level, itemSpellPath(source, level));
}

static void itemSpellPathsClear(int item) {
    if (item >= 0 && item < itemSpellPathsSize) memset(itemSpellPaths[item], 0, sizeof itemSpellPaths[item]);
}

// ---- Using the item -------------------------------------------------------------------------------------------
static int gameFirstSpellPath(int unit) { return GAME_FN(int (*)(int), RVA_UNIT_FIRST_SPELL_PATH)(unit); }
static int (*itemSpellFirstPath)(int unit) = gameFirstSpellPath;

static int itemScrollPath(int unit, int item, int level) {
    int path = itemSpellFirstPath(unit), named = itemSpellPath(item, level);
    if (path < 0 || !named) return path;
    writeLog("item_spell_path_used", "unit=%d item=%d level=%d path=%d holder_path=%d", unit, item, level, named, path);
    return named;
}

#ifndef __APPLE__
static uintptr_t *itemSpellPathRsp;
static int itemUseFrameItem(void) { return *(const int *)(*itemSpellPathRsp + 8 + FRAME_ITEM_USE_ITEM); }
static int itemScrollPathLevel1(int unit) { return itemScrollPath(unit, itemUseFrameItem(), 1); }
static int itemScrollPathLevel2(int unit) { return itemScrollPath(unit, itemUseFrameItem(), 2); }
static int itemScrollPathLevel3(int unit) { return itemScrollPath(unit, itemUseFrameItem(), 3); }
#define ITEM_SPELL_PATH_STUB 0x20

static int putItemSpellPathHooks(void) {
    unsigned char *page = allocNear(gameBase + RVA_ITEM_USE), *data = page ? allocNear(page) : NULL;
    if (!data) {
        writeLog("hook_skipped", "site=item_spell_path reason=no_near_page");
        return 0;
    }
    makePagesReadExecute(page, 0x1000);
    itemSpellPathRsp = (uintptr_t *)data;
    static const unsigned int CALLS[ITEM_SPELL_LEVELS] = {RVA_ITEM_USE_SPELL_PATH_CALL, RVA_ITEM_USE_SPELL_PATH_CALL_2,
                                                           RVA_ITEM_USE_SPELL_PATH_CALL_3};
    void *const hooks[ITEM_SPELL_LEVELS] = {(void *)itemScrollPathLevel1, (void *)itemScrollPathLevel2, (void *)itemScrollPathLevel3};
    int ok = 0;
    for (int i = 0; i < ITEM_SPELL_LEVELS; i++)
        ok += redirectCall(CALLS[i], RVA_UNIT_FIRST_SPELL_PATH, page + i * ITEM_SPELL_PATH_STUB, hooks[i], "item_spell_path",
                           itemSpellPathRsp);
    return ok;
}
#else
static StepHook itemSpellPathStepsMac[ITEM_SPELL_LEVELS];

static void itemSpellPathStepMac(StepContext *ctx, const StepHook *hook) {
    int level = (int)(hook - itemSpellPathStepsMac) + 1;
    ctx->x[0] = (uint32_t)itemScrollPath((int)(uint32_t)ctx->x[0], (int)(uint32_t)ctx->x[23], level);
}

static int putItemSpellPathHooks(void) {
    static const unsigned int CALLS[ITEM_SPELL_LEVELS] = {RVA_ITEM_USE_SPELL_PATH_CALL, RVA_ITEM_USE_SPELL_PATH_CALL_2,
                                                           RVA_ITEM_USE_SPELL_PATH_CALL_3};
    int ok = 0;
    for (int i = 0; i < ITEM_SPELL_LEVELS; i++) {
        if ((void *)blTarget(gameBase + CALLS[i]) != (void *)GAME_PTR(RVA_UNIT_FIRST_SPELL_PATH)) {
            writeLog("site_skipped", "site=item_spell_path reason=not_the_expected_code address=%p", (void *)(gameBase + CALLS[i]));
            continue;
        }
        itemSpellPathStepsMac[i].handler = itemSpellPathStepMac;
        ok += putStepHookMac(CALLS[i], &itemSpellPathStepsMac[i], "item_spell_path", 1);
    }
    return ok;
}
#endif

// @platform-split item_spell_path: Windows redirects the three calls through near stubs that keep rsp, Mac puts step hooks in their place
static int installItemSpellPathHooks(void) {
    if (itemSpellPathHooks) return itemSpellPathHooks > 0;
    int ok = gameCodeMatches ? putItemSpellPathHooks() : 0;
    itemSpellPathHooks = ok == ITEM_SPELL_LEVELS ? 1 : -1;
    writeInstallLogFields("item_spell_path_hooks_installed", ok, ITEM_SPELL_LEVELS, "known_build=%d", gameCodeMatches);
    return itemSpellPathHooks > 0;
}

// ---- The line -------------------------------------------------------------------------------------------------
static int itemSpellPathLine(const char *line, size_t len, int mod, int level) {
    int word = level == 2 ? itemBlockWord(line, len) : 0;
    if (word < ITEM_WORD_NEWSPELL1 || word > ITEM_WORD_NEWSPELL3 || !strchr(line + len, '"')) return 0;
    int item = G32(RVA_ITEM_CURRENT);
    if (G32(RVA_MONSTER_CURRENT) >= 0 || item < 0 || item >= tableRecords(TABLE_ITEM)) return 0;
    const char *wordName = itemBlockWords[word - 1], *p = line + len;
    int spellLevel = word - ITEM_WORD_NEWSPELL1 + 1;
    long long count = 1;
    skipSpaces(&p);
    if (*p != '"' && !readSpellNumber(&p, &count)) {
        refuseC5mLine(wordName, spellModName(mod), "bad_value", "line=%d item=%d text=%.40s", G32(RVA_MOD_LINE), item, line + len);
        noteSpellProblem(mod, G32(RVA_MOD_LINE), "%s needs a number of spells, then a path's name", wordName);
        return 1;
    }
    char name[SPELL_PATH_NAME_MAX + 2] = "";
    int nameLen = readSpellQuoted(&p, name, sizeof name);
    int path = nameLen > 0 && nameLen <= SPELL_PATH_NAME_MAX ? spellPathByName(name) : -1;
    if (path < 0) {
        refuseC5mLine(wordName, spellModName(mod), "unknown_path", "line=%d item=%d text=%.60s", G32(RVA_MOD_LINE), item, line + len);
        noteSpellProblem(mod, G32(RVA_MOD_LINE), "%s: no magic path named '%.40s'", wordName, name);
        return 1;
    }
    if (count && !installItemSpellPathHooks()) {
        refuseC5mLine(wordName, spellModName(mod), "hooks_failed", "line=%d item=%d", G32(RVA_MOD_LINE), item);
        return 1;
    }
    unsigned char *record = tableAddress(TABLE_ITEM) + (size_t)item * ITEM_SIZE;
    int value = count > INT_MAX ? INT_MAX : count < INT_MIN ? INT_MIN : (int)count;
    if (!setAbilityPair((int *)(record + ITEM_ABILITIES), ITEM_ABILITY_PAIRS, ITEM_ABILITY_NEW_SPELL1 + spellLevel - 1, value, 0)) {
        refuseC5mLine(wordName, spellModName(mod), "too_many_abilities", "line=%d item=%.48s max=%d", G32(RVA_MOD_LINE),
                      (const char *)record, ITEM_ABILITY_PAIRS);
        return 1;
    }
    if (!setItemSpellPath(item, spellLevel, value ? path : 0)) {
        refuseC5mLine(wordName, spellModName(mod), "out_of_memory", "line=%d item=%d", G32(RVA_MOD_LINE), item);
        return 1;
    }
    writeLog("item_word_added", "word=%s value=%d path=%d item=%d mod=%d", wordName, value, path, item, mod);
    return 1;
}
