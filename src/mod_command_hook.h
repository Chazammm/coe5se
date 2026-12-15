#pragma once

#define GAME_WORD_SLOTS 2048
_Static_assert(sizeof GAME_C5M_WORDS / sizeof GAME_C5M_WORDS[0] * 2 <= GAME_WORD_SLOTS, "GAME_WORD_SLOTS is too small");
static short gameWordSlots[GAME_WORD_SLOTS];

static unsigned int gameWordHash(const char *lower) {
    unsigned int h = 2166136261u;
    for (; *lower; lower++) h = (h ^ (unsigned char)*lower) * 16777619u;
    return h;
}

static int isGameWord(const char *word) {
    static int built;
    if (!built) {
        for (size_t i = 0; i < sizeof GAME_C5M_WORDS / sizeof GAME_C5M_WORDS[0]; i++) {
            unsigned int h = gameWordHash(GAME_C5M_WORDS[i]) & (GAME_WORD_SLOTS - 1);
            while (gameWordSlots[h]) h = (h + 1) & (GAME_WORD_SLOTS - 1);
            gameWordSlots[h] = (short)(i + 1);
        }
        built = 1;
    }
    char lower[64];
    size_t n = strlen(word);
    if (n >= sizeof lower) return isGameC5mWord(word);
    for (size_t i = 0; i <= n; i++) lower[i] = word[i] >= 'A' && word[i] <= 'Z' ? (char)(word[i] - 'A' + 'a') : word[i];
    for (unsigned int h = gameWordHash(lower) & (GAME_WORD_SLOTS - 1); gameWordSlots[h]; h = (h + 1) & (GAME_WORD_SLOTS - 1))
        if (!strcmp(GAME_C5M_WORDS[gameWordSlots[h] - 1], lower)) return 1;
    return 0;
}

static void noteMonsterMade(int mod);
static int modCommandMod = -1, modCommandLevel = -1;
static void runModCommandLineBody(const char *line, int mod, int level) {
    modCommandMod = mod;
    modCommandLevel = level;
    if (mod >= 0 && mod <= G32(RVA_MOD_LAST_INDEX)) noteModLine(modName(mod), level);
    size_t len = strcspn(line, " \t");
    if (featureOn(FEATURE_RITUAL_EXPANSION) && refusedRitualLine(line, len, mod, level)) return;
    if (featureOn(FEATURE_TABLE_MOVES) && refusedTableLine(line, len, mod, level)) return;
    if (featureOn(FEATURE_SPELL_WORDS) && spellLineHook(line, len, mod, level)) return;
    if (featureOn(FEATURE_MONSTER_FLAGS) && itemSpellPathLine(line, len, mod, level)) return;
    if (featureOn(FEATURE_SPELL_PATH_WORDS)) line = spellPathLineHook(line, len, mod, level);
    if (!line) return;
    line = offsetNameLineHook(line, len, mod, level);
    if (!line) return;
    if (featureOn(FEATURE_GROWTH)) line = growthLineHook(line, len, mod, level);
    if (!line) return;
    if (featureOn(FEATURE_NAME_LISTS)) line = nameListLineHook(line, len, mod, level);
    if (!line) return;
    line = classNameLineHook(line, len, mod, level);
    len = strcspn(line, " \t");
    if (featureOn(FEATURE_PLANE_WORDS)) line = planeWordLineHook(line, len, mod, level);
    if (!line) return;
    len = strcspn(line, " \t");
    if (featureOn(FEATURE_FACTION_WORDS)) line = factionWordLineHook(line, len, mod, level);
    if (featureOn(FEATURE_FACTION_WORDS)) line = factionNameLineHook(line, len, mod, level);
    if (!line) return;
    len = strcspn(line, " \t");
    if (featureOn(FEATURE_TERRAIN_LOOKS)) line = terrainLooksLineHook(line, len, mod, level);
    if (!line) return;
    if (featureOn(FEATURE_TERRAIN_LOOKS)) line = spritePackLineHook(line, len, mod, level);
    if (!line) return;
    if (!line) return;
    if (featureOn(FEATURE_BATTLE_MAPS)) line = battleMapLineHook(line, len, mod, level);
    if (!line) return;
    if (featureOn(FEATURE_CORPSE_KINDS)) line = corpseWordLineHook(line, len, mod, level);
    if (!line) return;
    if (featureOn(FEATURE_CORPSE_KINDS)) line = killWordLineHook(line, len, mod, level);
    if (!line) return;
    if (featureOn(FEATURE_CUSTOM_AFFLICTIONS)) line = afflictionWordLineHook(line, len, mod, level);
    if (!line) return;
    if (featureOn(FEATURE_BLESS_POOLS)) line = blessPoolLineHook(line, len, mod, level);
    if (!line) return;
    len = strcspn(line, " \t");
    if (featureOn(FEATURE_MOD_SETTINGS) && settingLineHook(line, len, mod, level)) return;
    if (featureOn(FEATURE_MONSTER_FLAGS) && flagOffLineHook(line, len, mod, level)) return;
    if (featureOn(FEATURE_MONSTER_FLAGS)) moveWordsClearLineHook(line, len, level);
    if (featureOn(FEATURE_MONSTER_FLAGS) && moveWordLineHook(line, len, mod, level)) return;
    if (featureOn(FEATURE_MONSTER_FLAGS) && itemWordLineHook(line, len, mod, level)) return;
    if (featureOn(FEATURE_WEAPON_TRAITS)) weaponTraitLineHook(line, len, level);
    if (featureOn(FEATURE_BATTLE_TOKENS)) battleTokenLineHook(line, len, level);
    if (featureOn(FEATURE_NO_EXPLODE)) noExplodeLineHook(line, len, mod, level);
    clearspecLineHook(line, level);
    if (terrainRecruitLineHook(line, len, mod, level)) return;
    if (recFlagLineHook(line, len, mod, level)) return;
    recBonusLineHook(line, len, mod, level);
    if (featureOn(FEATURE_AI_CLASS)) aiClassLineHook(line, len, mod, level);
    for (int i = 0; i < modCommandCount; i++) {
        if (strlen(modCommands[i].name) != len || strncmp(modCommands[i].name, line, len)) continue;
        const char *args = line + len;
        while (*args == ' ' || *args == '\t') args++;
        if (modCommands[i].lua >= 0) runLuaModCommand(modCommands[i].lua, args, mod, level);
        else if (!isNetworkGame() || runsInNetworkGames((void *)modCommands[i].handler))
            modCommands[i].handler(args, mod, level);
        return;
    }
    char word[64];
    snprintf(word, sizeof word, "%.*s", (int)(len < sizeof word ? len : sizeof word - 1), line);
    if (word[0] && !isGameWord(word)) {
        const char *waits = modHasUnloadedPlugin(mod) || anyEnabledModWaitsForItsPlugin() ? "plugin_not_loaded_yet"
                          : modWaitsForCommandsFile(mod) || anyEnabledModWaitsForCommandsFile() ? "commands_file_not_loaded_yet"
                          : NULL;
        if (waits) {
            writeLog("mod_command_deferred", "word=%s mod=%d level=%d reason=%s", word, mod, level, waits);
            return;
        }
        if (previewSkipsUnknownWords()) {
            previewNoteSkippedWord(word, mod, level);
            return;
        }
    }
    int copySource = copystatsCarrySource(line, level);
    int copyItemSource = copystatsItemCarrySource(line, level), copyRitualSource = copyritualCarrySource(line, level);
    nextModCommand(line, mod, level);
    if (copySource >= 0) carryCopiedMonsterWords(copySource, mod);
    if (copyItemSource >= 0) carryCopiedItemWords(copyItemSource, mod);
    if (copyRitualSource >= 0) carryCopiedRitualWords(copyRitualSource, mod);
    if (len == sizeof "newmonster" - 1 && !strncmp(line, "newmonster", len)) noteMonsterMade(mod);
}

static const char *alterContentCommandLine(const char *line, int mod, int level, char **altered);
static void alterCommandAfterLine(const char *line, int mod, int level);
static void runModCommandLine(const char *line, int mod, int level) {
    char *altered = NULL;
    line = alterContentCommandLine(line, mod, level, &altered);
    if (line) {
        void *token = beginContentOriginLine(line, mod, level);
        runModCommandLineBody(line, mod, level);
        endContentOriginLine(token);
        alterCommandAfterLine(line, mod, level);
    }
    free(altered);
}

// @platform-split preview_world: Windows only for now; on Mac coe5.setPreviewLineEdits doesn't exist, so nothing is ever armed
static void modCommandHook(const char *line, int mod, int level) {
    if (!previewEditsArmed(level)) {
        runModCommandLine(line, mod, level);
        return;
    }
    int off = 0, adds[PREVIEW_EDIT_ADDS_MAX], addCount = 0;
    const char *runs = previewEditAtPass(line, mod, &off, adds, &addCount);
    if (!off) runModCommandLine(runs, mod, level);
    for (int i = 0; i < addCount; i++) previewRunAddedLine(adds[i], mod, level);
}

static void declinedModCommandHook(const char *line, int mod, int level) {
    char word[64];
    size_t len = strcspn(line, " \t");
    snprintf(word, sizeof word, "%.*s", (int)(len < sizeof word ? len : sizeof word - 1), line);
    int pathName = declinedSpellPathLine(word, mod, level);
    int blockLine = declinedSpellLine(word, mod, level) | declinedPlaneLine(line, len, mod, level) | declinedTerrainLooksLine(line, len, mod, level) |
                    declinedBattleMapLine(line, len, mod, level) | declinedSpritePackLine(line, len, mod, level) | declinedAfflictionLine(line, len, mod, level);
    if (word[0] && (!isGameWord(word) || pathName || blockLine || declinedOffsetNameLine(line, len, level) || declinedNameListLine(line, len, level) || declinedFlagOffLine(line) || declinedItemWordLine(line, len, mod, level) || declinedTerrainRecruitLine(line, len, mod, level) || declinedBlessPoolLine(line, len) || declinedFactionNameLine(line, len))) {
        writeLog("mod_command_skipped", "word=%s mod=%d level=%d reason=plugins_declined", word, mod, level);
        return;
    }
    nextModCommand(line, mod, level);
}

static const char *modCommandNameProblem(const char *name) {
    if (!name || !name[0]) return "no_name";
    if (strlen(name) >= sizeof modCommands[0].name || strcspn(name, " \t") != strlen(name)) return "bad_name";
    for (int i = 0; i < modCommandCount; i++)
        if (!strcmp(modCommands[i].name, name)) return "duplicate";
    if (isGameWord(name)) return "game_command";
    if (!nextModCommand) return "site_unavailable";
    return NULL;
}

static int addModCommandEntry(const char *name, ModCommandHandler handler, int lua) {
    if (!growList((void **)&modCommands, &modCommandCapacity, modCommandCount + 1, sizeof modCommands[0])) return 0;
    snprintf(modCommands[modCommandCount].name, sizeof modCommands[0].name, "%s", name);
    modCommands[modCommandCount].handler = handler;
    modCommands[modCommandCount++].lua = lua;
    writeLog("mod_command_added", "name=%s", name);
    return 1;
}

static int apiAddModCommand(const char *name, ModCommandHandler handler) {
    const char *problem = modCommandNameProblem(name);
    if (problem && (!strcmp(problem, "no_name") || !strcmp(problem, "bad_name")))
        return REFUSE_API(0, "addModCommand", problem, "name=%s", name ? name : "");
    if (!handler) return REFUSE_API(0, "addModCommand", "no_callback", "name=%s", name);
    if (problem) return REFUSE_API(0, "addModCommand", problem, "name=%s", name);
    if (!addModCommandEntry(name, handler, -1)) return REFUSE_API(0, "addModCommand", "out_of_memory", "name=%s", name);
    return 1;
}

static void needsCoe5seLine(const char *args, int mod, int level) {
    (void)args; (void)mod; (void)level;
}

static void needsCoe5seInit(void) {
    int ok = apiAddModCommand("needs_script_extender", needsCoe5seLine);
    ok &= apiAddModCommand("needs_coe5se", needsCoe5seLine);
    ok &= apiAddModCommand("needs_glu32.dll_and_CoE5SE_enabled_at_launch", needsCoe5seLine);
    writeResultLog(ok, "needs_coe5se_word_installed", "ok=%d", ok);
}
