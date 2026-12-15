#pragma once

// ---- The Mod Settings screen ---------------------------------------------------------------------
typedef struct { char mod[MOD_NAME_MAX], label[80]; int plugin; } ListedMod;

static int drawnBefore(const ModSetting *a, const ModSetting *b) {
    int at = a->under ? a->under->order : a->order, bt = b->under ? b->under->order : b->order;
    if (at != bt) return at < bt;
    if (!a->under != !b->under) return !a->under;
    return a->order < b->order;
}

static int subPageSettings(const char *mod, const char *page, ModSetting ***out, int *capacity) {
    int n = 0;
    for (int i = 0; i < settingCount; i++) {
        ModSetting *s = settings[i];
        if (!s->declared || s->rejected || _stricmp(s->mod, mod) || _stricmp(s->page, page)) continue;
        if (!growList((void **)out, capacity, n + 1, sizeof (*out)[0])) break;
        int k = n++;
        for (; k > 0 && drawnBefore(s, (*out)[k - 1]); k--) (*out)[k] = (*out)[k - 1];
        (*out)[k] = s;
    }
    return n;
}

static int settingsOfModPage(const char *mod, ModSetting ***out, int *capacity) {
    return subPageSettings(mod, "", out, capacity);
}

static int modPagesOf(const char *mod, const ModPage **out) {
    int n = 0;
    for (int i = 0; i < modPageCount && n < SETTING_PAGES_MAX; i++)
        if (!_stricmp(modPages[i].mod, mod)) out[n++] = &modPages[i];
    return n;
}

static void drawPluginRejections(const char *mod, int *open);

// ---- A mod's pages -------------------------------------------------------------------------------
typedef struct {
    int first, count;
    int titleFrom;
    int lines, screens, continued;
    int subPages;
    int page;
} PageBox;

static int layoutPageBoxesOf(ModSetting **page, int count, int subPages, int screenLines, int pageLines, PageBox **boxes,
                             int *capacity) {
    int n = 0;
    const int partMax = pageLines - SETTINGS_BOX_LINES;
    for (int j = 0; j < count;) {
        int isChoice = page[j]->optionCount > 0, boxCount = 1;
        if (!isChoice)
            while (j + boxCount < count && !page[j + boxCount]->optionCount && !page[j + boxCount]->header[0]) boxCount++;
        for (int done = 0; done < boxCount;) {
            if (!growList((void **)boxes, capacity, n + 1, sizeof **boxes)) return n;
            PageBox *b = &(*boxes)[n++];
            memset(b, 0, sizeof *b);
            b->first = j + done;
            b->titleFrom = j;
            b->count = isChoice || boxCount - done <= partMax ? boxCount - done : partMax;
            b->lines = SETTINGS_BOX_LINES + (isChoice ? page[j]->optionCount : b->count);
            b->continued = done > 0;
            done += b->count;
        }
        j += boxCount;
    }
    for (int done = 0; done < subPages;) {
        if (!growList((void **)boxes, capacity, n + 1, sizeof **boxes)) return n;
        PageBox *b = &(*boxes)[n++];
        memset(b, 0, sizeof *b);
        b->first = done;
        b->count = subPages - done <= partMax ? subPages - done : partMax;
        b->lines = SETTINGS_BOX_LINES + b->count;
        b->subPages = 1;
        b->continued = done > 0;
        done += b->count;
    }
    if (screenLines && growList((void **)boxes, capacity, n + 1, sizeof **boxes)) {
        PageBox *b = &(*boxes)[n++];
        memset(b, 0, sizeof *b);
        b->lines = screenLines;
        b->screens = 1;
    }
    int pageNumber = 0, used = 0;
    for (int i = 0; i < n; i++) {
        if (used && used + (*boxes)[i].lines > pageLines) {
            pageNumber++;
            used = 0;
        }
        (*boxes)[i].page = pageNumber;
        used += (*boxes)[i].lines;
    }
    return n;
}

static int layoutPageBoxes(ModSetting **page, int count, int subPages, int screenLines, PageBox **boxes, int *capacity) {
    int n = layoutPageBoxesOf(page, count, subPages, screenLines, SETTINGS_PAGE_LINES, boxes, capacity);
    if (n && (*boxes)[n - 1].page > 0)
        n = layoutPageBoxesOf(page, count, subPages, screenLines, SETTINGS_PAGE_LINES - SETTINGS_PAGE_BUTTON_LINES, boxes,
                              capacity);
    return n;
}

#define SETTING_SHOWN_TEXT_MAX 256

static void keySettingLine(const ModSetting *s, int value, char *out, size_t size) {
    char label[SETTING_SHOWN_TEXT_MAX], key[KEY_SHOWN_NAME_SIZE];
    keyValueShownName(value, key, sizeof key);
    formatLookedUp(out, size, "%s: %s", translateText(s->label, label, sizeof label), key);
}

static void continuedTitle(const char *head, char *out, size_t size) {
    char shown[SETTING_SHOWN_TEXT_MAX];
    formatLookedUp(out, size, "%s (continued)", translateText(head, shown, sizeof shown));
}

static void modPageTitle(const char *mod, const char *page, int pageNumber, int pages, char *out, size_t size) {
    char modShown[SETTING_SHOWN_TEXT_MAX], pageShown[SETTING_SHOWN_TEXT_MAX], head[2 * SETTING_SHOWN_TEXT_MAX];
    translateText(mod, modShown, sizeof modShown);
    if (page) formatLookedUp(head, sizeof head, "%s: %s", modShown, translateText(page, pageShown, sizeof pageShown));
    else snprintf(head, sizeof head, "%s", modShown);
    size_t n = 0;
    out[0] = '\0';
    if (pages > 1) formatLookedUp(out, size, "%s, page %d of %d", head, pageNumber + 1, pages);
    else appendText(out, size, &n, "%s", head);
    endAtWholeLetter(out, size);
    noteTextLookedUp(out, size);
}

static void screenBeginLookedUp(const char *title) {
    char cut[SCREEN_TITLE_TEXT_SIZE];
    screenBegin();
    size_t n = textCutLength(title, SCREEN_TITLE_TEXT_SIZE - 1);
    memcpy(cut, title, n);
    cut[n] = '\0';
    CALL_WITH_TEXT_LOOKED_UP(GAME_FN(void (*)(FMT_ARGS), RVA_SCREEN_TITLE)("%s", cut));
    screenWidth(setupScreenWidth());
}

#ifdef __APPLE__
static void gridRowOpen(void) { rowBegin(1); }
static void gridRowClose(void) { rowBegin(0); }
static void gridColumn(float x) { columnX(x); }
#else
static void gridRowOpen(void) { GAME_FN(void (*)(int), RVA_ROW_BEGIN)(0); }
static void gridRowClose(void) { GAME_FN(void (*)(int), RVA_ROW_BEGIN)(1); }
static void gridColumn(float x) { GAME_FN(void (*)(float), RVA_COLUMN_X)(x); }
#endif

static void greyedButton(int id, const char *text) {
    GAME_FN(void (*)(int, float, float, float, float, FMT_ARGS), RVA_BUTTON_CORE)(id, -1.0f, -1.0f, -1.0f, 0.5f, "%s", text);
}
static void greyedButtonAsIs(int id, const char *text) { CALL_WITH_TEXT_LOOKED_UP(greyedButton(id, text)); }

#define TREE_DIM_ALPHA 0.42f

static void greyedCheckbox(int *value, const char *label) {
    int before = G32(RVA_LAYOUT_LAST);
    checkbox(CHECKBOX_ID_GREYED, value, label);
    int last = G32(RVA_LAYOUT_LAST);
    if (last < 0 || last == before) return;
    unsigned char *e = GAME_PTR(RVA_LAYOUT_TABLE) + (size_t)last * LAYOUT_STRIDE;
    LAYOUT_ID(e) = CHECKBOX_ID_OFF;
    LAYOUT_F(e, LAYOUT_ELEMENT_COLOUR + 3 * sizeof(float)) = GF(RVA_TEXT_COLOUR + 3 * sizeof(float)) * TREE_DIM_ALPHA;
}

#define SETTING_UNDER_INDENT 20.0f

// ---- The tree: an on/off setting and the settings under it (rule 10) ----------------------------------
#define TREE_ROWS_MAX 64
typedef struct {
    int parent;
    int on;
    int last;
    const int *value;
    int id;
    char text[SETTING_SHOWN_TEXT_MAX];
} TreeRow;
static TreeRow treeRows[TREE_ROWS_MAX];
static int treeRowCount;
static int settingsPageWaiting;

static float uiScaleX(void);
static void drawUiRect(float x, float y, float w, float h, float r, float g, float b, float alpha);
static void drawUiLine(float x1, float y1, float x2, float y2, float r, float g, float b, float alpha, float width);
static void drawUiText(float x, float y, float size, const char *text, float r, float g, float b, float alpha);
static void drawUiHalfDisc(float x, float y, float radius, int facing, float r, float g, float b, float alpha);
static void drawUiQuarterRing(float x, float y, float radius, float from, float width, float r, float g, float b, float alpha);
static double measureUiText(const char *text, float size);

static void noteTreeRow(const ModSetting *s, const ModSetting *next, int j, int greyed, const char *line) {
    int parent = next && next->under == s;
    if ((!parent && !s->under) || treeRowCount >= TREE_ROWS_MAX) return;
    TreeRow *r = &treeRows[treeRowCount++];
    memset(r, 0, sizeof *r);
    r->parent = parent;
    r->on = s->value != 0;
    r->last = !parent && !(next && next->under == s->under);
    if (s->isKey) {
        r->id = greyed ? 0 : ID_KEY + j;
        snprintf(r->text, sizeof r->text, "%s", line);
    } else {
        r->value = &s->value;
    }
}

static const unsigned char *findTreeElement(const TreeRow *r) {
    const unsigned char *table = GAME_PTR(RVA_GUI_TABLE);
    for (int i = 0, last = G32(RVA_GUI_LAST_SLOT); i <= last; i++) {
        const unsigned char *e = table + (size_t)i * GUI_STRIDE;
        float h;
        memcpy(&h, e + GUI_ELEMENT_HEIGHT, sizeof h);
        if (!(h > 0)) continue;
        if (r->value) {
            const int *value;
            memcpy(&value, e + GUI_ELEMENT_VALUE, sizeof value);
            if (*(const short *)(e + GUI_ELEMENT_KIND) == GUI_KIND_CHECKBOX && value == r->value) return e;
        } else if (r->id ? *(const int *)e == r->id : *(const char *const *)(e + GUI_ELEMENT_LABEL) &&
                                                       !strcmp(*(const char *const *)(e + GUI_ELEMENT_LABEL), r->text)) {
            return e;
        }
    }
    return NULL;
}

#define TREE_BOX_CENTRE   5.0f
#define TREE_STUB_GAP     3.0f
#define TREE_CORNER       4.0f
#define TREE_CORNER_FROM  3.14159265f
#define TREE_LINE_WIDTH   1.6f
#define TREE_PILL_INSET   3.0f
#define TREE_PILL_TEXT    13.0f
#define TREE_PILL_HEIGHT  15.0f
#define TREE_PILL_PAD     6.0f
static const float TREE_LINE_COLOUR[4] = {96 / 255.0f, 70 / 255.0f, 24 / 255.0f, 0.85f};
static const float TREE_PILL_ON[3] = {75 / 255.0f, 106 / 255.0f, 42 / 255.0f}, TREE_PILL_ON_INK[3] = {238 / 255.0f, 242 / 255.0f, 226 / 255.0f};
static const float TREE_PILL_OFF[3] = {119 / 255.0f, 112 / 255.0f, 95 / 255.0f}, TREE_PILL_OFF_INK[3] = {236 / 255.0f, 229 / 255.0f, 210 / 255.0f};

static void drawTreePill(float right, float mid, int on) {
    const char *text = on ? "\xE2\x97\x8F On" : "\xE2\x97\x8B Off";
    const float *face = on ? TREE_PILL_ON : TREE_PILL_OFF, *ink = on ? TREE_PILL_ON_INK : TREE_PILL_OFF_INK;
    double width = measureUiText(text, TREE_PILL_TEXT);
    float h = TREE_PILL_HEIGHT, radius = h / 2, w = (float)(width < 0 ? 0 : width) + 2 * TREE_PILL_PAD, x = right - w, y = mid - h / 2;
    drawUiRect(x + radius, y, w - 2 * radius, h, face[0], face[1], face[2], 1.0f);
    drawUiHalfDisc(x + radius, mid, radius, -1, face[0], face[1], face[2], 1.0f);
    drawUiHalfDisc(x + w - radius, mid, radius, 1, face[0], face[1], face[2], 1.0f);
    drawUiText(x + TREE_PILL_PAD, y + (h - TREE_PILL_TEXT) / 2 + 1.5f, TREE_PILL_TEXT, text, ink[0], ink[1], ink[2], 1.0f);
}

static void drawSettingsTrees(void) {
    if (settingsPageWaiting <= 0 || !treeRowCount) return;
    const float *ink = TREE_LINE_COLOUR, width = TREE_LINE_WIDTH * uiScaleX(), half = TREE_LINE_WIDTH / 2;
    for (int i = 0; i < treeRowCount; i++) {
        if (!treeRows[i].parent) continue;
        const unsigned char *p = findTreeElement(&treeRows[i]);
        if (!p) continue;
        float px, py, ph, alpha = ink[3];
        memcpy(&px, p + 4, 4), memcpy(&py, p + GUI_ELEMENT_Y, 4), memcpy(&ph, p + GUI_ELEMENT_HEIGHT, 4);
        drawTreePill((float)G32(RVA_SCREEN_W) - px - TREE_PILL_INSET, py + ph / 2, treeRows[i].on);
        float lineX = px + TREE_BOX_CENTRE, bottom = py;
        for (int k = i + 1; k < treeRowCount && !treeRows[k].parent; k++) {
            const unsigned char *c = findTreeElement(&treeRows[k]);
            if (!c) continue;
            float cx, cy, ch;
            memcpy(&cx, c + 4, 4), memcpy(&cy, c + GUI_ELEMENT_Y, 4), memcpy(&ch, c + GUI_ELEMENT_HEIGHT, 4);
            float mid = cy + ch / 2, end = cx - TREE_STUB_GAP;
            if (treeRows[k].last) {
                bottom = mid + TREE_CORNER;
                drawUiQuarterRing(lineX + TREE_CORNER, mid + TREE_CORNER, TREE_CORNER, TREE_CORNER_FROM, width, ink[0], ink[1], ink[2], alpha);
                drawUiLine(lineX + TREE_CORNER, mid, end, mid, ink[0], ink[1], ink[2], alpha, width);
                break;
            }
            bottom = mid;
            drawUiLine(lineX + half, mid, end, mid, ink[0], ink[1], ink[2], alpha, width);
        }
        if (bottom < py) drawUiLine(lineX, py, lineX, bottom, ink[0], ink[1], ink[2], alpha, width);
    }
}

static void drawPageBoxes(ModSetting **page, const ModPage *const *subPages, const PageBox *boxes, int boxCount, int pageNumber,
                          int plugin) {
    char title[SETTING_SHOWN_TEXT_MAX], line[SETTING_SHOWN_TEXT_MAX];
    treeRowCount = 0;
    for (int i = 0; i < boxCount; i++) {
        const PageBox *b = &boxes[i];
        if (b->page != pageNumber) continue;
        if (b->screens) {
            if (plugin >= 0) api->settingsPluginDraw(plugin);
            continue;
        }
        if (b->subPages) {
            if (!subPages) continue;
            api->ui->sectionBegin(b->continued ? "Pages (continued)" : "Pages");
            for (int k = b->first; k < b->first + b->count; k++) api->ui->text(ID_SUBPAGE + k, subPages[k]->label);
            api->ui->sectionEnd();
            continue;
        }
        ModSetting *first = page[b->first];
        if (first->optionCount) {
            api->ui->sectionBegin(first->label);
            for (int k = 0; k < first->optionCount; k++) {
                api->ui->choice(ID_CHOICE + b->first * SETTING_OPTIONS_MAX + k, first->value == k, first->options[k]);
                if (first->optionTips[k][0]) api->ui->tooltip(first->optionTips[k]);
            }
            api->ui->sectionEnd();
            continue;
        }
        const char *head = page[b->titleFrom]->header[0] ? page[b->titleFrom]->header : "Settings";
        if (b->continued) continuedTitle(head, title, sizeof title);
        api->ui->sectionBegin(b->continued ? title : head);
        for (int j = b->first; j < b->first + b->count; j++) {
            ModSetting *s = page[j];
            int greyed = settingGreyed(s);
            if (s->under) {
                gridRowOpen();
                gridColumn(SETTING_UNDER_INDENT);
            }
            line[0] = '\0';
            if (s->isKey) {
                keySettingLine(s, s->value, line, sizeof line);
                if (s->fixed || greyed) greyedButtonAsIs(0, line);
                else textButtonAsIs(ID_KEY + j, line);
            } else if (greyed) {
                greyedCheckbox(&s->value, s->label);
            } else {
                api->ui->checkbox(ID_ONOFF + j, &s->value, s->label);
            }
            if (s->tip[0]) api->ui->tooltip(s->tip);
            if (s->under) gridRowClose();
            noteTreeRow(s, j + 1 < b->first + b->count ? page[j + 1] : NULL, j, greyed, line);
        }
        api->ui->sectionEnd();
    }
}

static void drawIniSettings(ModSetting **page, int count) {
    static PageBox *boxes;
    static int capacity;
    int boxCount = layoutPageBoxes(page, count, 0, 0, &boxes, &capacity);
    for (int i = 0; i < boxCount; i++) boxes[i].page = 0;
    drawPageBoxes(page, NULL, boxes, boxCount, 0, -1);
}

// ---- The key list --------------------------------------------------------------------------------
#define PICK_WIDTH       460.0f
#define PICK_ID_BACK     9
#define PICK_ID_NONE     7
#define PICK_ID_DEFAULT  8
#define PICK_ID_TAB      20
#define PICK_ID_KEY      100
#define PICK_KEYS_MAX    160

typedef struct { int id; char text[KEY_SHOWN_NAME_SIZE]; int selected; const char *tip; } PickItem;

static void drawPickGrid(const PickItem *items, int count, int columns, float width) {
    char text[KEY_SHOWN_NAME_SIZE + 2];
    for (int i = 0; i < count; i += columns) {
        gridRowOpen();
        for (int c = 0; c < columns && i + c < count; c++) {
            const PickItem *item = &items[i + c];
            snprintf(text, sizeof text, item->selected ? "[%s]" : "%s", item->text);
            noteTextLookedUp(text, sizeof text);
            gridColumn(width * (float)c);
            if (item->tip) {
                greyedButtonAsIs(item->id, text);
                tooltipAsIs(item->tip);
            } else {
                textButtonAsIs(item->id, text);
            }
        }
        gridRowClose();
    }
}

static int pickKeyList(int modifier, int *keys, int groupEnd[3]) {
    int n = 0;
    for (int c = 'a'; c <= 'z'; c++) keys[n++] = modifier + c;
    if (!modifier)
        for (int c = 'A'; c <= 'Z'; c++) keys[n++] = c;
    groupEnd[0] = n;
    if (modifier != KEY_CTRL_SHIFT)
        for (int c = '!'; c < 127; c++)
            if (!isalpha(c) && keyValueIsValid(modifier + c)) keys[n++] = modifier + c;
    groupEnd[1] = n;
    if (modifier != KEY_CTRL_SHIFT)
        for (int i = 0; i < KEY_NAME_COUNT; i++)
            if (KEY_NAMES[i].key != KEY_ESC && keyValueIsValid(modifier + KEY_NAMES[i].key)) keys[n++] = modifier + KEY_NAMES[i].key;
    groupEnd[2] = n;
    return n;
}

static void keyHeldTip(const ModSetting *holder, char *out, size_t size) {
    char label[SETTING_SHOWN_TEXT_MAX];
    translateText(holder->label, label, sizeof label);
    if (holder->fixed) formatLookedUp(out, size, "Used by %s, which can't change", label);
    else formatLookedUp(out, size, "Used by %s", label);
}

static int askKeyMove(ModSetting *holder, const ModSetting *s, int key) {
    char name[KEY_SHOWN_NAME_SIZE], text[1200], held[SETTING_SHOWN_TEXT_MAX], wanted[SETTING_SHOWN_TEXT_MAX];
    keyValueShownName(key, name, sizeof name);
    translateText(holder->label, held, sizeof held);
    writeLog("setting_key_held", "mod=%s name=%s key=%d fixed=%d", holder->mod, holder->name, key, holder->fixed);
    if (holder->fixed) {
        formatLookedUp(text, sizeof text, "%s reserved for %s.", name, held);
        messageBox("CoE5SE: Key in use", text, "Back", "", 0, ESCAPE_KEY(), 0);
        return 0;
    }
    formatLookedUp(text, sizeof text, "Assigned to \"%s\": %s.\nReassign to \"%s\"?\nOld binding will be cleared.", held, name,
                   translateText(s->label, wanted, sizeof wanted));
    if (messageBox("CoE5SE: Key in use", text, "Reassign key", "Back", 0, 0, ESCAPE_KEY()) != 1) return 0;
    holder->value = KEY_NONE;
    saveValue(holder);
    writeLog("setting_key_moved", "mod=%s name=%s from=%s key=%d", s->mod, s->name, holder->name, key);
    return 1;
}

static int keyPickerScreen(const ModSetting *s) {
    static const int MODIFIERS[4] = {0, KEY_CTRL, KEY_ALT, KEY_CTRL_SHIFT};
    static const char *const TAB_NAMES[4] = {"No modifier", "ctrl", "alt", "ctrl+shift"};
    static const char *const GROUP_TITLES[3] = {"Letters", "Digits and punctuation", "Other keys"};
    static const struct { int columns; float width; } GROUP_GRID[3] = {{13, 34.0f}, {13, 34.0f}, {7, 64.0f}};
    int tab = 0, keys[PICK_KEYS_MAX], groupEnd[3];
    for (int t = 0; t < 4; t++)
        if (s->value != KEY_NONE && keyModifier(s->value) == MODIFIERS[t]) tab = t;
    PickItem items[PICK_KEYS_MAX];
    static char tips[PICK_KEYS_MAX][SETTING_SHOWN_TEXT_MAX];
    char now[KEY_SHOWN_NAME_SIZE], line[SETTING_SHOWN_TEXT_MAX], defaultTip[SETTING_SHOWN_TEXT_MAX];
    for (;;) {
        int count = pickKeyList(MODIFIERS[tab], keys, groupEnd);
        uiScreenBegin(s->label);
        screenWidth(PICK_WIDTH);
        keyValueShownName(s->value, now, sizeof now);
        api->ui->sectionBegin(formatLookedUp(line, sizeof line, "Now: %s", now));
        char defaultName[KEY_SHOWN_NAME_SIZE];
        keyValueShownName(s->defaultValue, defaultName, sizeof defaultName);
        textButtonAsIs(0, formatLookedUp(line, sizeof line, "The mod's default is %s. Pick a key, or Back to keep this one.", defaultName));
        api->ui->text(0, "A greyed key is used by another line. Point at it to see which.");
        PickItem tabs[4];
        for (int t = 0; t < 4; t++) {
            tabs[t].id = PICK_ID_TAB + t;
            tabs[t].selected = t == tab;
            tabs[t].tip = NULL;
            translateText(TAB_NAMES[t], tabs[t].text, sizeof tabs[t].text);
        }
        drawPickGrid(tabs, 4, 4, 100.0f);
        api->ui->sectionEnd();
        for (int g = 0, from = 0; g < 3; from = groupEnd[g++]) {
            if (groupEnd[g] == from) continue;
            for (int i = from; i < groupEnd[g]; i++) {
                items[i].id = PICK_ID_KEY + i;
                items[i].selected = keys[i] == s->value;
                const ModSetting *holder = keyHolder(s, keys[i]);
                if (holder) keyHeldTip(holder, tips[i], sizeof tips[i]);
                items[i].tip = holder ? tips[i] : NULL;
                keyValueShownName(MODIFIERS[tab] ? keyBase(keys[i]) : keys[i], items[i].text, sizeof items[i].text);
            }
            api->ui->sectionBegin(GROUP_TITLES[g]);
            drawPickGrid(items + from, groupEnd[g] - from, GROUP_GRID[g].columns, GROUP_GRID[g].width);
            api->ui->sectionEnd();
        }
        api->ui->buttonRow();
        api->ui->text(PICK_ID_NONE, "No key");
        api->ui->tooltip("The setting has no key.");
        const ModSetting *defaultHolder = keyHolder(s, s->defaultValue);
        if (defaultHolder) {
            keyHeldTip(defaultHolder, defaultTip, sizeof defaultTip);
            greyedButton(PICK_ID_DEFAULT, "Default");
            tooltipAsIs(defaultTip);
        } else {
            api->ui->text(PICK_ID_DEFAULT, "Default");
            api->ui->tooltip("The mod's default key.");
        }
        api->ui->text(PICK_ID_BACK, "Back");
        api->ui->bindKey(PICK_ID_BACK, UI_KEY_ESCAPE);
        int id = api->ui->wait();
        if (id == PICK_ID_BACK) return -1;
        if (id == PICK_ID_NONE) return KEY_NONE;
        if (id >= PICK_ID_TAB && id < PICK_ID_TAB + 4) tab = id - PICK_ID_TAB;
        int picked = id == PICK_ID_DEFAULT ? s->defaultValue : id >= PICK_ID_KEY && id < PICK_ID_KEY + count ? keys[id - PICK_ID_KEY] : -1;
        if (picked < 0) continue;
        ModSetting *holder = keyHolder(s, picked);
        if (!holder || askKeyMove(holder, s, picked)) return picked;
    }
}

static int clickIniSetting(int id, ModSetting **page, int count) {
    if (id >= ID_ONOFF && id < ID_ONOFF + count && !page[id - ID_ONOFF]->optionCount && !page[id - ID_ONOFF]->isKey &&
        !settingGreyed(page[id - ID_ONOFF])) {
        saveValue(page[id - ID_ONOFF]);
        return 1;
    }
    if (id >= ID_CHOICE && id < ID_CHOICE + count * SETTING_OPTIONS_MAX) {
        ModSetting *s = page[(id - ID_CHOICE) / SETTING_OPTIONS_MAX];
        int k = (id - ID_CHOICE) % SETTING_OPTIONS_MAX;
        if (k >= s->optionCount) return 0;
        s->value = k;
        saveValue(s);
        return 1;
    }
    if (id >= ID_KEY && id < ID_KEY + count && page[id - ID_KEY]->isKey && !settingGreyed(page[id - ID_KEY])) {
        ModSetting *s = page[id - ID_KEY];
        int picked = keyPickerScreen(s);
        if (picked < 0 || picked == s->value) return 1;
        s->value = picked;
        saveValue(s);
        return 1;
    }
    return 0;
}

static void drawLeftOut(const char *mod) {
    int open = 0;
    char tip[400];
    for (int i = 0; i < badLineCount; i++) {
        if (_stricmp(badLines[i].mod, mod)) continue;
        if (!open) { api->ui->sectionBegin("Settings left out"); open = 1; }
        api->ui->text(0, badLines[i].text);
        snprintf(tip, sizeof tip, "%s\n\nIn %.87s. Read again on leaving the Mods screen.",
                 badLines[i].source, badLines[i].file);
        api->ui->tooltip(tip);
    }
    drawPluginRejections(mod, &open);
    if (open) api->ui->sectionEnd();
}

static int resettableSettings(const char *mod, int *count) {
    int changed = 0;
    *count = 0;
    for (int i = 0; i < settingCount; i++) {
        const ModSetting *s = settings[i];
        if (!s->declared || s->rejected || s->fixed || _stricmp(s->mod, mod)) continue;
        (*count)++;
        changed += s->value != s->defaultValue;
    }
    return changed;
}

static void resetModToDefaults(const char *mod) {
    int changed = 0;
    for (int i = 0; i < settingCount; i++) {
        ModSetting *s = settings[i];
        if (!s->declared || s->rejected || s->fixed || _stricmp(s->mod, mod)) continue;
        changed += s->value != s->defaultValue;
        s->value = s->defaultValue;
        forgetValue(s);
    }
    writeLog("settings_reset", "mod=%s changed=%d", mod, changed);
    resolveKeyConflicts(mod);
    refreshSettingReads();
}

static void drawResetButton(const char *mod) {
    int count;
    if (!resettableSettings(mod, &count)) {
        if (!count) return;
        greyedButton(0, "Reset to defaults");
        api->ui->tooltip("Every setting is already at its default.");
        return;
    }
    api->ui->text(ID_RESET, "Reset to defaults");
    api->ui->tooltip("Sets every setting of this mod, on all its pages, back to the mod's default.");
}

static void clickResetButton(const ListedMod *m) {
    int count;
    if (!resettableSettings(m->mod, &count)) return;
    char text[2 * SETTING_SHOWN_TEXT_MAX], label[SETTING_SHOWN_TEXT_MAX];
    formatLookedUp(text, sizeof text, "Reset to defaults: %s?", translateText(m->label, label, sizeof label));
    if (messageBox("CoE5SE: Reset to defaults", text, "Yes", "No", 0, 0, 0) == 1) resetModToDefaults(m->mod);
}

static void modScreen(const ListedMod *m, const char *subPage) {
    static ModSetting **page;
    static PageBox *boxes;
    static int pageCapacity, boxCapacity;
    const ModPage *subPages[SETTING_PAGES_MAX];
    int pageNumber = 0;
    char title[SCREEN_TITLE_TEXT_SIZE * 4];
    for (;;) {
        finishReading();
        const ModPage *open = subPage ? findModPage(m->mod, subPage) : NULL;
        if (subPage && !open) return;
        int count = subPageSettings(m->mod, subPage ? subPage : "", &page, &pageCapacity);
        int subCount = subPage ? 0 : modPagesOf(m->mod, subPages);
        int screenLines = !subPage && m->plugin >= 0 ? pluginPageLines(m->mod) : 0;
        int boxCount = layoutPageBoxes(page, count, subCount, screenLines, &boxes, &boxCapacity);
        int pages = boxCount ? boxes[boxCount - 1].page + 1 : 1;
        if (pageNumber >= pages) pageNumber = pages - 1;
        modPageTitle(m->label, open ? open->label : NULL, pageNumber, pages, title, sizeof title);
        screenBeginLookedUp(title);
        if (pageNumber == 0 && !subPage) drawLeftOut(m->mod);
        drawPageBoxes(page, subPages, boxes, boxCount, pageNumber, subPage ? -1 : m->plugin);
        api->ui->buttonRow();
        if (pageNumber > 0) {
            api->ui->text(ID_PAGE_PREV, "Previous page");
            bindHotkey(ID_PAGE_PREV, KEY_PAGE_UP);
        }
        if (pageNumber < pages - 1) {
            api->ui->text(ID_PAGE_NEXT, "Next page");
            bindHotkey(ID_PAGE_NEXT, KEY_PAGE_DOWN);
        }
        if (!subPage) drawResetButton(m->mod);
        api->ui->text(ID_MS_BACK, "Back");
        api->ui->bindKey(ID_MS_BACK, UI_KEY_ESCAPE);
        settingsPageWaiting++;
        int id = api->ui->wait();
        settingsPageWaiting--;
        if (id == ID_MS_BACK) return;
        if (id == ID_RESET && !subPage) clickResetButton(m);
        else if (id == ID_PAGE_PREV && pageNumber > 0) pageNumber--;
        else if (id == ID_PAGE_NEXT && pageNumber < pages - 1) pageNumber++;
        else if (id >= ID_SUBPAGE && id < ID_SUBPAGE + subCount) {
            char name[SETTING_NAME_MAX + 1];
            snprintf(name, sizeof name, "%s", subPages[id - ID_SUBPAGE]->name);
            modScreen(m, name);
        } else if (id && !clickIniSetting(id, page, count) && !subPage) {
            api->settingsPluginClick(id);
        }
    }
}

static ListedMod *listedRow(ListedMod **list, int *count, int *capacity, const char *mod) {
    for (int k = 0; k < *count; k++)
        if (!_stricmp((*list)[k].mod, mod)) return &(*list)[k];
    if (!growList((void **)list, capacity, *count + 1, sizeof (*list)[0])) return NULL;
    ListedMod *row = &(*list)[(*count)++];
    snprintf(row->mod, sizeof row->mod, "%s", mod);
    modDisplayName(mod, row->label, sizeof row->label);
    row->plugin = -1;
    return row;
}

static int listMods(ListedMod **list, int *capacity) {
    finishReading();
    int count = 0;
    if (!growList((void **)list, capacity, 1, sizeof (*list)[0])) return 0;
    snprintf((*list)[0].mod, sizeof (*list)[0].mod, "CoE5SE");
    snprintf((*list)[0].label, sizeof (*list)[0].label, "CoE5SE");
    (*list)[0].plugin = -2;
    count = 1;
    for (int i = 0; i < settingCount; i++)
        if (settings[i]->declared && modEnabledByName(settings[i]->mod)) listedRow(list, &count, capacity, settings[i]->mod);
    for (int i = 0; i < badLineCount; i++)
        if (modEnabledByName(badLines[i].mod)) listedRow(list, &count, capacity, badLines[i].mod);
    int plugins = api->settingsPluginCount();
    for (int p = 0; p < plugins; p++) {
        ListedMod *row = listedRow(list, &count, capacity, api->settingsPluginName(p));
        if (row && row->plugin != -2) row->plugin = p;
    }
    for (int a = 2; a < count; a++)
        for (int b = a; b > 1 && _stricmp((*list)[b - 1].label, (*list)[b].label) > 0; b--) {
            ListedMod t = (*list)[b];
            (*list)[b] = (*list)[b - 1];
            (*list)[b - 1] = t;
        }
    return count;
}

static void offerRestartForSettings(void) {
    int changed = 0;
    for (int i = 0; i < settingCount; i++) {
        const ModSetting *s = settings[i];
        if (s->restart && s->declared && !s->rejected && s->value != s->launchValue && s->value != s->promptedValue &&
            modEnabledByName(s->mod))
            changed++;
    }
    if (!changed) return;
    writeLog("settings_need_restart", "count=%d", changed);
    if (messageBox("CoE5SE: Restart needed", "Setting changed. Takes effect after restart.\nRestart now?", "Yes", "No", 0, 0,
                   0) == 1)
        relaunchGame("setting_needs_restart");
    for (int i = 0; i < settingCount; i++) settings[i]->promptedValue = settings[i]->value;
}

static void settingsScreen(void) {
    static ListedMod *list;
    static int capacity;
    for (;;) {
        int count = listMods(&list, &capacity);
        api->ui->screenBegin("Mod Settings");
        api->ui->listBegin();
        for (int k = 0; k < count; k++) api->ui->listRow(ID_MOD + k, list[k].label);
        api->ui->listEnd();
        api->ui->buttonRow();
        api->ui->text(ID_MS_BACK, "Back");
        api->ui->bindKey(ID_MS_BACK, UI_KEY_ESCAPE);
        int id = api->ui->wait();
        if (id == ID_MOD) coe5sePageScreen();
        else if (id > ID_MOD && id < ID_MOD + count) {
            ListedMod row = list[id - ID_MOD];
            modScreen(&row, NULL);
            offerRestartForSettings();
        }
        if (id == ID_MS_BACK) return;
    }
}

// ---- The pop-up for local mods -------------------------------------------------------------------
#define POPUP_LINES 16
static unsigned int shownLeftOutHash, checkedLeftOutVersion;

static int appendLeftOut(const char *mod, char *text, size_t size, size_t *n, int *room) {
    int count = 0;
    char label[80];
    modDisplayName(mod, label, sizeof label);
    if (*room > 0) appendText(text, size, n, "\n%s\n", label);
    for (int j = 0; j < badLineCount; j++) {
        if (_stricmp(badLines[j].mod, mod)) continue;
        count++;
        if ((*room)-- > 0) appendText(text, size, n, "%s\n", badLines[j].text);
    }
    for (int j = 0; j < entryCount; j++) {
        if (entries[j]->type != ENTRY_LEFT_OUT || _stricmp(entries[j]->mod, mod)) continue;
        count++;
        if ((*room)-- > 0) appendText(text, size, n, "%s\n", entries[j]->problem);
    }
    return count;
}

static int popupTakesMod(const char *mod, int firstIndex, int inEntries) {
    for (int d = 0; d < (inEntries ? badLineCount : firstIndex); d++)
        if (!_stricmp(badLines[d].mod, mod)) return 0;
    for (int d = 0; inEntries && d < firstIndex; d++)
        if (entries[d]->type == ENTRY_LEFT_OUT && !_stricmp(entries[d]->mod, mod)) return 0;
    return modEnabledByName(mod) && isInLocalModsFolder(mod);
}

static void popupSettingErrors(void) {
    finishReading();
    if (checkedLeftOutVersion == leftOutVersion) return;
    checkedLeftOutVersion = leftOutVersion;
    static char text[POPUP_TEXT_SIZE];
    size_t n = 0;
    int lines = 0, mods = 0, room = POPUP_LINES;
    appendText(text, sizeof text, &n, "Invalid settings left out:\n");
    for (int i = 0; i < badLineCount; i++)
        if (popupTakesMod(badLines[i].mod, i, 0)) {
            lines += appendLeftOut(badLines[i].mod, text, sizeof text, &n, &room);
            mods++;
        }
    for (int i = 0; i < entryCount; i++)
        if (entries[i]->type == ENTRY_LEFT_OUT && popupTakesMod(entries[i]->mod, i, 1)) {
            lines += appendLeftOut(entries[i]->mod, text, sizeof text, &n, &room);
            mods++;
        }
    if (!lines) {
        shownLeftOutHash = 0;
        return;
    }
    if (lines > POPUP_LINES) appendText(text, sizeof text, &n, "...and %d more.\n", lines - POPUP_LINES);
    appendText(text, sizeof text, &n, "\nFull list on each mod's page in Mod Settings.");
    unsigned int hash = 2166136261u;
    for (const char *c = text; *c; c++) hash = (hash ^ (unsigned char)*c) * 16777619u;
    if (hash == shownLeftOutHash) return;
    shownLeftOutHash = hash;
    writeLog("settings_left_out_popup", "mods=%d lines=%d", mods, lines);
    okBox("CoE5SE: Settings left out", text);
}

static void (*nextModsRun)(int);
static void syncLuaScriptsBeforePass(int level);
static void syncLuaScriptsAfterPass(int level);
static void syncLuaScriptsBeforeSaveApplied(int level);
static void finishStartupWithoutMenu(int level);
static void modEventsBeforePass(int level);
static void contentWritesBeforePass(int level);
static void beginContentPass(void), endContentPass(void);
static void languagesBeforePass(int level);
static void translatorsBeforePass(int level), translatorsAfterPass(int level);
static void fallbackFontsBeforePass(int level), fallbackFontsAfterPass(int level);
static void drawnTextAroundPass(int level);
static void modDescriptionsAfterPass(int level);
#ifndef __APPLE__
static void captureTestFieldSceneryTemplates(int level);
#endif
#ifdef _WIN32
#include "player_rule_cache.h"
#endif
static void modsRunHook(int level) {
    if (level == 2) beginContentPass();
#ifndef __APPLE__
    captureTestFieldSceneryTemplates(level);
#endif
    loadLuaCommandsFiles();
    syncLuaScriptsBeforePass(level);
    unsigned int spellPasses = spellPassCount();
    clearLuaPlaneTints(level);
    planeWordsBeforePass(level);
    factionWordsBeforePass(level);
    factionNamesBeforePass(level);
    terrainLooksBeforePass(level);
    forestWordsBeforePass(level);
    battleMapsBeforePass(level);
    weaponTraitsBeforePass(level);
    uniqueGroupsBeforePass(level);
    battleTokenSizesBeforePass(level);
    noExplodeBeforePass(level);
    beamWidthBeforePass(level);
    minRangeBeforePass(level);
    chainBeforePass(level);
    lookColorBeforePass(level);
    recBonusBeforePass(level);
    terrainRecruitsBeforePass(level);
    corpseWordsBeforePass(level);
    commanderCastsBeforePass(level);
    ritualMenusBeforePass(level);
    itemScryBeforePass(level);
    itemSlotsBeforePass(level);
    afflictionWordsBeforePass(level);
    blessPoolsBeforePass(level);
    keepWeaponsBeforePass(level);
    carryWordsBeforePass(level);
    moveWordsBeforePass(level);
    transportWordsBeforePass(level);
    killWordsBeforePass(level);
    growthWordsBeforePass(level);
    aiClassBeforePass(level);
    classWordsBeforePass(level);
    modEventsBeforePass(level);
    contentWritesBeforePass(level);
    contentOriginsBeforePass(level);
    languagesBeforePass(level);
    drawnTextAroundPass(level);
    fallbackFontsBeforePass(level);
    translatorsBeforePass(level);
#ifdef _WIN32
    int outerPlayerPass = playerNumberActive;
    playerNumberActive = level == 3 && nextPlayerNumber != NULL;
    playerNumberKey[0] = 0;
#endif
    nextModsRun(level);
#ifdef _WIN32
    playerNumberActive = outerPlayerPass;
    playerNumberKey[0] = 0;
#endif
    finishReading();
    spellsAfterPass(level, spellPasses);
    syncLuaScriptsBeforeSaveApplied(level);
    applyLoadedSavePlanes(level);
    planeWordsAfterPass(level);
    factionWordsAfterPass(level);
    applyLoadedSaveFactions(level);
    resolveFactionNames(level);
    ritualWordsAfterPass(level);
    blessPoolsAfterPass(level);
    itemScryAfterPass(level);
    corpseWordsAfterPass(level);
    killWordsAfterPass(level);
    aiClassAfterPass(level);
    classWordsAfterPass(level);
    noExplodeAfterPass(level);
    terrainLooksAfterPass(level);
    forestWordsAfterPass(level);
    battleMapsAfterPass(level);
    transportsAfterPass(level);
    battleTokenSizesAfterPass(level);
    syncLuaScriptsAfterPass(level);
    refuseFactionPlanesAfterScripts(level);
    fallbackFontsAfterPass(level);
    drawnTextAroundPass(level);
    modDescriptionsAfterPass(level);
    translatorsAfterPass(level);
    finishStartupWithoutMenu(level);
    if (level == 2) endContentPass();
    if (level != 3) popupSettingErrors();
}
