#pragma once

// ---- Native statistics for owned battles ----
// @platform-split test_field_report: the Mac statistics screen is inlined in Messages.
typedef struct {
    int values[10][MONSTER_RECORDS_MOVED];
    unsigned long long session;
    int captured, showing, action;
    const char *labels[3];
} TestFieldReport;

static TestFieldReport *fieldReport;

// Drop the buffers with the final snapshot, including on a game-start transition.
static void resetTestFieldReport(void) {
    if (fieldReport && !fieldReport->showing) free(fieldReport);
    fieldReport = NULL;
}

// Use the game's own participant writer and reader with a private, short-lived file.
static int captureTestFieldReport(int after) {
    if (!fieldReport || !testField.open || fieldReport->session != testFieldLife.session ||
        !testFieldLife.active || testFieldLife.failed || testFieldLife.pending || testFieldLife.retiring ||
        testFieldLife.thread != GetCurrentThreadId() || G32(RVA_BATTLE_X) != testField.x ||
        G32(RVA_BATTLE_Y) != testField.y || G32(RVA_BATTLE_PLAYER_A) != 0 ||
        G32(RVA_BATTLE_PLAYER_B) != TEST_BATTLE_ENEMY_PLAYER || G32(RVA_ACTIVE_PLAYER) != 0 ||
        tableRecords(TABLE_MONSTER) > MONSTER_RECORDS_MOVED ||
        G32(RVA_MONSTER_COUNT) >= tableRecords(TABLE_MONSTER) || G32(RVA_MONSTER_COUNT) < 0) return 0;
    char file[MAX_PATH];
    const char *dir = (const char *)GAME_PTR(RVA_TEMP_DIR);
    if (!*dir || strlen(dir) >= MAX_PATH - 14 || !GetTempFileNameA(dir, "tfr", 0, file)) return 0;
    long long *counter = (long long *)GAME_PTR(RVA_FILE_BYTES_WRITTEN);
    long long saved = *counter;
    GAME_FN(void (*)(const char *), RVA_SAVE_PART_STATS)(file);
    long long written = *counter - saved;
    *counter = saved;
    HANDLE read = CreateFileA(file, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    int ok = 0;
    if (read != INVALID_HANDLE_VALUE) {
        LARGE_INTEGER size;
        DWORD header[2], n;
        short end;
        if (GetFileSizeEx(read, &size) && size.QuadPart == written && written >= 10 &&
            (written - 10) % PART_STATS_RECORD_SIZE == 0 &&
            ReadFile(read, header, sizeof header, &n, NULL) && n == sizeof header &&
            header[0] == PART_STATS_MAGIC && header[1] == PART_STATS_VERSION_MAX &&
            SetFilePointer(read, -2, NULL, FILE_END) != INVALID_SET_FILE_POINTER &&
            ReadFile(read, &end, sizeof end, &n, NULL) && n == sizeof end && end == -1) {
            int (*v)[MONSTER_RECORDS_MOVED] = fieldReport->values;
            typedef void (*ReadStats)(const char *, int *, int *, int *, int *, int *, int *);
            GAME_FN(ReadStats, RVA_LOAD_PART_STATS)(file, v[after], v[2 + after], v[4 + after], v[6 + after],
                                                   after ? NULL : v[8], after ? NULL : v[9]);
            ok = 1;
        }
        CloseHandle(read);
    }
    writeLog("test_field_report", "session=%llu after=%d bytes=%lld verified=%d", fieldReport->session, after, written, ok);
    return DeleteFileA(file) && ok && fieldReport->session == testFieldLife.session;
}

// Capture only on an explicit request from the owner.
static void beginTestFieldReport(void) {
    if (!TEST_FIELD_VERIFIED_WINDOWS_ABI || !testField.editor || testField.activePlayer >= 0) return;
    fieldReport = calloc(1, sizeof *fieldReport);
    if (!fieldReport) return;
    fieldReport->session = testFieldLife.session;
    if (!captureTestFieldReport(0)) resetTestFieldReport();
}

// A missing capture must never make the caller run a completed fight twice.
static int finishTestFieldReport(lua_State *L) {
    lua_pushboolean(L, 1);
    if (!testFieldFinal.captured || !captureTestFieldReport(1)) {
        resetTestFieldReport();
        lua_pushnil(L);
        lua_pushliteral(L, "report_unavailable");
        return 3;
    }
    fieldReport->captured = 1;
    lua_pushinteger(L, (lua_Integer)fieldReport->session);
    return 2;
}

// Keep action IDs outside the native dialog's Back and Messages choices.
#define TEST_REPORT_ACTION  10001

// Append caller-provided buttons to the existing native footer.
TEST_FIELD_PRESERVE_ALL static void testFieldReportLayout(int layout, float x, float y) {
    if (fieldReport && fieldReport->showing && GetCurrentThreadId() == testFieldLife.thread)
        for (int i = 0; i < 3 && fieldReport->labels[i]; i++)
            luaApi->ui->text(TEST_REPORT_ACTION + i, fieldReport->labels[i]);
    GAME_FN(void (*)(int, float, float), RVA_LAYOUT_PASS)(layout, x, y);
}

// Close the native screen normally before returning an action to Lua.
static int testFieldReportWait(int block, int mode) {
    int id = GAME_FN(WaitForClickFn, RVA_WAIT_FOR_CLICK)(block, mode);
    if (fieldReport && fieldReport->showing && GetCurrentThreadId() == testFieldLife.thread &&
        id >= TEST_REPORT_ACTION && id < TEST_REPORT_ACTION + 3 && fieldReport->labels[id - TEST_REPORT_ACTION]) {
        fieldReport->action = id - TEST_REPORT_ACTION + 1;
        return 1;
    }
    return id;
}

static TestFieldCall reportLayoutCall = {RVA_BATTLE_STATS_LAYOUT_CALL, RVA_LAYOUT_PASS, (void *)testFieldReportLayout, "test_report_layout", NULL, 0};
static TestFieldCall reportWaitCall = {RVA_BATTLE_STATS_WAIT_CALL, RVA_WAIT_FOR_CLICK, (void *)testFieldReportWait, "test_report_wait", NULL, 0};

// Show only the owner's current report and keep campaign message actions unavailable.
static int lShowTestFieldReport(lua_State *L) {
    const char *call = "coe5.showTestFieldReport";
    checkLuaMainThread(L, call);
    LuaScript *script = checkLuaScript(L);
    const char *reason = testFieldFinalReadProblem(script);
    lua_Integer session = 0;
    if (!reason && (!testFieldReportEnabled() || !fieldReport || !fieldReport->captured || !readTestFieldInteger(L, 1, &session) ||
        session <= 0 || (unsigned long long)session != fieldReport->session || fieldReport->session != testFieldLife.session))
        reason = "report_unavailable";
    if (!reason && (fieldReport->showing || battleDrawing || battleWaiting || testField.activePlayer >= 0 ||
        GetCurrentThreadId() != testFieldLife.thread || testFieldLife.depth || testFieldLife.failed ||
        testFieldLife.pending || !testFieldLife.active)) reason = "report_busy";
    const char *labels[3] = {0};
    if (!reason && lua_gettop(L) > 4) reason = "bad_action";
    for (int i = 2; !reason && i <= lua_gettop(L); i++) {
        size_t length = 0;
        const char *label = lua_type(L, i) == LUA_TSTRING ? lua_tolstring(L, i, &length) : NULL;
        if (!label || !length || length > 32 || strlen(label) != length || strpbrk(label, "\n\r\t%")) reason = "bad_action";
        else labels[i - 2] = label;
    }
    if (reason) return refuseTestFieldRead(L, call, reason);
    if (labels[0] && (!pointTestFieldCall(&reportLayoutCall) || !pointTestFieldCall(&reportWaitCall))) {
        if (!restoreTestFieldCall(&reportLayoutCall)) {
            testFieldLife.failed = testFieldLife.pending = 1;
            return refuseTestFieldRead(L, call, "cleanup_unverified");
        }
        return refuseTestFieldRead(L, call, "actions_unavailable");
    }
    TestFieldReport *r = fieldReport;
    memcpy(r->labels, labels, sizeof labels);
    r->showing = 1;
    r->action = 0;
    int (*v)[MONSTER_RECORDS_MOVED] = r->values;
    typedef void (*StatsScreen)(int *, int *, int *, int *, int *, int *, int *, int *, int *, int *, int, int);
    GAME_FN(StatsScreen, RVA_BATTLE_STATS_SCREEN)(v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7], v[8], v[9], -2, -1);
    int restored = restoreTestFieldCall(&reportWaitCall);
    restored = restoreTestFieldCall(&reportLayoutCall) && restored;
    if (r != fieldReport) {
        free(r);
        return refuseTestFieldRead(L, call, "field_changed");
    }
    r->showing = 0;
    memset(r->labels, 0, sizeof r->labels);
    if (!restored) {
        testFieldLife.failed = testFieldLife.pending = 1;
        return refuseTestFieldRead(L, call, "cleanup_unverified");
    }
    lua_pushinteger(L, r->action);
    return 1;
}
