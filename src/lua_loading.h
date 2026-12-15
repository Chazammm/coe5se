#pragma once

static int lTestFieldLoadoutState(lua_State *L);
static int lSetTestFieldConfiguration(lua_State *L);

#ifdef COE5SE_EXTRA_LUA_HEADER
#include COE5SE_EXTRA_LUA_HEADER
#else
#define COE5SE_EXTRA_LUA_FUNCTIONS
#endif

#ifndef __APPLE__
static int lTestFieldEnvironmentInfo(lua_State *L);
static int lTestFieldEnvironmentState(lua_State *L);
static int lTestFieldTerrainInfo(lua_State *L);
static int lTestFieldWaterState(lua_State *L);
static int lSetTestFieldDeployment(lua_State *L);
static int lTestFieldInitialDeployment(lua_State *L);
static int lSetTestFieldMultipleUnique(lua_State *L);
#endif

static const luaL_Reg LUA_COE5[] = {
    {"testBattle", lTestBattle}, {"openTestField", lOpenTestField}, {"testFieldTerrains", lTestFieldTerrains},
    {"removeTestFieldUnit", lRemoveTestFieldUnit}, {"testFieldEditorCapabilities", lTestFieldEditorCapabilities},
    {"testFieldState", lTestFieldState}, {"testFieldUnitState", lTestFieldUnitState}, {"testFieldPointerButtons", lTestFieldPointerButtons},
    {"testFieldSpellState", lTestFieldSpellState}, {"memorizeTestFieldSpell", lMemorizeTestFieldSpell}, {"testFieldLifecycle", lTestFieldLifecycle},
    {"testFieldFootprint", lTestFieldFootprint}, {"testFieldPlacementPreflight", lTestFieldPlacementPreflight},
    {"inspectTestFieldUnit", lInspectTestFieldUnit}, {"inspectTestFieldItem", lInspectTestFieldItem}, {"testFieldFinalState", lTestFieldFinalState},
    {"inspectTestFieldFinalUnit", lInspectTestFieldFinalUnit}, {"setTestFieldTextFocus", lSetTestFieldTextFocus},
    {"takeTestFieldTextEvents", lTakeTestFieldTextEvents}, {"battleView", lBattleView}, {"battleScreenToCell", lBattleScreenToCell},
    {"battleCellToScreen", lBattleCellToScreen}, {"testFieldLoadout", lTestFieldLoadoutState},
    {"setTestFieldLoadout", lSetTestFieldConfiguration}, {"loadedContentOrigin", lLoadedContentOrigin},
#ifndef __APPLE__
    {"showTestFieldReport", lShowTestFieldReport},
    {"testFieldEnvironmentInfo", lTestFieldEnvironmentInfo}, {"testFieldEnvironmentState", lTestFieldEnvironmentState},
    {"testFieldTerrainInfo", lTestFieldTerrainInfo},
    {"testFieldWaterState", lTestFieldWaterState},
    {"testFieldSceneryTypes", lTestFieldSceneryTypes}, {"testFieldSceneryState", lTestFieldSceneryState},
    {"addTestFieldScenery", lAddTestFieldScenery}, {"moveTestFieldScenery", lMoveTestFieldScenery},
    {"removeTestFieldScenery", lRemoveTestFieldScenery},
    {"inspectTestFieldFeature", lInspectTestFieldFeature},
    {"setTestFieldDeployment", lSetTestFieldDeployment}, {"testFieldInitialDeployment", lTestFieldInitialDeployment},
    {"setTestFieldMultipleUnique", lSetTestFieldMultipleUnique},
    {"testFieldUnitName", lTestFieldUnitName}, {"setTestFieldUnitName", lSetTestFieldUnitName},
    {"testFieldUnitCondition", lTestFieldActorState}, {"setTestFieldUnitCondition", lSetTestFieldActorState},
    {"testFieldLogState", lTestFieldLogState}, {"setTestFieldLogVisible", lSetTestFieldLogVisible},
    {"inspectTestFieldMonster", lInspectTestFieldMonster},
    {"testFieldPointerWheel", lTestFieldPointerWheel}, {"testFieldZoom", lTestFieldZoom}, {"setTestFieldZoom", lSetTestFieldZoom},
    {"testFieldViewport", lTestFieldViewport}, {"setTestFieldViewport", lSetTestFieldViewport},
    {"fitTestFieldViewport", lFitTestFieldViewport}, {"panTestFieldViewport", lPanTestFieldViewport},
    {"requestTestFieldBattleCenter", lRequestTestFieldBattleCenter}, {"testFieldBattleCenterState", lTestFieldBattleCenterState},
    {"startPreviewWorld", lStartPreviewWorld}, {"endPreviewWorld", lEndPreviewWorld},
    {"previewWorldActive", lPreviewWorldActive}, {"declaredPlanes", lDeclaredPlanes},
    {"setPreviewDocks", lSetPreviewDocks}, {"setPreviewHoverText", lSetPreviewHoverText},
    {"setPreviewKeyField", lSetPreviewKeyField}, {"takePreviewFieldKeys", lTakePreviewFieldKeys},
    {"previewLineResults", lPreviewLineResults}, {"previewArmySource", lPreviewArmySource}, {"previewSquareSource", lPreviewSquareSource},
    {"previewEventResults", lPreviewEventResults}, {"previewScriptResults", lPreviewScriptResults},
    {"setPreviewLineEdits", lSetPreviewLineEdits}, {"previewLineIndex", lPreviewLineIndex},
#endif
    {"log", lLog}, {"addMainMenuButton", lAddMainMenuButton}, {"addGameMenuLine", lAddGameMenuLine},
    {"turn", lTurn}, {"sendMessage", lSendMessage}, {"showMessageBox", lShowMessageBox}, {"get", lGet}, {"set", lSet}, {"wrap", lWrap},
    {"observe", lObserve}, {"setSetupAutomated", lSetSetupAutomated}, {"setupAutomated", lSetupAutomated},
    {"setting", lSetting}, {"translate", lTranslate}, {"restartGame", lRestartGame}, {"loadGame", lLoadGame}, {"restartPhase", lRestartPhase},
    {"hideMainMenuButton", lHideMainMenuButton}, {"addScreen", lAddScreen}, {"rebindKey", lRebindKey},
    {"addActionKey", lAddActionKey}, {"actionKey", lActionKey}, {"findMonster", lFindMonster},
    {"dataFolder", lDataFolder}, {"readIni", lReadIni}, {"writeIni", lWriteIni}, {"listIni", lListIni},
    {"deleteIni", lDeleteIni}, {"copyText", lCopyText}, {"drawTestField", lDrawTestField}, {"fireTestField", lFireTestField}, {"fightTestField", lFightTestField}, {"closeTestField", lCloseTestField}, {"addTestFieldUnits", lAddTestFieldUnits}, {"moveTestFieldUnit", lMoveTestFieldUnit}, {"stopTestFight", lStopTestFight}, {"spellInfo", lSpellInfo}, {"lookName", lLookName}, {"saveNewMod", lSaveNewMod}, {"spawnUnit", lSpawnUnit}, {"spawnCommander", lSpawnCommander}, {"promoteUnit", lPromoteUnit}, {"renameCommander", lRenameCommander}, {"newUnits", lNewUnits},
    {"monsterVariant", lMonsterVariant}, {"portalExits", lPortalExits}, {"onPortalCrossing", lOnPortalCrossing}, {"squareUnits", lSquareUnits}, {"revealMap", lRevealMap}, {"modEvents", lModEvents}, {"runModEvent", lRunModEvent}, {"centerMap", lCenterMap}, {"viewArmy", lViewArmy}, {"armies", lArmies}, {"route", lRoute},
    {"scrapRitualPlan", lScrapRitualPlan}, {"planRitual", lPlanRitual}, {"aiRitualBad", lAiRitualBad}, {"aiRitualShouldWait", lAiRitualBadTime}, {"aiItemValue", lAiItemValue}, {"aiItemUseRating", lAiItemUseRating}, {"aiRandomEnemy", lAiRandomEnemy}, {"terrainMatch", lTerrainMatch},
    {"releaseFollower", lReleaseFollower}, {"transferFollower", lTransferFollower},
    {"shopOffers", lShopOffers}, {"classRecruits", lClassRecruits}, {"recruitSquares", lRecruitSquares},
    {"builtinOffers", lBuiltinOffers}, {"builtinOfferChance", lBuiltinOfferChance}, {"replaceBuiltinOffer", lReplaceBuiltinOffer},
    {"addShopOffer", lAddShopOffer}, {"guildCount", lGuildCount},
    {"aiBuyOffer", lAiBuyOffer}, {"aiActions", lAiActions}, {"runAiTurn", lRunAiTurn}, {"recruitScreen", lRecruitScreen}, {"showSight", lShowSight}, {"restoreSight", lRestoreSight}, {"reportBattlesTo", lReportBattlesTo}, {"changedBy", lChangedBy}, {"addMapEditorLine", lAddMapEditorLine}, {"mapView", lMapView},
    {"addCommanderLine", lAddCommanderLine}, {"addTraitLine", lAddTraitLine}, {"teleportCommander", lTeleportCommander}, {"mayEnterSquare", lMayEnterSquare},
    {"keepTraceLines", lKeepTraceLines}, {"addPlane", lAddPlane}, {"setPlaneShape", lSetPlaneShape}, {"planeIndex", lPlaneIndex}, {"factionPlayer", lFactionSlot}, {"addFaction", lAddFaction},
    {"setPlaneTint", lSetPlaneTint}, {"clearPlaneTint", lClearPlaneTint}, {"setTerrainLooks", lSetTerrainLooks}, {"setSpritePack", lSetSpritePack}, {"setTerrainScatter", lSetTerrainScatter}, {"setTerrainForest", lSetTerrainForest},
    {"setRandomEventsOff", lSetRandomEventsOff}, {"randomEventsOff", lRandomEventsOff}, {"gameEvents", lGameEvents}, {"queueGameEvent", lQueueGameEvent},
    {"addBattleMap", lAddBattleMap}, {"setBattleScatter", lSetBattleScatter}, {"addTransport", lAddTransport},
    {"giveRandomBlessing", lBolsterBlessing}, {"giveAffliction", lGiveAffliction}, {"cureAffliction", lCureAffliction}, {"hasAffliction", lHasAffliction},
    {"unitAfflictions", lUnitAfflictions}, {"afflictedUnits", lAfflictedUnits}, {"afflictionTurn", lAfflictionTurn},
    {"afflictionValue", lAfflictionValue}, {"setAfflictionTurn", lSetAfflictionTurn}, {"setAfflictionValue", lSetAfflictionValue},
    {"afflictionEffect", lAfflictionEffect}, {"afflictionCardLine", lAfflictionCardLine},
    {"addModCommand", lAddModCommand}, {"alterCommand", lAlterCommand}, {"alterEventTrigger", lAlterEventTrigger}, {"alterEventAction", lAlterEventAction}, {"alterCommandAfter", lAlterCommandAfter}, {"chooseLocation", lChooseLocation}, {"battleBanishUnit", lBattleBanishUnit}, {"battleSummon", lBattleSummon}, {"netRole", lNetRole}, {"localPlayer", lLocalPlayer}, LUA_GAME_CALLS(GAME_CALL_REG) COE5SE_EXTRA_LUA_FUNCTIONS {NULL, NULL},
};

static const struct { const char *name, *now; } LUA_CALL_FIRST_NAMES[] = {
    {"unitFlightKind", "unitFlightType"},
    {"squareSideStrength", "squareSideBattleStrength"},
    {"spellPathWeight", "magicPathWeight"},
    {"unitFirstSpellPath", "unitFirstMagicPath"},
    {"aiUpdateStrengthMemory", "aiUpdateBattleStrengthMemory"},
    {"damageUnitPlain", "subtractUnitHp"},
    {"commanderTheName", "commanderFullName"},
    {"unitRemoveItem", "takeItemNumber"},
    {"slotBlessingOf", "playerBlessingValue"},
    {"squareEffectiveTemp", "squareEffectiveTemperature"},
    {"loneHumanNow", "soleHumanPlayer"},
    {"soleHumanSlot", "soleHumanPlayer"},
    {"factionSlot", "factionPlayer"},
    {"countSlotsWithController", "countPlayersWithController"},
    {"changeLoyalty", "unitsTurnToHades"},
    {"useSpecialSite", "useSpecialLocation"},
    {"battleKillerMove", "battleFindStepToEnemy"},
    {"aiRitualBadTime", "aiRitualShouldWait"},
    {"priestFreespawn", "voiceOfElFreeUnits"},
    {"unitAddXp", "addUnitXp"},
    {"unitRemoveTempAbility", "removeUnitTempAbility"},
    {"armyBurnValue", "armyBurnForest"},
    {"memorizedSlot", "findMemorizedSpell"},
    {"bolsterBlessing", "giveRandomBlessing"},
    {"unitMagicResistance", "unitMr"},
    {"wetNeighbours", "wetNeighbors"},
    {"groundFromNeighbours", "groundFromNeighbors"},
    {"testFieldLoadoutState", "testFieldLoadout"},
    {"setTestFieldConfiguration", "setTestFieldLoadout"},
    {"testFieldActorState", "testFieldUnitCondition"},
    {"setTestFieldActorState", "setTestFieldUnitCondition"},
    {"addAffliction", "giveAffliction"},
    {"removeAffliction", "cureAffliction"},
    {"gen.refuseSmallPlane", "gen.planeIsBigEnough"},
    {"gen.findSpotByNeighbours", "gen.findSpotByNeighbors"},
    {"ui.screenWidth", "ui.setScreenWidth"},
    {"ui.setupScreenWidth", "ui.mapSettingsScreenWidth"},
};

static const struct { const char *name, *now; } LUA_VALUE_FIRST_NAMES[] = {
    {"slotController", "playerController"}, {"slotClass", "playerClass"}, {"slotAi", "playerAi"}, {"slotTeam", "playerTeam"},
    {"slotName", "playerName"}, {"slotColorRed", "playerColorRed"}, {"slotColorGreen", "playerColorGreen"},
    {"slotColorBlue", "playerColorBlue"}, {"slotResource", "playerResource"}, {"slotAiIncome", "playerAiIncome"},
    {"slotAiTrade", "playerAiTrade"}, {"slotIncome", "playerIncome"}, {"slotTradeType", "playerTradeType"},
    {"slotTradeMode", "playerTradeMode"}, {"slotLeader", "playerLeader"}, {"slotRitualCasts", "playerRitualCasts"},
    {"slotHomeX", "playerHomeX"}, {"slotHomeY", "playerHomeY"}, {"slotBolsterDevotions", "playerBlessingRolls"},
    {"slotDivineFavor", "playerDivineFavor"}, {"slotCitadels", "playerCitadels"}, {"slotAbility", "playerAbility"},
    {"slotAbilitySum", "playerAbilitySum"}, {"slotLockClass", "playerFixedClass"},
    {"slotLockController", "playerFixedController"}, {"slotLockAi", "playerFixedAi"}, {"slotLockTeam", "playerFixedTeam"},
    {"slotMostCitadels", "playerAiMostCitadels"}, {"slotBlessingId", "playerBlessingListId"},
    {"slotBlessingValue", "playerBlessingListValue"}, {"commanderCostAvailable", "commanderCostOnHand"},
    {"unitFlags", "unitTraitFlags"}, {"monsterFlags", "monsterTraitFlags"}, {"mapDepth", "mainMapWidth"}, {"worldW", "elysiumWidth"},
    {"worldH", "elysiumHeight"}, {"mapW", "mapWidth"}, {"mapH", "mapHeight"}, {"cliMapW", "launchMapWidth"},
    {"cliMapH", "launchMapHeight"}, {"cliSociety", "launchSociety"}, {"subSociety", "launchAllowSubSociety"}, {"aiAttackDivOther", "aiAttackOddsIndependent"},
    {"aiAttackDivAi", "aiAttackOddsAi"}, {"aiAttackDivHuman", "aiAttackOddsHuman"}, {"routeBoundOther", "routeMaxEnemyBattleStrengthIndependent"}, {"routeBoundAi", "routeMaxEnemyBattleStrengthAi"},
    {"routeBoundHuman", "routeMaxEnemyBattleStrengthHuman"}, {"rulershipSlot", "rulershipPlayer"}, {"battleNotASiege", "battleSkipSiege"}, {"spawnCarry", "nextSpawnBonus"},
    {"loneHuman", "startingSoleHumanPlayer"}, {"infernoCentreX", "infernoCenterX"}, {"infernoCentreY", "infernoCenterY"}, {"autoNameLast", "autoNameLastIndex"},
    {"recruitLocationLast", "recruitLocationLastIndex"}, {"pathLength", "routeLength"}, {"pathX", "routeX"}, {"pathY", "routeY"},
    {"pathNoSea", "routeNoSea"}, {"pathNoSky", "routeNoSky"},
};

static void useValueNameNow(lua_State *L) {
    if (lua_type(L, 1) != LUA_TSTRING) return;
    const char *name = lua_tostring(L, 1);
    for (size_t i = 0; i < sizeof LUA_VALUE_FIRST_NAMES / sizeof LUA_VALUE_FIRST_NAMES[0]; i++) {
        if (strcmp(LUA_VALUE_FIRST_NAMES[i].name, name)) continue;
        lua_pushstring(L, LUA_VALUE_FIRST_NAMES[i].now);
        lua_replace(L, 1);
        return;
    }
}
static const luaL_Reg LUA_UI[] = {
    {"drawMonsterSprite", lDrawMonsterSprite}, {"drawItemSprite", lDrawItemSprite},
    {"screenBegin", lScreenBegin}, {"sectionBegin", lSectionBegin}, {"sectionEnd", lSectionEnd}, {"text", lText},
    {"checkbox", lCheckbox}, {"choice", lChoice}, {"tooltip", lTooltip}, {"buttonRow", lButtonRow},
    {"listBegin", lListBegin}, {"listRow", lListRow}, {"listEnd", lListEnd}, {"bindEscape", lBindEscape},
    {"bindKey", lBindKey}, {"wait", lWait}, {"sectionHeader", lSectionHeader}, {"setScreenWidth", lScreenWidth},
    {"setTextFocus", lSetUiTextFocus}, {"takeTextEvents", lTakeUiTextEvents},
    {"mapSettingsScreenWidth", lSetupScreenWidth}, {"screenMusic", lScreenMusic}, {"columnX", lColumnX},
#ifndef __APPLE__
    {"textWidth", lTextWidth},
#endif
    {"nameBox", lNameBox}, {"monsterRow", lMonsterRow}, {"drawLine", lDrawLine}, {"drawText", lDrawText}, {"drawRect", lDrawRect}, {"rowBegin", lRowBegin}, {"rowEnd", lRowEnd}, {"button", lButton},
    {"resourceIcon", lResourceIcon}, {"drawResourceIcon", lDrawResourceIcon}, {NULL, NULL},
};

static const struct { const char *table, *name; int value; } GAME_NUMBERS[] = {
    {"mainMenu", "startNewGame", MAIN_MENU_START_NEW_GAME}, {"mainMenu", "loadGame", MAIN_MENU_LOAD_GAME},
    {"mainMenu", "preferences", MAIN_MENU_PREFERENCES}, {"mainMenu", "network", MAIN_MENU_NETWORK},
    {"mainMenu", "credits", MAIN_MENU_CREDITS}, {"mainMenu", "quit", MAIN_MENU_QUIT},
    {"mainMenu", "mods", MAIN_MENU_MODS}, {"mainMenu", "readTip", MAIN_MENU_READ_TIP},
    {"gameMenu", "stay", GAME_MENU_STAY}, {"gameMenu", "close", GAME_MENU_CLOSE}, {"gameMenu", "save", GAME_MENU_SAVE}, {"gameMenu", "saveAndQuit", GAME_MENU_SAVE_AND_QUIT},
    {"gameMenu", "resign", GAME_MENU_RESIGN},
    {"gameMenuSection", "saving", GAME_MENU_SECTION_SAVING}, {"gameMenuSection", "settings", GAME_MENU_SECTION_SETTINGS},
    {"mapAction", "specialPower", MAP_ACTION_SPECIAL_POWER}, {"mapAction", "gameMenu", MAP_ACTION_GAME_MENU},
    {"mapAction", "squareInfo", MAP_ACTION_SQUARE_INFO}, {"mapAction", "endTurn", MAP_ACTION_END_TURN},
    {"box", "messagesOk", BOX_MESSAGES_OK}, {"box", "warnOk", BOX_WARN_OK}, {"box", "firstButton", BOX_FIRST_BUTTON},
    {"box", "secondButton", BOX_SECOND_BUTTON}, {"box", "cancel", BOX_CANCEL},
    {"mapEditor", "hideToolbox", MAP_EDITOR_HIDE_TOOLBOX},
    {"key", "none", KEY_NONE}, {"key", "backspace", KEY_BACKSPACE}, {"key", "tab", KEY_TAB},
    {"key", "enter", KEY_ENTER}, {"key", "esc", KEY_ESC}, {"key", "space", KEY_SPACE}, {"key", "delete", KEY_DELETE},
    {"key", "f1", KEY_F1}, {"key", "f2", KEY_F2}, {"key", "f3", KEY_F3}, {"key", "f4", KEY_F4},
    {"key", "f5", KEY_F5}, {"key", "f6", KEY_F6}, {"key", "f7", KEY_F7}, {"key", "f8", KEY_F8},
    {"key", "f9", KEY_F9}, {"key", "f10", KEY_F10}, {"key", "f11", KEY_F11}, {"key", "f12", KEY_F12},
    {"key", "pageDown", KEY_PAGE_DOWN}, {"key", "pageUp", KEY_PAGE_UP}, {"key", "endKey", KEY_END},
    {"key", "home", KEY_HOME}, {"key", "up", KEY_UP}, {"key", "down", KEY_DOWN}, {"key", "left", KEY_LEFT},
    {"key", "right", KEY_RIGHT}, {"key", "ctrl", KEY_CTRL}, {"key", "alt", KEY_ALT}, {"key", "ctrlShift", KEY_CTRL_SHIFT},
    {"message", "everyHuman", MESSAGE_EVERY_HUMAN}, {"message", "notAdded", MESSAGE_NOT_ADDED},
    {"net", "single", NET_ROLE_SINGLE}, {"net", "host", NET_ROLE_HOST}, {"net", "client", NET_ROLE_CLIENT},
    {"controller", "open", CONTROLLER_OPEN}, {"controller", "removed", CONTROLLER_REMOVED}, {"controller", "human", CONTROLLER_HUMAN},
    {"controller", "ai", CONTROLLER_AI}, {"controller", "independent", CONTROLLER_INDEPENDENT},
    {"classAbility", "aiClass", CLASS_ABILITY_ID_AI_CLASS}, {"classAbility", "randomSkip", CLASS_ABILITY_ID_RANDOM_SKIP},
    {"classAbility", "aiLevelMin", CLASS_ABILITY_ID_AI_LEVEL_MIN}, {"classAbility", "aiLevelMax", CLASS_ABILITY_ID_AI_LEVEL_MAX},
    {"classAbility", "standardTroops", CLASS_ABILITY_ID_STDTROOPS},
    {"aiClassValue", "humanOnly", AI_CLASS_HUMAN_ONLY}, {"aiClassValue", "any", AI_CLASS_ANY},
    {"aiClassValue", "aiOnly", AI_CLASS_AI_ONLY}, {"aiClassValue", "neither", AI_CLASS_NEITHER},
    {"corpseKind", "small", CORPSE_KIND_SMALL}, {"corpseKind", "human", CORPSE_KIND_HUMAN},
    {"corpseKind", "giant", CORPSE_KIND_GIANT}, {"corpseKind", "smallAnimal", CORPSE_KIND_SMALL_ANIMAL},
    {"corpseKind", "largeAnimal", CORPSE_KIND_LARGE_ANIMAL}, {"corpseKind", "markata", CORPSE_KIND_MARKATA},
    {"corpseKind", "vanara", CORPSE_KIND_VANARA}, {"corpseKind", "bandar", CORPSE_KIND_BANDAR},
    {"gameOverMode", "plain", GAME_OVER_MODE_PLAIN}, {"gameOverMode", "fog", GAME_OVER_MODE_FOG},
    {"newGame", "normal", NEW_WORLD_NORMAL}, {"newGame", "network", NEW_WORLD_NETWORK},
    {"newGame", "skipParticipants", NEW_WORLD_SKIP_PARTICIPANTS}, {"newGame", "mapScreenOk", MAP_SCREEN_OK},
    {"newGame", "mapSettingsOk", MAP_SETTINGS_OK},
    {"newGame", "mapSizeFirst", MAP_SETTINGS_SIZE_FIRST}, {"newGame", "societyFirst", MAP_SETTINGS_SOCIETY_FIRST}, {"newGame", "participantsOk", PARTICIPANTS_OK},
    {"mapSize", "small", MAP_SIZE_SMALL}, {"mapSize", "medium", MAP_SIZE_MEDIUM}, {"mapSize", "large", MAP_SIZE_LARGE},
    {"mapSize", "huge", MAP_SIZE_HUGE}, {"mapSize", "enormous", MAP_SIZE_ENORMOUS},
    {"startPositions", "random", START_POSITIONS_RANDOM}, {"startPositions", "clustered", START_POSITIONS_CLUSTERED},
    {"startPositions", "westEast", START_POSITIONS_WEST_EAST},
    {"ritual", "reasonMirror", RITUAL_REASON_MIRROR}, {"ritual", "reasonMaxcast", RITUAL_REASON_MAXCAST},
    {"ritual", "reasonImmortal", RITUAL_REASON_IMMORTAL}, {"ritual", "reasonMastery", RITUAL_REASON_MASTERY},
    {"ritual", "reasonPlane", RITUAL_REASON_PLANE}, {"ritual", "rowCastable", RITUAL_ROW_CASTABLE},
    {"ritual", "rowGreyed", RITUAL_ROW_GREYED}, {"ritual", "rowMenu", RITUAL_ROW_MENU},
    {"ceremony", "rowUsable", CEREMONY_ROW_USABLE}, {"ceremony", "rowGreyed", CEREMONY_ROW_GREYED},
    {"screen", "fileBrowserRowFirst", FILE_BROWSER_ROW_FIRST}, {"screen", "fileBrowserDelete", FILE_BROWSER_DELETE},
    {"screen", "squareInfoOk", SQUARE_INFO_OK},
    {"target", "useful", TARGET_USEFUL}, {"target", "notAffected", TARGET_NOT_AFFECTED},
    {"banish", "noEffect", BANISH_NO_EFFECT}, {"banish", "banished", BANISH_AWAY}, {"banish", "damage", BANISH_DAMAGE},
    {"banish", "planeAbility", BANISH_PLANE_ABILITY},
    {"healRate", "never", HEAL_RATE_NEVER}, {"healRate", "usual", HEAL_RATE_USUAL}, {"healRate", "fast", HEAL_RATE_FAST},
    {"aiMove", "none", AI_MOVE_NONE}, {"aiMove", "target", AI_MOVE_TARGET}, {"aiMove", "explore", AI_MOVE_EXPLORE},
    {"aiMove", "noSquare", AI_NO_SQUARE}, {"aiMove", "exploreBelow", AI_EXPLORE_BELOW},
    {"aiMove", "farExploreBelow", AI_FAR_EXPLORE_BELOW},
};

#define LUA_KEY_ACTION(name, lua, screen, how, id, key, row, label) {#lua, KEY_ACTION_##name},
static const struct { const char *name; int value; } LUA_KEY_ACTIONS[] = {KEY_ACTION_LIST(LUA_KEY_ACTION)};
#undef LUA_KEY_ACTION

static void addGameNumbers(lua_State *L) {
    lua_newtable(L);
    for (size_t i = 0; i < sizeof LUA_KEY_ACTIONS / sizeof LUA_KEY_ACTIONS[0]; i++) {
        lua_pushinteger(L, LUA_KEY_ACTIONS[i].value);
        lua_setfield(L, -2, LUA_KEY_ACTIONS[i].name);
    }
    lua_setfield(L, -2, "keyAction");
    for (size_t i = 0; i < sizeof GAME_NUMBERS / sizeof GAME_NUMBERS[0]; i++) {
        if (lua_getfield(L, -1, GAME_NUMBERS[i].table) != LUA_TTABLE) {
            lua_pop(L, 1);
            lua_newtable(L);
            lua_pushvalue(L, -1);
            lua_setfield(L, -3, GAME_NUMBERS[i].table);
        }
        lua_pushinteger(L, GAME_NUMBERS[i].value);
        lua_setfield(L, -2, GAME_NUMBERS[i].name);
        lua_pop(L, 1);
    }
}

static int lPrint(lua_State *L) {
    if (!luaScriptLogOn()) return 0;
    int n = lua_gettop(L);
    luaL_Buffer b;
    luaL_buffinit(L, &b);
    for (int i = 1; i <= n; i++) {
        if (i > 1) luaL_addchar(&b, '\t');
        luaL_tolstring(L, i, NULL);
        luaL_addvalue(&b);
    }
    luaL_pushresult(&b);
    LuaScript *s = luaScriptOf(L);
    writeLog("lua_print", "mod=%s text=%s", s ? s->mod : "?", lua_tostring(L, -1));
    return 0;
}

static int luaXpcallHandler(lua_State *L) {
    LuaScript *s = luaScriptOf(L);
    if (s && s->stopping) return 1;
    lua_pushvalue(L, lua_upvalueindex(1));
    lua_insert(L, 1);
    lua_call(L, lua_gettop(L) - 1, 1);
    return 1;
}
static int finishLuaXpcall(lua_State *L, int status, lua_KContext extra) {
    if (status != LUA_OK && status != LUA_YIELD) {
        lua_pushboolean(L, 0);
        lua_pushvalue(L, -2);
        return 2;
    }
    return lua_gettop(L) - (int)extra;
}
static int lXpcall(lua_State *L) {
    int n = lua_gettop(L);
    luaL_checktype(L, 2, LUA_TFUNCTION);
    lua_pushvalue(L, 2);
    lua_pushcclosure(L, luaXpcallHandler, 1);
    lua_replace(L, 2);
    lua_pushboolean(L, 1);
    lua_pushvalue(L, 1);
    lua_rotate(L, 3, 2);
    int status = lua_pcallk(L, n - 2, LUA_MULTRET, 2, 2, finishLuaXpcall);
    return finishLuaXpcall(L, status, 2);
}

static int lRequire(lua_State *L);
static int luaCommandsFileCall(const luaL_Reg *fn) {
    return fn->func == lAddModCommand || fn->func == lAlterCommand || fn->func == lAlterEventTrigger || fn->func == lAlterEventAction || fn->func == lAlterCommandAfter ||
           fn->func == lLog || fn->func == lRequire;
}

static const char *const PREVIEW_WORLD_CALLS[] = {
    "spawnUnit", "spawnCommander", "newUnits", "teleportUnit", "teleportCommander", "killUnit", "killSquare", "subtractUnitHp", "giveItem", "takeItem", "giveRandomItem", "takeItemNumber",
    "addUnitXp", "unitRandomAffliction", "planeShiftUnit", "randomTeleport", "popHorrors", "releaseFollower", "transferFollower", "removeBadFollowers", "heroArrival",
    "aiMakeGuardsAt", "aiMakeDefenders", "conscription", "voiceOfElFreeUnits", "inquisitionSpawn", "trollForestSpawn", "stormSpawn", "wildSpawn", "revelsSpawn", "forestShepherdSpawn",
    "alterTerrain", "ruinSquare", "digTunnelSquare", "illusionTerrain", "destroyGateway", "putRareSquare", "groveReversion", "swapSquares", "teleportSquare", "swapLocations", "moveEnchants",
    "moveGems", "removeEnchant", "destroyEnchantsAt", "setSquareOwner", "cleanSquare", "initSquareGems", "initSquareCorpses", "runHatreds", "sandstormCloudUpdate", "useSpecialLocation",
    "orderBurnForest", "orderChopForest", "orderSlaveHunt", "orderEatVillage", "newPortalPair", "fixPortals", "planeRiseToElysium", "runModEvent", "queueGameEvent",
    "gen.setTerrain", "gen.setGround", "gen.marksToTerrain", "gen.marksToTerrainChance", "gen.spreadTerrain", "gen.specBlob", "gen.terrainBlob", "gen.drawRiver", "gen.decorateSquare",
    "gen.addGroundItems", "gen.setPortalPair", "gen.linkNewPortal", "gen.stampPiece", "gen.setFixedTemperature", "gen.setTemperatures", "gen.heatBlob", "gen.floodPlane", "gen.updateMoistWalls", "gen.fixDiagonals",
};
static const char *const PREVIEW_WORLD_VALUES[] = {
    "squareTerrain", "squarePortal", "squareGround", "squareTemperature", "squareName", "squareCorpses", "playerResource", "playerClass", "playerController", "playerTeam", "eventVar", "unitApUsed",
    "society", "wilder", "mapWidth", "mapHeight", "startFlags", "northPart", "southPart",
};

static void previewGateCallLabel(lua_State *L, const luaL_Reg *fn, const char *name, char label[64]) {
    label[0] = 0;
    if (fn->func == lGet || strncmp(name, "coe5.", 5) || !strncmp(name, "coe5.ui.", 8)) return;
    if (fn->func == lSet) {
        const char *value = lua_type(L, 1) == LUA_TSTRING ? lua_tostring(L, 1) : "";
        for (size_t i = 0; i < sizeof PREVIEW_WORLD_VALUES / sizeof PREVIEW_WORLD_VALUES[0]; i++)
            if (!strcmp(value, PREVIEW_WORLD_VALUES[i])) snprintf(label, 64, "coe5.set %.40s", value);
    } else {
        for (size_t i = 0; i < sizeof PREVIEW_WORLD_CALLS / sizeof PREVIEW_WORLD_CALLS[0]; i++)
            if (!strcmp(name + 5, PREVIEW_WORLD_CALLS[i])) snprintf(label, 64, "%.60s", name);
        if (!strcmp(name, "coe5.giveAffliction") && afflictionArgIsGame(L)) snprintf(label, 64, "%.60s", name);
    }
}

static int runPreviewGateCall(lua_State *L, const luaL_Reg *fn, const char *name) {
    char label[64], file[64];
    int line, refusals = previewRefusalCount;
    previewGateCallLabel(L, fn, name, label);
    previewScriptPlaceNow = -1;
    if (!label[0]) return fn->func(L);
    luaCallerPlace(L, file, sizeof file, &line);
    previewScriptPlaceEnter(luaScriptOf(L) ? luaScriptOf(L)->mod : "?", file, line, label);
    int results = fn->func(L);
    previewScriptPlaceNow = -1;
    if (previewRefusalCount == refusals) previewScriptNote(luaScriptOf(L) ? luaScriptOf(L)->mod : "?", file, line, label, "", PREVIEW_SCRIPT_CALL, "");
    return results;
}

static int clientWriteOwnerNow(lua_State *L, const ClientWrite *w) {
    if (lua_type(L, w->arg) == LUA_TSTRING && w->owner == WRITE_OWNER_PLAYER && !lua_isnumber(L, w->arg))
        return playerOfFactionName(lua_tostring(L, w->arg));
    if (!lua_isinteger(L, w->arg)) return -1;
    lua_Integer at = lua_tointeger(L, w->arg);
    if (at < INT_MIN || at > INT_MAX) return -1;
    return w->owner == WRITE_OWNER_PLAYER ? (int)at : w->owner == WRITE_OWNER_UNIT ? garrisonUnitOwner((int)at) : commanderOwnerOf((int)at);
}

static int contentModsReading(void);
static const char *clientWriteRefusalNow(lua_State *L, const char *name, int inTurn) {
    int isSet = !strcmp(name, "coe5.set");
    const char *value = isSet && lua_type(L, 1) == LUA_TSTRING ? lua_tostring(L, 1) : "";
    if (isSet) {
        const GameVar *v = findGameVar(value);
        if (!v || !v->writable) return NULL;
        if (v->type == T_RECORD_WORD || contentValueRow(v) >= 0) return clientContentWriteRefusalFor(contentModsReading());
    }
    ClientWrite w = clientWriteOf(name, value);
    int gameAffliction = (!strcmp(name, "coe5.giveAffliction") || !strcmp(name, "coe5.cureAffliction")) && afflictionArgIsGame(L);
    if (gameAffliction) w = (ClientWrite){name, CLIENT_WRITE_TRAVELS, WRITE_OWNER_UNIT, 1};
    else if (netReplayRunning() && writeUndoneInReplay(name)) w.kind = CLIENT_WRITE_STAYS;
    int own = -1;
    if (w.kind == CLIENT_WRITE_TRAVELS && w.owner != WRITE_OWNER_NONE) own = clientWriteOwnerNow(L, &w) == G32(RVA_ACTIVE_PLAYER);
    if (w.kind == CLIENT_WRITE_TRAVELS && !strcmp(name, "coe5.subtractUnitHp") && lua_isinteger(L, 1) && lua_isinteger(L, 2) &&
        lua_tointeger(L, 2) >= garrisonUnitHp((int)lua_tointeger(L, 1)))
        w.kind = CLIENT_WRITE_LOST;
    return clientWriteRefusalFor(w.kind, inTurn, own, netReplayRunning());
}

static int gameVarInParkedRecords(const GameVar *v) {
    return (v->count == UNIT_TABLE_MAX && v->stride == UNIT_SIZE) || (v->count == COMMANDER_TABLE_MAX && v->stride == COMMANDER_SIZE);
}

static const char *replayWriteRefusalNow(lua_State *L, const char *name) {
    if (strcmp(name, "coe5.set")) return writeOutlivesReplay(name) ? "replay" : NULL;
    const char *value = lua_type(L, 1) == LUA_TSTRING ? lua_tostring(L, 1) : "";
    const GameVar *v = findGameVar(value);
    if (!v || !v->writable) return NULL;
    if (v->type == T_RECORD_WORD || contentValueRow(v) >= 0) return "replay";
    if (clientWriteOf(name, value).kind == CLIENT_WRITE_STAYS || gameVarInParkedRecords(v)) return NULL;
    return "replay";
}

static int lanRehearsalInTurn;

static const char *luaCallNetRefusal(lua_State *L, const LuaScript *s, const luaL_Reg *fn, const char *name) {
    NetRole role = netRoleNow();
    const char *replay = role != NET_ROLE_CLIENT && netReplayRunning() ? replayWriteRefusalNow(L, name) : NULL;
    if (replay) return replay;
    if (role == NET_ROLE_SINGLE)
        return lanRehearsalInTurn && modClassNow(s->mod) == LUA_CLASS_CONTENT ? clientWriteRefusalNow(L, name, 1) : NULL;
    LuaClass cls = modClassNow(s->mod);
    const char *reason = luaCallRefusalFor(role, cls, name, netClientInTurn);
    if (!reason && cls == LUA_CLASS_PERSONAL && fn->func == lSet && !(lua_type(L, 1) == LUA_TSTRING && isPersonalSetValue(lua_tostring(L, 1))))
        reason = "personal_mod";
    if (!reason && cls == LUA_CLASS_CONTENT && role == NET_ROLE_CLIENT) reason = clientWriteRefusalNow(L, name, netClientInTurn);
    return reason;
}

static int luaGate(lua_State *L) {
    const luaL_Reg *fn = lua_touserdata(L, lua_upvalueindex(1));
    LuaScript *s = luaScriptOf(L);
    if (fn->func == lGet || fn->func == lSet) useValueNameNow(L);
    const char *reason = s && s->stopping ? "script_stopped"
                       : !s || s != luaRunning ? "not_running"
                       : luaCommandsLoading && !luaCommandsFileCall(fn) ? "commands_file"
                       : luaFunctionOffForBuild(lua_tostring(L, lua_upvalueindex(2))) ? "off_for_game_build"
                       : luaCallNetRefusal(L, s, fn, lua_tostring(L, lua_upvalueindex(2)));
    if (!reason) {
        if (fn->func != lGet) unitsChangeEpoch++;
        if (previewResultsOn) return runPreviewGateCall(L, fn, lua_tostring(L, lua_upvalueindex(2)));
        if (runningLuaIsPersonalInLan()) return runFilteredRead(L, fn, lua_tostring(L, lua_upvalueindex(2)));
        return fn->func(L);
    }
    refuseLuaCall(s ? s->mod : "?", lua_tostring(L, lua_upvalueindex(2)), reason, "running=%s", luaRunning ? luaRunning->mod : "none");
    if (luaBlockingCallOf(lua_tostring(L, lua_upvalueindex(2))) == LUA_BLOCKING_FALSE) {
        lua_pushboolean(L, 0);
        return 1;
    }
    if (fn->func == lListIni) {
        lua_newtable(L);
        return 1;
    }
    if (fn->func == lReadIni) {
        lua_pushnil(L);
        return 1;
    }
    return 0;
}
static void addGatedFunctions(lua_State *L, const luaL_Reg *fns, const char *prefix) {
    for (; fns->name; fns++) {
        lua_pushlightuserdata(L, (void *)fns);
        lua_pushfstring(L, "%s%s", prefix, fns->name);
        lua_pushcclosure(L, luaGate, 2);
        lua_setfield(L, -2, fns->name);
    }
}

static void addCallFirstNames(lua_State *L) {
    for (size_t i = 0; i < sizeof LUA_CALL_FIRST_NAMES / sizeof LUA_CALL_FIRST_NAMES[0]; i++) {
        const char *name = LUA_CALL_FIRST_NAMES[i].name, *now = LUA_CALL_FIRST_NAMES[i].now, *dot = strchr(name, '.');
        if (!dot) {
            lua_getfield(L, -1, now);
            lua_setfield(L, -2, name);
            continue;
        }
        lua_pushlstring(L, name, (size_t)(dot - name));
        lua_rawget(L, -2);
        lua_getfield(L, -1, strchr(now, '.') + 1);
        lua_setfield(L, -2, dot + 1);
        lua_pop(L, 1);
    }
}

static void luaWarn(void *ud, const char *message, int tocont) {
    LuaScript *s = luaScriptOf(ud);
    if (!s) return;
    if (!s->warnContinued && !tocont && message[0] == '@') {
        if (!strcmp(message, "@off")) s->warnOff = 1;
        else if (!strcmp(message, "@on")) s->warnOff = 0;
        return;
    }
    size_t length = strlen(message);
    if (!s->warnOff && length < INT_MAX / 2 - (size_t)s->warningLength &&
        growList((void **)&s->warning, &s->warningCapacity, s->warningLength + (int)length + 1, 1)) {
        memcpy(s->warning + s->warningLength, message, length + 1);
        s->warningLength += (int)length;
    }
    s->warnContinued = tocont;
    if (tocont) return;
    if (!s->warnOff && s->warning) writeLogWarning("lua_warning", "mod=%s text=%s", s->mod, s->warning);
    s->warningLength = 0;
    if (s->warning) s->warning[0] = '\0';
}

// ---- Loading ----------------------------------------------------------------------------------
static int setUpLuaSandbox(lua_State *L);
static lua_State *newLuaSandbox(LuaScript *s) {
    lua_State *L = lua_newstate(luaAlloc, s, luaStateSeedFor(s));
    if (!L) return NULL;
    lua_atpanic(L, luaPanic);
    return setUpLuaSandbox(L) ? L : NULL;
}
static int openLuaSandbox(lua_State *L);
static int lRequire(lua_State *L);
static char luaRequiredKey;
static char luaCoe5Key;
static int setUpLuaSandbox(lua_State *L) {
    *(LuaScript **)lua_getextraspace(L) = NULL;
    lua_sethook(L, luaStepHook, LUA_MASKCOUNT, LUA_HOOK_STEPS);
    lua_setwarnf(L, luaWarn, L);
    lua_pushcfunction(L, openLuaSandbox);
    if (lua_pcall(L, 0, 0, 0) == LUA_OK) return 1;
    lua_close(L);
    return 0;
}
static int openLuaSandbox(lua_State *L) {
    static const luaL_Reg LIBS[] = {
        {LUA_GNAME, luaopen_base}, {LUA_STRLIBNAME, luaopen_string}, {LUA_TABLIBNAME, luaopen_table},
        {LUA_MATHLIBNAME, luaopen_math}, {LUA_UTF8LIBNAME, luaopen_utf8}, {LUA_COLIBNAME, luaopen_coroutine},
    };
    for (size_t i = 0; i < sizeof LIBS / sizeof LIBS[0]; i++) {
        luaL_requiref(L, LIBS[i].name, LIBS[i].func, 1);
        lua_pop(L, 1);
    }
    wrapLuaDeterminism(L);
    static const char *const REMOVED[] = {"dofile", "loadfile", "load", "collectgarbage"};
    for (size_t i = 0; i < sizeof REMOVED / sizeof REMOVED[0]; i++) {
        lua_pushnil(L);
        lua_setglobal(L, REMOVED[i]);
    }
    static const luaL_Reg REQUIRE = {"require", lRequire};
    lua_pushlightuserdata(L, (void *)&REQUIRE);
    lua_pushliteral(L, "require");
    lua_pushcclosure(L, luaGate, 2);
    lua_setglobal(L, "require");
    lua_newtable(L);
    lua_rawsetp(L, LUA_REGISTRYINDEX, &luaRequiredKey);
    lua_pushcfunction(L, lPrint);
    lua_setglobal(L, "print");
    lua_pushcfunction(L, lXpcall);
    lua_setglobal(L, "xpcall");
    for (int i = LUA_STOP_NONE + 1; i < LUA_STOP_KINDS; i++) {
        lua_pushstring(L, LUA_STOPS[i].error);
        lua_rawsetp(L, LUA_REGISTRYINDEX, &luaStopKeys[i]);
    }
    lua_newtable(L);
    addGatedFunctions(L, LUA_COE5, "coe5.");
    lua_newtable(L);
    addGatedFunctions(L, LUA_UI, "coe5.ui.");
    lua_setfield(L, -2, "ui");
    lua_newtable(L);
    addGatedFunctions(L, LUA_GEN, "coe5.gen.");
    lua_setfield(L, -2, "gen");
    addCallFirstNames(L);
    addGameNumbers(L);
    lua_newtable(L);
    lua_setfield(L, -2, "gameData");
    lua_createtable(L, PLAYER_SLOTS_MOVED, 0);
    for (int slot = 0; slot < PLAYER_SLOTS_MOVED; slot++) {
        lua_newtable(L);
        lua_rawseti(L, -2, slot);
    }
    lua_setfield(L, -2, "playerData");
    lua_pushvalue(L, -1);
    lua_rawsetp(L, LUA_REGISTRYINDEX, &luaCoe5Key);
    lua_setglobal(L, "coe5");
    return 0;
}

typedef struct { FILE *f; size_t pending; char buffer[BUFSIZ]; } LuaFileReader;
static const char *readLuaFile(lua_State *L, void *ud, size_t *size) {
    (void)L;
    LuaFileReader *r = ud;
    if (r->pending) {
        *size = r->pending;
        r->pending = 0;
        return r->buffer;
    }
    if (feof(r->f)) return NULL;
    *size = fread(r->buffer, 1, sizeof r->buffer, r->f);
    return r->buffer;
}
static void readLuaFileStart(LuaFileReader *r) {
    int c = getc(r->f);
    if (c == 0xEF && getc(r->f) == 0xBB && getc(r->f) == 0xBF) c = getc(r->f);
    if (c == '#') {
        do c = getc(r->f); while (c != EOF && c != '\n');
        r->buffer[r->pending++] = '\n';
        c = getc(r->f);
    }
    if (c == LUA_SIGNATURE[0]) r->pending = 0;
    if (c != EOF) r->buffer[r->pending++] = (char)c;
}

#define LUA_CHUNK_NAME_MAX (MOD_NAME_MAX + 16)
static void pushLuaTextFile(lua_State *L, const char *path, const char *chunk) {
    noteLoadedScriptFile(luaScriptOf(L) ? luaScriptOf(L)->mod : "", path);
    LuaFileReader *r = lua_newuserdatauv(L, sizeof *r, 0);
    r->pending = 0;
    if (!(r->f = fopen(path, "r"))) luaL_error(L, "can't open %s", chunk);
    readLuaFileStart(r);
    char name[LUA_CHUNK_NAME_MAX + 1];
    snprintf(name, sizeof name, "@%s", chunk);
    int rc = lua_load(L, readLuaFile, r, name, "t");
    int failed = ferror(r->f);
    fclose(r->f);
    if (rc != LUA_OK) lua_error(L);
    if (failed) luaL_error(L, "can't read %s", chunk);
    lua_remove(L, -2);
}

static int pushLuaScriptFile(lua_State *L, void *script) {
    const LuaScript *s = script;
    char chunk[LUA_CHUNK_NAME_MAX];
    snprintf(chunk, sizeof chunk, "%s.lua", s->mod);
    pushLuaTextFile(L, s->path, chunk);
    return 0;
}

// ---- require: a script's other files ------------------------------------------------------------
#define LUA_REQUIRE_NAME_MAX 200
static char luaRequireLoading;

static const char *luaRequireNameProblem(const char *name, size_t length) {
    if (!length) return "empty_name";
    if (length > LUA_REQUIRE_NAME_MAX) return "name_too_long";
    for (size_t i = 0; i < length; i++) {
        char c = name[i];
        if (!(c >= 'a' && c <= 'z') && !(c >= 'A' && c <= 'Z') && !(c >= '0' && c <= '9') && c != '_' && c != '.') return "bad_character";
    }
    if (name[0] == '.' || name[length - 1] == '.' || strstr(name, "..")) return "bad_name";
    for (const char *part = name; *part;) {
        char text[LUA_REQUIRE_NAME_MAX + 1];
        size_t n = strcspn(part, ".");
        snprintf(text, sizeof text, "%.*s", (int)n, part);
        const char *problem = storageNameProblemUpTo(text, LUA_REQUIRE_NAME_MAX);
        if (problem) return problem;
        part += n + (part[n] == '.');
    }
    return NULL;
}

// @platform-split lua_require_link: Windows reads the reparse point attribute, a Mac lstat
static int luaPathIsLink(const char *path) {
#ifdef _WIN32
    DWORD attributes = GetFileAttributesA(path);
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_REPARSE_POINT);
#else
    struct stat st;
    return !lstat(path, &st) && S_ISLNK(st.st_mode);
#endif
}

static const char *findRequiredFile(const LuaScript *s, const char *name, char *path, size_t size, char *chunk,
                                    char *part, size_t partSize) {
    snprintf(chunk, LUA_CHUNK_NAME_MAX, "%s.lua", name);
    for (char *c = chunk; *c; c++)
        if (*c == '.' && strcmp(c, ".lua")) *c = '/';
    if (!buildPath(path, size, __func__, "%s", s->folder)) return "path_too_long";
    for (const char *at = name; *at;) {
        size_t n = strcspn(at, ".");
        int last = !at[n];
        snprintf(part, partSize, "%.*s%s", (int)n, at, last ? ".lua" : "");
        if (!buildPath(path + strlen(path), size - strlen(path), __func__, PATH_SEP "%s", part)) return "path_too_long";
        char stored[MAX_PATH];
        if (!storageStoredName(path, stored, sizeof stored)) return "not_found";
        if (strcmp(stored, part)) {
            snprintf(part, partSize, "%s", stored);
            return "wrong_case";
        }
        if (luaPathIsLink(path)) return "link";
        at += n + !last;
    }
    return NULL;
}

static int lRequire(lua_State *L) {
    size_t length;
    const char *name = luaL_checklstring(L, 1, &length);
    LuaScript *s = luaScriptOf(L);
    const char *problem = strcmp(name, s->commandsName) ? luaRequireNameProblem(name, length) : NULL;
    if (problem) {
        refuseLuaCall(s->mod, "require", problem, "name=%.64s", name);
        return luaL_error(L, "require: '%s' can't name a file in the mod's folder (%s: use letters, digits, and _, with "
                             "a dot between folders)", length > LUA_REQUIRE_NAME_MAX ? "(too long)" : name, problem);
    }
    lua_settop(L, 1);
    lua_rawgetp(L, LUA_REGISTRYINDEX, &luaRequiredKey);
    lua_pushvalue(L, 1);
    if (lua_rawget(L, 2) != LUA_TNIL) {
        if (lua_touserdata(L, 3) == &luaRequireLoading)
            return luaL_error(L, "require: circular dependency while loading '%s'", name);
        return 1;
    }
    lua_pop(L, 1);
    if (!strcmp(name, s->commandsName)) return luaL_error(L, "require: %s has no %s.lua that loaded", s->mod, name);
    char path[MAX_PATH], chunk[LUA_CHUNK_NAME_MAX], part[MAX_PATH];
    if (!strcmp(name, s->mod)) {
        refuseLuaCall(s->mod, "require", "main_script", "name=%.64s", name);
        return luaL_error(L, "require: '%s' is the mod's main script (loaded automatically)", name);
    }
    problem = findRequiredFile(s, name, path, sizeof path, chunk, part, sizeof part);
    if (problem && !strcmp(problem, "not_found"))
        return luaL_error(L, "require: no file %s in %s's folder", chunk, s->mod);
    if (problem) {
        refuseLuaCall(s->mod, "require", problem, "name=%.64s part=%.64s", name, part);
        if (!strcmp(problem, "wrong_case"))
            return luaL_error(L, "require: no file %s in %s's folder (%s differs in case)", chunk, s->mod, part);
        return luaL_error(L, "require: %s refused (%s)", chunk, !strcmp(problem, "link") ? "symbolic link" : "path too long");
    }
    pushLuaTextFile(L, path, chunk);
    lua_pushvalue(L, 1);
    lua_pushlightuserdata(L, &luaRequireLoading);
    lua_rawset(L, 2);
    lua_pushvalue(L, 1);
    if (lua_pcall(L, 1, 1, 0) != LUA_OK) {
        lua_pushvalue(L, 1);
        lua_pushnil(L);
        lua_rawset(L, 2);
        return lua_error(L);
    }
    if (lua_isnil(L, 3)) {
        lua_pushboolean(L, 1);
        lua_replace(L, 3);
    }
    lua_pushvalue(L, 1);
    lua_pushvalue(L, 3);
    lua_rawset(L, 2);
    return 1;
}

static int luaFileExists(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    fclose(f);
    return 1;
}

static LuaScript *findLuaScript(const char *mod, const char *folder) {
    for (int i = 0; i < luaScriptCount; i++)
        if (!luaScripts[i]->retired && !strcmp(luaScripts[i]->mod, mod) && !strcmp(luaScripts[i]->folder, folder)) return luaScripts[i];
    return NULL;
}

static void fillNewScriptGameData(LuaScript *s);
static unsigned long long hashBothGameDataOf(LuaScript *s, int *known);
static void keepGameDataThroughLoad(LuaScript *s, unsigned long long before, int known, const char *file);
static void installBattleReplayScripts(void);
static LuaScript *newLuaScript(const char *mod, const char *folder, const char *path) {
    LuaScript *s = calloc(1, sizeof *s);
    if (s) snprintf(s->mod, sizeof s->mod, "%s", mod);
    if (!s || !growList((void **)&luaScripts, &luaScriptCapacity, luaScriptCount + 1, sizeof s) || !(s->L = newLuaSandbox(s))) {
        free(s);
        refuseLuaCall(mod, "script", "out_of_memory", "path=%s", path);
        return NULL;
    }
    snprintf(s->commandsName, sizeof s->commandsName, "%s_commands", mod);
    snprintf(s->folder, sizeof s->folder, "%s", folder);
    if (!buildPath(s->path, sizeof s->path, __func__, "%s" PATH_SEP "%s.lua", folder, mod)) s->path[0] = '\0';
    *(LuaScript **)lua_getextraspace(s->L) = s;
    luaScripts[luaScriptCount++] = s;
    fillNewScriptGameData(s);
    installBattleReplayScripts();
    installBattleBanish();
    installBattleSummon();
    installAffresImmunity();
    return s;
}

static void loadLuaScript(const char *mod, const char *folder) {
    char path[MAX_PATH];
    if (!buildPath(path, sizeof path, __func__, "%s" PATH_SEP "%s.lua", folder, mod)) return;
    if (!luaFileExists(path)) return;
    LuaScript *s = findLuaScript(mod, folder);
    if (s && s->mainTried) s = NULL;
    if (s && (s->dead || !s->L)) return;
    if (!s && !(s = newLuaScript(mod, folder, path))) return;
    s->mainTried = 1;
    if (!s->commandsTried) noteModScriptsLoading(mod, folder);
    int known = 0;
    unsigned long long before = hashBothGameDataOf(s, &known);
    LuaLoadPhase outer = beginLuaLoadPhase(LUA_LOAD_MAIN);
    int ran = callLuaProtected(s, pushLuaScriptFile, s, 0);
    endLuaLoadPhase(outer);
    if (ran) writeLog("lua_script_loaded", "mod=%s version=%s path=%s", mod, modVersionText(mod), path);
    keepGameDataThroughLoad(s, before, known, "main");
}

// ---- Commands files: <ModName>_commands.lua, loaded first ---------------------------------------
typedef struct { const char *path, *chunk, *key; } LuaCommandsFile;

static int runLuaCommandsFile(lua_State *L) {
    const LuaCommandsFile *c = lua_touserdata(L, 1);
    lua_settop(L, 0);
    pushLuaTextFile(L, c->path, c->chunk);
    lua_call(L, 0, 1);
    if (lua_isnil(L, 1)) {
        lua_pushboolean(L, 1);
        lua_replace(L, 1);
    }
    lua_rawgetp(L, LUA_REGISTRYINDEX, &luaRequiredKey);
    lua_pushstring(L, c->key);
    lua_pushvalue(L, 1);
    lua_rawset(L, -3);
    return 0;
}
static int pushLuaCommandsFile(lua_State *L, void *file) {
    lua_pushcfunction(L, runLuaCommandsFile);
    lua_pushlightuserdata(L, file);
    return 1;
}

static int loadLuaCommandsFile(const char *mod, const char *folder) {
    char path[MAX_PATH], chunk[LUA_CHUNK_NAME_MAX];
    if (!buildPath(path, sizeof path, __func__, "%s" PATH_SEP "%s" LUA_COMMANDS_SUFFIX, folder, mod)) return -1;
    if (!luaFileExists(path)) return 0;
    LuaScript *s = findLuaScript(mod, folder);
    if (s && s->commandsTried) return 0;
    if (!s && !(s = newLuaScript(mod, folder, path))) return -1;
    s->commandsTried = 1;
    if (s->dead || !s->L) return -1;
    noteModScriptsLoading(mod, folder);
    snprintf(chunk, sizeof chunk, "%s" LUA_COMMANDS_SUFFIX, mod);
    LuaCommandsFile file = {path, chunk, s->commandsName};
    int known = 0;
    unsigned long long before = hashBothGameDataOf(s, &known);
    luaCommandsLoading = 1;
    LuaLoadPhase outer = beginLuaLoadPhase(LUA_LOAD_COMMANDS);
    int ran = callLuaProtected(s, pushLuaCommandsFile, &file, 0);
    endLuaLoadPhase(outer);
    luaCommandsLoading = 0;
    keepGameDataThroughLoad(s, before, known, "commands");
    if (!ran) return -1;
    writeLog("lua_commands_loaded", "mod=%s version=%s path=%s", mod, modVersionText(mod), path);
    return 1;
}

static int luaCommandsStartAtStartup(int mod) {
    NetRole role = netRoleNow();
    if (role == NET_ROLE_SINGLE) return 1;
    ModFileScan scan;
    LuaClass cls = !scanMod(mod, &scan) ? LUA_CLASS_CONTENT : scan.noMultiplayer ? LUA_CLASS_OFF
                 : scan.personal && scan.contentFree ? LUA_CLASS_PERSONAL : LUA_CLASS_CONTENT;
    return luaStartsFor(role, cls);
}

static void loadLuaCommandsFiles(void) {
    static int loaded;
    if (loaded) return;
    loaded = 1;
    readLoadOrder(0);
    int count = 0, failed = 0;
    for (int k = 0; k < orderedModCount; k++) {
        const ModInfo *m = &orderedMods[loadOrder[k]];
        if (!luaCommandsStartAtStartup(m->tag)) continue;
        int ran = loadLuaCommandsFile(m->name, modFolder(m->tag));
        count += ran > 0, failed += ran < 0;
    }
    writeLog("lua_commands_done", "count=%d failed=%d", count, failed);
}

static int modWaitsForCommandsFile(int mod) {
    if (mod < 0 || mod > G32(RVA_MOD_LAST_INDEX) || !modEnabled(mod) || !modHasFile(mod, LUA_COMMANDS_SUFFIX)) return 0;
    const LuaScript *s = findLuaScript(modName(mod), modFolder(mod));
    return !s || !s->commandsTried;
}
static int anyEnabledModWaitsForCommandsFile(void) {
    for (int m = 0; m <= G32(RVA_MOD_LAST_INDEX); m++)
        if (modWaitsForCommandsFile(m)) return 1;
    return 0;
}

static void loadLuaScripts(void) {
    luaScriptsLoading = 1;
    for (int k = 0; k < orderedModCount; k++) {
        const ModInfo *m = &orderedMods[loadOrder[k]];
        if (luaStartsFor(netRoleNow(), modClassNow(m->name))) loadLuaScript(m->name, modFolder(m->tag));
    }
    luaScriptsLoading = 0;
    moveOldDataFolders();
    writeLog("lua_scripts_done", "count=%d lua=%s", luaScriptCount, LUA_RELEASE);
}

// ---- Mod set changes: the scripts follow the enabled mods ---------------------------------------

static int luaModEnabledNow(const char *mod, const char *folder) {
    for (int m = 0; m <= G32(RVA_MOD_LAST_INDEX); m++)
        if (modEnabled(m) && !strcmp(modName(m), mod) && !strcmp(modFolder(m), folder)) return 1;
    return 0;
}

static void retireLuaScript(LuaScript *s, const char *reason) {
    dropLuaScriptWraps(s);
    dropAfflictionEffects(s);
    s->retired = 1;
    if (!s->stopping) {
        s->stopping = LUA_STOP_CLOSED;
        if (s->L) lua_sethook(s->L, luaStepHook, LUA_MASKCOUNT, 1);
    }
    s->dead = 1;
    s->stopLogged = 1;
    int kept = 0;
    for (int i = 0; i < modCommandCount; i++) {
        int lua = modCommands[i].lua;
        if (lua >= 0 && lua < luaCallbackCount && luaCallbacks[lua].s == s) continue;
        modCommands[kept++] = modCommands[i];
    }
    modCommandCount = kept;
    dropCommandAltersOf(s);
    writeLog("lua_script_turned_off", "mod=%s reason=%s", s->mod, reason);
    closeDeadLuaScript(s);
}

// ---- A LAN game's start: content scripts get a new state ------------------------------------------
static NetRole lanStartedFor = NET_ROLE_SINGLE;
static void markScriptPlanesRestarting(const char *mod);
static void markScriptFactionsRestarting(const char *mod);
static void markScriptLooksRestarting(const char *mod);
static void markScriptBattleMapsRestarting(const char *mod);
static void markScriptTransportsRestarting(const char *mod);
static void dropScriptPlanes(const char *mod);
static void dropScriptFactions(const char *mod);

static void dropScriptMenuRows(const LuaScript *s) {
    int kept = 0;
    for (int i = 0; i < mainButtonCount; i++)
        if (mainButtons[i].lua < 0 || luaCallbackScript(mainButtons[i].lua) != s) mainButtons[kept++] = mainButtons[i];
    mainButtonCount = kept;
    kept = 0;
    for (int i = 0; i < entryCount; i++) {
        if (entries[i]->type == ENTRY_SCREEN && entries[i]->lua >= 0 && luaCallbackScript(entries[i]->lua) == s) free(entries[i]);
        else entries[kept++] = entries[i];
    }
    entryCount = kept;
}

static void forgetHeldGameData(void);
static void retireContentScripts(const char *reason) {
    forgetHeldGameData();
    for (int i = 0; i < luaScriptCount; i++) {
        LuaScript *s = luaScripts[i];
        if (s->retired || modClassNow(s->mod) != LUA_CLASS_CONTENT) continue;
        markScriptPlanesRestarting(s->mod);
        markScriptFactionsRestarting(s->mod);
        markScriptLooksRestarting(s->mod);
        markScriptBattleMapsRestarting(s->mod);
        markScriptTransportsRestarting(s->mod);
        dropScriptMenuRows(s);
        retireLuaScript(s, reason);
    }
}

static void retireNoMultiplayerScript(LuaScript *s) {
    dropScriptPlanes(s->mod);
    dropScriptFactions(s->mod);
    markScriptLooksRestarting(s->mod);
    markScriptBattleMapsRestarting(s->mod);
    markScriptTransportsRestarting(s->mod);
    dropScriptMenuRows(s);
    retireLuaScript(s, "nomultiplayer");
}

static void syncLuaScriptsBeforePass(int level) {
    if (level == 2) luaLoadPass++;
    if (!startupFinished || level != 2) return;
    int stopped = 0, started = 0;
    NetRole role = netRoleNow();
    for (int i = 0; i < luaScriptCount; i++) {
        LuaScript *s = luaScripts[i];
        if (s->retired || luaModEnabledNow(s->mod, s->folder)) continue;
        if (role != NET_ROLE_SINGLE && modClassNow(s->mod) == LUA_CLASS_OFF) retireNoMultiplayerScript(s);
        else retireLuaScript(s, "mod_disabled");
        stopped++;
    }
    if (role != NET_ROLE_OFFICIAL) {
        if (role != lanStartedFor) {
            lanStartedFor = role;
            if (role != NET_ROLE_SINGLE) retireContentScripts("lan_game_started");
        }
        readLoadOrder(0);
        for (int k = 0; k < orderedModCount; k++) {
            const ModInfo *m = &orderedMods[loadOrder[k]];
            if (luaStartsFor(role, modClassNow(m->name))) started += loadLuaCommandsFile(m->name, modFolder(m->tag)) > 0;
        }
    }
    if (stopped || started) writeLog("lua_scripts_synced", "when=before_pass stopped=%d commands_files=%d network=%d", stopped, started, isNetworkGame());
}

static void syncLuaScriptsAfterPass(int level) {
    NetRole role = netRoleNow();
    if (!startupFinished || level != 2 || role == NET_ROLE_OFFICIAL) return;
    int started = 0;
    luaScriptsLoading = 1;
    for (int k = 0; k < orderedModCount; k++) {
        const ModInfo *m = &orderedMods[loadOrder[k]];
        if (!luaStartsFor(role, modClassNow(m->name))) continue;
        const LuaScript *s = findLuaScript(m->name, modFolder(m->tag));
        if (s && s->mainTried) continue;
        loadLuaScript(m->name, modFolder(m->tag));
        s = findLuaScript(m->name, modFolder(m->tag));
        started += s && s->mainTried && !s->dead;
    }
    luaScriptsLoading = 0;
    if (started) writeLog("lua_scripts_synced", "when=after_pass started=%d", started);
}

static void finishLooksBlock(void);
static void finishBattleBlock(void);
static void finishScatterBlock(void);
static void syncLuaScriptsBeforeSaveApplied(int level) {
    NetRole role = netRoleNow();
    if (level != 2 || role == NET_ROLE_SINGLE || role == NET_ROLE_OFFICIAL) return;
    finishPlaneBlock();
    finishLooksBlock();
    finishBattleBlock();
    finishScatterBlock();
    syncLuaScriptsAfterPass(level);
}

static void finishStartupWithoutMenu(int level) {
    NetRole role = netRoleNow();
    if (startupFinished || level != 2 || role == NET_ROLE_SINGLE || role == NET_ROLE_OFFICIAL) return;
    writeLog("startup_without_menu", "role=%d", role);
    lanStartedFor = role;
    finishStartup();
}

static void rereadEnabledModsAsGame(void) {
    GAME_FN(void (*)(void), RVA_RESET_MODS)();
    ((void (*)(int))siteEntry(SITE_MODS_RUN, GAME_PTR(RVA_RUN_ENABLED_MODS)))(2);
}
static void (*rereadEnabledMods)(void) = rereadEnabledModsAsGame;

// ---- A content script that stops in a LAN game: the game plays on ---------------------------------
#define SCRIPT_STOP_MODS_MAX 128
typedef struct { char mod[MOD_NAME_MAX]; const char *reason; int onClient, lastTurn, due; } ScriptStopRecord;
static ScriptStopRecord scriptStopRecords[SCRIPT_STOP_MODS_MAX];
static int scriptStopRecordCount;
static void luaNoticeName(const char *in, char *out, size_t size);

static void addScriptStopMessageToGame(const char *title, const char *text) {
    int index = (int)((AddMessageFn)(gameBase + RVA_ADD_MESSAGE))(-1, MESSAGE_EVERY_HUMAN, -1, -1, 0, 0, title, "%s", text);
    writeLog("script_stop_message_added", "index=%d", index);
}
static void (*addScriptStopMessage)(const char *title, const char *text) = addScriptStopMessageToGame;

static int scriptStopTells(int lastTurn, int turn) { return lastTurn < 0 || turn - lastTurn > 1; }

static const char *knownScriptStopReason(const char *word, size_t length) {
    for (int why = LUA_STOP_STEPS; why <= LUA_STOP_MEMORY_TOTAL; why++)
        if (strlen(LUA_STOPS[why].reason) == length && !strncmp(LUA_STOPS[why].reason, word, length)) return LUA_STOPS[why].reason;
    return LUA_STOP_REASON_ERROR;
}

static void scriptStopMessageText(const char *mod, const char *reason, int onClient, char *title, size_t titleSize, char *text, size_t textSize) {
    char name[MOD_NAME_MAX];
    luaNoticeName(mod, name, sizeof name);
    const char *why = !strcmp(reason, LUA_STOPS[LUA_STOP_STEPS].reason) ? "Ran too long"
                    : !strcmp(reason, LUA_STOPS[LUA_STOP_MEMORY].reason) ? "Too much memory"
                    : !strcmp(reason, LUA_STOPS[LUA_STOP_MEMORY_TOTAL].reason) ? "Exceeded total script memory limit"
                    : "Script error";
    snprintf(title, titleSize, "CoE5SE: %.60s's script was stopped", name);
    snprintf(text, textSize, "%s on %s. Restarted this turn.", why, onClient ? "client" : "host");
}

static void noteScriptStopOnHost(const char *mod, const char *reason, int onClient) {
    int turn = G32(RVA_TURN), at = 0;
    while (at < scriptStopRecordCount && strcmp(scriptStopRecords[at].mod, mod)) at++;
    if (at == SCRIPT_STOP_MODS_MAX) {
        writeLogWarning("script_stop_dropped", "reason=too_many_mods mod=%.80s", mod);
        return;
    }
    ScriptStopRecord *record = &scriptStopRecords[at];
    if (at == scriptStopRecordCount) {
        scriptStopRecordCount++;
        snprintf(record->mod, sizeof record->mod, "%s", mod);
        record->lastTurn = -1;
        record->due = 0;
    }
    if (scriptStopTells(record->lastTurn, turn)) {
        record->due = 1;
        record->reason = reason;
        record->onClient = onClient;
    }
    writeLog("script_stop_noted", "mod=%s reason=%s on_client=%d turn=%d last_turn=%d due=%d", mod, reason, onClient, turn, record->lastTurn, record->due);
    record->lastTurn = turn;
}

static void takeClientScriptStop(const char *report) {
    const char *mod = strchr(report, ' ');
    if (!mod || !mod[1]) {
        writeLogWarning("script_stop_dropped", "reason=bad_report report=%.60s", report);
        return;
    }
    int runs = 0;
    for (int i = 0; i < luaScriptCount && !runs; i++) runs = !luaScripts[i]->retired && !strcmp(luaScripts[i]->mod, mod + 1) && modClassNow(mod + 1) == LUA_CLASS_CONTENT;
    if (!runs) {
        static int dropsLogged;
        if (dropsLogged < 8) {
            dropsLogged++;
            writeLogWarning("script_stop_dropped", "reason=no_content_script mod=%.80s", mod + 1);
        }
        return;
    }
    noteScriptStopOnHost(mod + 1, knownScriptStopReason(report, (size_t)(mod - report)), 1);
}

static void reportStoppedScriptsToHost(void) {
    for (int i = 0; i < luaScriptCount; i++) {
        LuaScript *s = luaScripts[i];
        if (!s->lanStopReason || s->lanStopTold || s->retired) continue;
        s->lanStopTold = 1;
        char report[NET_LOBBY_MESSAGE_MAX];
        snprintf(report, sizeof report, "%.40s %.400s", s->lanStopReason, s->mod);
        sendNetworkCheck(NETWORK_SCRIPT_STOP, report);
        writeLog("script_stop_reported", "mod=%s reason=%s", s->mod, s->lanStopReason);
    }
}

static void restartLuaScript(LuaScript *s, const char *reason) {
    char mod[MOD_NAME_MAX], folder[MAX_PATH];
    snprintf(mod, sizeof mod, "%s", s->mod);
    snprintf(folder, sizeof folder, "%s", s->folder);
    markScriptPlanesRestarting(mod);
    markScriptFactionsRestarting(mod);
    markScriptLooksRestarting(mod);
    markScriptBattleMapsRestarting(mod);
    markScriptTransportsRestarting(mod);
    dropScriptMenuRows(s);
    retireLuaScript(s, reason);
    if (!luaModEnabledNow(mod, folder)) return;
    loadLuaCommandsFile(mod, folder);
    luaScriptsLoading = 1;
    loadLuaScript(mod, folder);
    luaScriptsLoading = 0;
}
static void restartStoppedLuaScript(LuaScript *s) { restartLuaScript(s, "lan_script_stopped"); }

static int stoppedScriptCanRestart(const LuaScript *s, int onClient) {
    return s->lanStopReason && !s->retired && !s->depth && (!onClient || s->lanStopLoad != netClientLoads);
}

static void serviceStoppedScriptsOnClient(void) {
    if (netRoleNow() != NET_ROLE_CLIENT) return;
    reportStoppedScriptsToHost();
    for (int i = 0, count = luaScriptCount; i < count; i++)
        if (stoppedScriptCanRestart(luaScripts[i], 1)) restartStoppedLuaScript(luaScripts[i]);
    reportStoppedScriptsToHost();
}

static void serviceStoppedScriptsOnHost(void) {
    if (netRoleNow() != NET_ROLE_HOST) return;
    int count = luaScriptCount;
    for (int i = 0; i < count; i++) {
        LuaScript *s = luaScripts[i];
        if (!s->lanStopReason || s->lanStopTold) continue;
        s->lanStopTold = 1;
        noteScriptStopOnHost(s->mod, s->lanStopReason, 0);
    }
    for (int i = 0; i < scriptStopRecordCount; i++) {
        ScriptStopRecord *record = &scriptStopRecords[i];
        if (!record->due) continue;
        record->due = 0;
        char title[128], text[256];
        scriptStopMessageText(record->mod, record->reason, record->onClient, title, sizeof title, text, sizeof text);
        addScriptStopMessage(title, text);
        writeLog("script_stop_told", "mod=%s reason=%s on_client=%d", record->mod, record->reason, record->onClient);
    }
    for (int i = 0; i < count; i++)
        if (stoppedScriptCanRestart(luaScripts[i], 0)) restartStoppedLuaScript(luaScripts[i]);
}

static u64 (*nextMonthStart)(u64, u64);
static u64 monthStartHook(u64 mode, u64 text) {
    serviceStoppedScriptsOnHost();
    return nextMonthStart(mode, text);
}

static void installMonthStartHook(void) {
    static int tried;
    if (tried) return;
    tried = 1;
    char owner[64];
    moduleFileName((void *)monthStartHook, owner, sizeof owner);
    int ok = insertWrap(SITE_MONTH_START, (void *)monthStartHook, (void **)&nextMonthStart, (WrapPlace){.layer = WRAP_LAYER_OUTERMOST}, owner, NULL);
    writeResultLog(ok, "lan_month_hook_installed", "ok=%d", ok);
}

static u64 (*nextSetupServer)(void);
static u64 setupServerHook(void) {
    installMonthStartHook();
    scriptStopRecordCount = 0;
    int off = netRoleNow() == NET_ROLE_HOST ? turnOffNoMultiplayerMods() : 0;
    if (off) {
        lanStartedFor = NET_ROLE_SINGLE;
        rereadEnabledMods();
    } else {
        syncLuaScriptsBeforePass(2);
        syncLuaScriptsAfterPass(2);
    }
    u64 result = nextSetupServer();
    clearNetServerFlag();
    retireContentScripts("lan_game_left");
    if (off) {
        turnNoMultiplayerModsBackOn();
        rereadEnabledMods();
    } else {
        syncLuaScriptsBeforePass(2);
        syncLuaScriptsAfterPass(2);
    }
    lanStartedFor = NET_ROLE_SINGLE;
    return result;
}

static u64 (*nextClientTurn)(u64);
static u64 clientTurnHook(u64 player) {
    netClientLoading = 0;
    keepPlayerModStatesAfterClientLoad();
    serviceStoppedScriptsOnClient();
    netClientInTurn = 1;
    netClientGameOverSeen = 0;
    u64 result = nextClientTurn(player);
    netClientInTurn = 0;
    return result;
}

static void lanScriptsInit(void) {
    char owner[64];
    moduleFileName((void *)setupServerHook, owner, sizeof owner);
    int ok = insertWrap(SITE_SETUP_SERVER, (void *)setupServerHook, (void **)&nextSetupServer, (WrapPlace){.priority = WRAP_PRIORITY_DEFAULT}, owner, NULL) +
             insertWrap(SITE_CLIENT_TURN, (void *)clientTurnHook, (void **)&nextClientTurn, (WrapPlace){.layer = WRAP_LAYER_OUTERMOST}, owner, NULL);
    writeResultLog(ok == 2, "lan_scripts_installed", "ok=%d of 2", ok);
}

// ---- Boxes for the player ---------------------------------------------------------------------
#define LUA_NOTICE_NAME_MAX 40
#define LUA_NOTICE_PATH_MAX 80

static void luaNoticeName(const char *in, char *out, size_t size) {
    char clean[MOD_NAME_MAX];
    size_t n = 0;
    for (const unsigned char *p = (const unsigned char *)in; *p && n < sizeof clean - 1; p++)
        if (*p >= 0x20 && *p != 0x7f) clean[n++] = (char)*p;
    clean[n] = '\0';
    if (n > LUA_NOTICE_NAME_MAX) {
        size_t cut = LUA_NOTICE_NAME_MAX - 1;
        while (cut && ((unsigned char)clean[cut] & 0xC0) == 0x80) cut--;
        snprintf(out, size, "%.*s...", (int)cut, clean);
        return;
    }
    snprintf(out, size, "%s", clean);
}

static void luaNoticeText(int kind, const char *mod, int stop, const char *area, char *title, size_t titleSize, char *text,
                          size_t textSize) {
    char name[LUA_NOTICE_NAME_MAX + 8];
    luaNoticeName(mod, name, sizeof name);
    if (kind == LUA_NOTICE_STORAGE) {
        char shown[LUA_NOTICE_PATH_MAX + 4];
        size_t length = area ? strlen(area) : 0;
        if (length > LUA_NOTICE_PATH_MAX) snprintf(shown, sizeof shown, "%.30s...%s", area, area + length - (LUA_NOTICE_PATH_MAX - 33));
        else snprintf(shown, sizeof shown, "%s", area ? area : "");
        snprintf(title, titleSize, "CoE5SE: Mod storage full");
        snprintf(text, textSize,
                 "Storage full: %s, %d MB\n"
                 "%s\n"
                 "No more saves until old files are deleted.\n",
                 name, storageAreaMegabytes(mod), shown);
        return;
    }
    const char *why = stop == LUA_STOP_MEMORY ? "Too much memory.\n"
                    : stop == LUA_STOP_MEMORY_TOTAL ? "Exceeded total script memory limit.\n"
                    : "Ran too long.\n";
    snprintf(title, titleSize, "CoE5SE: %s's script was stopped", name);
    snprintf(text, textSize, "%sScript disabled until restart.\n", why);
}

static void showLuaNotices(void) {
    if (luaCodeRunning || isNetworkGame()) return;
    for (int i = 0; i < luaScriptCount; i++) {
        LuaScript *s = luaScripts[i];
        int kind = s->noticesDue & ~s->noticesShown & LUA_NOTICE_STOPPED ? LUA_NOTICE_STOPPED
                 : s->noticesDue & ~s->noticesShown & LUA_NOTICE_STORAGE ? LUA_NOTICE_STORAGE : 0;
        if (!kind) continue;
        s->noticesShown |= kind;
        char area[MAX_PATH] = "", title[128], text[POPUP_TEXT_SIZE];
        if (kind == LUA_NOTICE_STORAGE)
            buildPath(area, sizeof area, __func__, "%s" USER_DIR_SEP STORAGE_DATA_DIR USER_DIR_SEP "%s", userDir(), s->mod);
        luaNoticeText(kind, s->mod, s->stopping, area, title, sizeof title, text, sizeof text);
        writeLog("lua_notice_shown", "mod=%s kind=%s%s%s", s->mod, kind == LUA_NOTICE_STOPPED ? "stopped" : "storage_full",
                 kind == LUA_NOTICE_STOPPED ? " reason=" : "", kind == LUA_NOTICE_STOPPED ? LUA_STOPS[s->stopping].reason : "");
        okBox(title, text);
        return;
    }
}
