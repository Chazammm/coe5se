// ---- The title screen's CoE5SE version line ----------------------------------------------------------
#pragma once
#include "coe5se_version.h"

#define TITLE_VERSION_TEXT_SIZE 32
#define GAME_VERSION_LINE_X     50.0f
#define GAME_VERSION_LINE_Y     0.0f
#define GAME_VERSION_LINE_SIZE  12.0f
#define GAME_VERSION_LINE_ALPHA 0.5f
#define GUI_FONT_LINE_HEIGHT    1.1f
#define TITLE_VERSION_LINE_GAP  2.0f
static const float GAME_VERSION_LINE_INK[3] = {224 / 255.0f, 210 / 255.0f, 105 / 255.0f};

static int mainMenuFrameWaiting;
static int (*nextMainMenuFrame)(int, int);

static int titleVersionText(const char *version, char *out, size_t size) {
    int n = snprintf(out, size, "CoE5SE %s", version);
    return n < 0 || (size_t)n >= size ? -1 : n;
}

static float titleVersionLineY(float gameY, float gameSize) {
    return gameY + gameSize * GUI_FONT_LINE_HEIGHT + TITLE_VERSION_LINE_GAP;
}

static int titleVersionLineDue(int menuFrameWaiting) {
    return menuFrameWaiting > 0;
}

static void drawUiText(float x, float y, float size, const char *text, float r, float g, float b, float alpha);

static void drawTitleVersionLine(void) {
    if (!titleVersionLineDue(mainMenuFrameWaiting)) return;
    char text[TITLE_VERSION_TEXT_SIZE];
    if (titleVersionText(COE5SE_VERSION, text, sizeof text) < 0) return;
    drawUiText(GAME_VERSION_LINE_X, titleVersionLineY(GAME_VERSION_LINE_Y, GAME_VERSION_LINE_SIZE),
               GAME_VERSION_LINE_SIZE / DRAW_TEXT_SIZE_SCALE, text, GAME_VERSION_LINE_INK[0], GAME_VERSION_LINE_INK[1],
               GAME_VERSION_LINE_INK[2], GAME_VERSION_LINE_ALPHA);
}

static int markMainMenuFrame(int a, int b) {
    mainMenuFrameWaiting++;
    int id = nextMainMenuFrame(a, b);
    mainMenuFrameWaiting--;
    return id;
}

static void installTitleVersionLine(void) {
    char owner[64];
    moduleFileName((void *)markMainMenuFrame, owner, sizeof owner);
    int ok = insertWrap(SITE_MAIN_MENU_WAIT, (void *)markMainMenuFrame, (void **)&nextMainMenuFrame, (WrapPlace){.priority = INT_MIN}, owner, NULL);
    writeInstallLogFields("title_version_line_installed", ok, 1, "version=%s", COE5SE_VERSION);
}
