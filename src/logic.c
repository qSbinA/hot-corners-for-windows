/* Pure logic: no Windows calls, fully unit-tested. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "corners.h"

static const char *const NAMES[ACT_COUNT] = {
    "None", "All Windows", "Desktop", "Monitors Off", "Lock",
    "Start Menu", "Notifications", "Hide Others",
    "Next Desktop", "Previous Desktop", "Screen Saver", "Quick Settings", "Widgets",
    "Search", "File Explorer", "Screenshot", "Clipboard", "Task Manager",
    "Play/Pause", "Mute"
};

const int ACTION_MENU[] = {
    ACT_NONE, MENU_SEP,
    /* Windows & desktop */
    ACT_ALLWINDOWS, ACT_DESKTOP, ACT_HIDEOTHERS, ACT_NEXTDESKTOP, ACT_PREVDESKTOP, MENU_SEP,
    /* Display & power */
    ACT_MONITORSOFF, ACT_SCREENSAVER, ACT_LOCK, MENU_SEP,
    /* Windows panels and tools */
    ACT_STARTMENU, ACT_SEARCH, ACT_NOTIFICATIONS, ACT_QUICKSETTINGS, ACT_WIDGETS,
    ACT_EXPLORER, ACT_SCREENSHOT, ACT_CLIPBOARD, ACT_TASKMANAGER, MENU_SEP,
    /* Media */
    ACT_PLAYPAUSE, ACT_MUTE
};
const int ACTION_MENU_LEN = (int)(sizeof ACTION_MENU / sizeof ACTION_MENU[0]);
static const char *const KEYS[4] = { "topleft", "topright", "bottomleft", "bottomright" };

const char *action_name(Action a) {
    return (a >= 0 && a < ACT_COUNT) ? NAMES[a] : NAMES[ACT_NONE];
}

/* Hand-edited files are read leniently: ASCII case is ignored and spaces/tabs around keys and values trimmed. */
static int same_word(const char *a, const char *b) {
    for (; *a && *b; a++, b++) {
        char x = *a, y = *b;
        if (x >= 'A' && x <= 'Z') x += 32;
        if (y >= 'A' && y <= 'Z') y += 32;
        if (x != y) return 0;
    }
    return *a == *b;
}

static char *trim(char *s) {
    while (*s == ' ' || *s == '\t') s++;
    char *e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t')) *--e = 0;
    return s;
}

Action action_from_name(const char *name) {
    if (!name) return ACT_NONE;
    char buf[64];
    size_t n = strlen(name);
    if (n >= sizeof buf) return ACT_NONE;
    memcpy(buf, name, n + 1);
    const char *t = trim(buf);
    for (int a = 0; a < ACT_COUNT; a++)
        if (same_word(t, NAMES[a])) return (Action)a;
    return ACT_NONE;
}

Corner corner_at(int x, int y, int left, int top, int right, int bottom, int margin) {
    if (x < left || x >= right || y < top || y >= bottom) return C_NONE;   /* on another monitor */
    int l = x < left + margin, r = x >= right - margin;
    int t = y < top + margin,  b = y >= bottom - margin;
    if (t && l) return C_TL;
    if (t && r) return C_TR;
    if (b && l) return C_BL;
    if (b && r) return C_BR;
    return C_NONE;
}

static int on_any(const Rc *m, int n, int x, int y) {
    for (int i = 0; i < n; i++)
        if (x >= m[i].left && x < m[i].right && y >= m[i].top && y < m[i].bottom) return 1;
    return 0;
}

int corner_mask(Rc p, const Rc *monitors, int n) {
    /* corner pixel, and the step that leaves the primary screen horizontally / vertically */
    const int cx[4] = { p.left, p.right - 1, p.left, p.right - 1 };
    const int cy[4] = { p.top, p.top, p.bottom - 1, p.bottom - 1 };
    const int dx[4] = { -1, 1, -1, 1 }, dy[4] = { -1, -1, 1, 1 };
    int mask = 0;
    for (int c = 0; c < 4; c++) {
        int touches = on_any(monitors, n, cx[c] + dx[c], cy[c]) ||   /* beside */
                      on_any(monitors, n, cx[c], cy[c] + dy[c]);      /* above/below */
        if (!touches) mask |= 1 << c;
    }
    return mask;
}

void config_default(Config *c) {
    memset(c, 0, sizeof *c);
    for (int i = 0; i < 4; i++) c->act[i] = ACT_NONE;
}

static void apply(Config *c, const char *key, const char *val) {
    for (int i = 0; i < 4; i++)
        if (same_word(key, KEYS[i])) { c->act[i] = action_from_name(val); return; }
    if (same_word(key, "delay")) {
        char *end;
        long v = strtol(val, &end, 10);
        if (end == val) return;
        if (v < 0) v = 0;
        if (v > 5000) v = 5000;
        c->delay_ms = (int)v;
    } else if (same_word(key, "paused")) {
        c->paused = atoi(val) != 0;
    }
}

void config_parse(Config *c, const char *text) {
    if (!text) return;
    if ((unsigned char)text[0] == 0xEF && (unsigned char)text[1] == 0xBB && (unsigned char)text[2] == 0xBF) text += 3;
    char line[256];
    while (*text) {
        size_t n = strcspn(text, "\r\n");
        if (n >= sizeof line) n = sizeof line - 1;
        memcpy(line, text, n);
        line[n] = 0;
        text += strcspn(text, "\r\n");
        text += strspn(text, "\r\n");
        char *key = trim(line);
        char *eq = strchr(key, '=');
        if (!eq || key[0] == '[' || key[0] == ';' || key[0] == '#') continue;
        *eq = 0;
        apply(c, trim(key), trim(eq + 1));
    }
}

int config_write(const Config *c, char *buf, int cap) {
    int n = snprintf(buf, cap, "[Corners]\r\n");
    for (int i = 0; i < 4 && n < cap; i++)
        n += snprintf(buf + n, cap - n, "%s=%s\r\n", KEYS[i], action_name(c->act[i]));
    if (n < cap) n += snprintf(buf + n, cap - n, "delay=%d\r\npaused=%d\r\n", c->delay_ms, c->paused);
    return (n > 0 && n < cap) ? n : -1;
}

Action tick(TickState *s, const Config *c, Corner hit, int buttons_down, int fullscreen, int tick_ms) {
    if (hit != s->cur) {            /* entered a new corner or left one */
        s->cur = hit;
        s->ticks = 0;
        s->fired = 0;
    } else if (hit != C_NONE && s->ticks < 1000000) {   /* capped: no overflow when resting for weeks */
        s->ticks++;
    }
    if (hit == C_NONE || s->fired) return ACT_NONE;
    if (c->paused) { s->fired = 1; return ACT_NONE; }   /* unpausing needs a fresh entry, never fires at once */
    if (buttons_down || fullscreen) { s->fired = 1; return ACT_NONE; } /* blocked until it leaves */
    if (s->ticks * tick_ms < c->delay_ms) return ACT_NONE;
    s->fired = 1;
    return c->act[hit];
}
