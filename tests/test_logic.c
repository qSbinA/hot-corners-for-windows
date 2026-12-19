#include <stdio.h>
#include <string.h>
#include "../src/corners.h"

static int fails = 0, checks = 0;
#define CHECK(cond) do { checks++; if (!(cond)) { fails++; printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

/* screen 0..1920 x 0..1080, margin 2 */
static Corner at(int x, int y) { return corner_at(x, y, 0, 0, 1920, 1080, 2); }

static void test_corner_hits(void) {
    CHECK(at(0, 0) == C_TL);
    CHECK(at(1919, 0) == C_TR);
    CHECK(at(0, 1079) == C_BL);
    CHECK(at(1919, 1079) == C_BR);
    CHECK(at(1, 1) == C_TL);            /* inside margin */
    CHECK(at(1918, 1078) == C_BR);
    CHECK(at(2, 0) == C_NONE);          /* just outside margin */
    CHECK(at(960, 540) == C_NONE);
    CHECK(at(0, 540) == C_NONE);        /* left edge, not a corner */
    CHECK(corner_at(-1920, 0, -1920, 0, 0, 1080, 2) == C_TL); /* negative origin */
}

static void test_action_names(void) {
    for (int a = 0; a < ACT_COUNT; a++)
        CHECK(action_from_name(action_name((Action)a)) == (Action)a);
    CHECK(strcmp(action_name(ACT_MONITORSOFF), "Monitors Off") == 0);
    CHECK(action_from_name("garbage") == ACT_NONE);
    CHECK(action_from_name("") == ACT_NONE);
    CHECK(action_from_name(NULL) == ACT_NONE);
}

static void test_action_names_stable(void) {
    /* corners.ini stores these names: they must never change */
    static const char *const OLD[] = { "None", "All Windows", "Desktop", "Monitors Off", "Lock",
                                       "Start Menu", "Notifications", "Hide Others",
                                       /* every shipped name is stored in users' corners.ini: never change one */
                                       "Next Desktop", "Previous Desktop", "Screen Saver", "Quick Settings",
                                       "Widgets", "Search", "File Explorer", "Screenshot", "Clipboard",
                                       "Task Manager", "Play/Pause", "Mute" };
    for (int a = 0; a < (int)(sizeof OLD / sizeof OLD[0]); a++) CHECK(strcmp(action_name((Action)a), OLD[a]) == 0);
    for (int a = 0; a < ACT_COUNT; a++)
        for (int b = a + 1; b < ACT_COUNT; b++)
            CHECK(strcmp(action_name((Action)a), action_name((Action)b)) != 0);
    CHECK(action_from_name("Play/Pause") == ACT_PLAYPAUSE);
    Config c; config_default(&c);
    config_parse(&c, "topright=Quick Settings\r\nbottomright=Task Manager\r\n");
    CHECK(c.act[C_TR] == ACT_QUICKSETTINGS && c.act[C_BR] == ACT_TASKMANAGER);
}

static void test_action_menu(void) {
    int seen[ACT_COUNT] = {0};
    CHECK(ACTION_MENU_LEN > 0);
    CHECK(ACTION_MENU[0] == ACT_NONE);
    CHECK(ACTION_MENU[ACTION_MENU_LEN - 1] != MENU_SEP);
    for (int i = 0; i < ACTION_MENU_LEN; i++) {
        int a = ACTION_MENU[i];
        if (a == MENU_SEP) { CHECK(i > 0 && ACTION_MENU[i - 1] != MENU_SEP); continue; }
        CHECK(a >= 0 && a < ACT_COUNT);
        if (a >= 0 && a < ACT_COUNT) seen[a]++;
    }
    for (int a = 0; a < ACT_COUNT; a++) CHECK(seen[a] == 1);   /* every action listed exactly once */
}

static void test_config_roundtrip(void) {
    Config c, d;
    config_default(&c);
    CHECK(c.act[C_TL] == ACT_NONE && c.delay_ms == 0 && c.paused == 0);
    config_parse(&c, "[Corners]\r\nbottomleft=Monitors Off\r\nbottomright=Desktop\r\ndelay=300\r\n");
    CHECK(c.act[C_BL] == ACT_MONITORSOFF);
    CHECK(c.act[C_BR] == ACT_DESKTOP);
    CHECK(c.act[C_TL] == ACT_NONE);
    CHECK(c.delay_ms == 300);
    char buf[512];
    CHECK(config_write(&c, buf, sizeof buf) > 0);
    config_default(&d);
    config_parse(&d, buf);
    CHECK(memcmp(&c, &d, sizeof c) == 0);
}

static void test_config_garbage(void) {
    Config c;
    config_default(&c);
    config_parse(&c, "topleft=Nonsense\nno equals line\ndelay=abc\n\0");
    CHECK(c.act[C_TL] == ACT_NONE);
    CHECK(c.delay_ms == 0);
    config_parse(&c, "delay=999999\n");
    CHECK(c.delay_ms <= 5000);
    config_parse(&c, "delay=-5\n");
    CHECK(c.delay_ms == 0);
    config_parse(&c, NULL);
    CHECK(c.delay_ms == 0);
}

static Config cfg(int delay) {
    Config c; config_default(&c);
    c.act[C_BL] = ACT_MONITORSOFF;
    c.delay_ms = delay;
    return c;
}

static void test_tick_no_delay_fires_once(void) {
    Config c = cfg(0); TickState s = { C_NONE, 0, 0 };
    CHECK(tick(&s, &c, C_BL, 0, 0, 100) == ACT_MONITORSOFF);
    CHECK(tick(&s, &c, C_BL, 0, 0, 100) == ACT_NONE);  /* resting: no repeat */
    CHECK(tick(&s, &c, C_NONE, 0, 0, 100) == ACT_NONE);
    CHECK(tick(&s, &c, C_BL, 0, 0, 100) == ACT_MONITORSOFF); /* re-entry fires */
}

static void test_tick_empty_corner(void) {
    Config c = cfg(0); TickState s = { C_NONE, 0, 0 };
    CHECK(tick(&s, &c, C_TL, 0, 0, 100) == ACT_NONE);
}

static void test_tick_delay(void) {
    Config c = cfg(300); TickState s = { C_NONE, 0, 0 };
    CHECK(tick(&s, &c, C_BL, 0, 0, 100) == ACT_NONE);
    CHECK(tick(&s, &c, C_BL, 0, 0, 100) == ACT_NONE);
    CHECK(tick(&s, &c, C_BL, 0, 0, 100) == ACT_NONE);
    CHECK(tick(&s, &c, C_BL, 0, 0, 100) == ACT_MONITORSOFF);
}

static void test_tick_leave_cancels(void) {
    Config c = cfg(300); TickState s = { C_NONE, 0, 0 };
    tick(&s, &c, C_BL, 0, 0, 100);
    tick(&s, &c, C_BL, 0, 0, 100);
    CHECK(tick(&s, &c, C_NONE, 0, 0, 100) == ACT_NONE);
    CHECK(tick(&s, &c, C_BL, 0, 0, 100) == ACT_NONE);  /* restarted count */
    CHECK(tick(&s, &c, C_BL, 0, 0, 100) == ACT_NONE);
}

static void test_tick_buttons_block_until_leave(void) {
    Config c = cfg(0); TickState s = { C_NONE, 0, 0 };
    CHECK(tick(&s, &c, C_BL, 1, 0, 100) == ACT_NONE);
    CHECK(tick(&s, &c, C_BL, 0, 0, 100) == ACT_NONE);  /* released while resting: still no */
    tick(&s, &c, C_NONE, 0, 0, 100);
    CHECK(tick(&s, &c, C_BL, 0, 0, 100) == ACT_MONITORSOFF);
}

static void test_tick_fullscreen_blocks(void) {
    Config c = cfg(0); TickState s = { C_NONE, 0, 0 };
    CHECK(tick(&s, &c, C_BL, 0, 1, 100) == ACT_NONE);
    CHECK(tick(&s, &c, C_BL, 0, 0, 100) == ACT_NONE);
}

static void test_tick_paused(void) {
    Config c = cfg(0); c.paused = 1; TickState s = { C_NONE, 0, 0 };
    CHECK(tick(&s, &c, C_BL, 0, 0, 100) == ACT_NONE);
}

#define ALL4 0xF
static void test_corner_mask(void) {
    Rc p = { 0, 0, 1920, 1080 };
    CHECK(corner_mask(p, &p, 1) == ALL4);                                  /* one monitor alone */
    Rc right_aligned[2] = { p, { 1920, 0, 3840, 1080 } };                  /* monitor to the right */
    CHECK(corner_mask(p, right_aligned, 2) == ((1 << C_TL) | (1 << C_BL)));
    Rc right_lower[2] = { p, { 1920, 540, 3840, 1620 } };                  /* to the right, offset down */
    CHECK(corner_mask(p, right_lower, 2) == ((1 << C_TL) | (1 << C_TR) | (1 << C_BL)));
    Rc above[2] = { p, { 0, -1080, 1920, 0 } };                            /* monitor above */
    CHECK(corner_mask(p, above, 2) == ((1 << C_BL) | (1 << C_BR)));
    Rc diagonal[2] = { p, { 1920, 1080, 3840, 2160 } };                    /* touches only at one point: */
    CHECK(corner_mask(p, diagonal, 2) == ALL4);                            /* the corner is still restable */
    Rc far_away[2] = { p, { 5000, 0, 6000, 1000 } };
    CHECK(corner_mask(p, far_away, 2) == ALL4);
}

static void test_corner_outside_primary(void) {
    /* points on other monitors are never a corner of the primary screen */
    CHECK(corner_at(3000, 1200, 0, 0, 1920, 1080, 2) == C_NONE);   /* monitor below-right */
    CHECK(corner_at(2900, 1600, 0, 0, 1920, 1080, 2) == C_NONE);   /* diagonal monitor */
    CHECK(corner_at(-960, -540, 0, 0, 1920, 1080, 2) == C_NONE);   /* diagonal, negative side */
    CHECK(corner_at(1920, 0, 0, 0, 1920, 1080, 2) == C_NONE);      /* first pixel right of it */
    CHECK(corner_at(1919, 1079, 0, 0, 1920, 1080, 2) == C_BR);     /* last pixel still counts */
}

static void test_ini_lenient(void) {
    Config c; config_default(&c);
    config_parse(&c, "topleft = Desktop\r\ntopright=desktop \r\nbottomleft=\tMonitors Off\r\nBOTTOMRIGHT=Screenshot\r\n Delay = 300\r\n");
    CHECK(c.act[C_TL] == ACT_DESKTOP);
    CHECK(c.act[C_TR] == ACT_DESKTOP);
    CHECK(c.act[C_BL] == ACT_MONITORSOFF);
    CHECK(c.act[C_BR] == ACT_SCREENSHOT);
    CHECK(c.delay_ms == 300);
    config_default(&c);
    config_parse(&c, "\xEF\xBB\xBFtopleft=Lock\nPaused=1\n");   /* UTF-8 BOM, no header, LF only */
    CHECK(c.act[C_TL] == ACT_LOCK);
    CHECK(c.paused == 1);
    CHECK(action_from_name("quick settings") == ACT_QUICKSETTINGS);
    CHECK(action_from_name("  Mute  ") == ACT_MUTE);
}

static void test_tick_unpause_needs_reentry(void) {
    Config c = cfg(1000); c.paused = 1; TickState s = { C_NONE, 0, 0 };
    for (int i = 0; i < 20; i++) CHECK(tick(&s, &c, C_BL, 0, 0, 100) == ACT_NONE);
    c.paused = 0;
    for (int i = 0; i < 20; i++) CHECK(tick(&s, &c, C_BL, 0, 0, 100) == ACT_NONE);  /* still resting */
    tick(&s, &c, C_NONE, 0, 0, 100);
    for (int i = 0; i < 10; i++) CHECK(tick(&s, &c, C_BL, 0, 0, 100) == ACT_NONE);
    CHECK(tick(&s, &c, C_BL, 0, 0, 100) == ACT_MONITORSOFF);                      /* after the delay */
}

static void test_tick_no_overflow(void) {
    Config c = cfg(5000); TickState s = { C_BL, 2147483000, 1 };   /* resting for weeks */
    for (int i = 0; i < 2000; i++) CHECK(tick(&s, &c, C_BL, 0, 0, 100) == ACT_NONE);
    CHECK(s.ticks >= 0);
}

int main(void) {
    test_corner_mask();
    test_corner_outside_primary();
    test_ini_lenient();
    test_tick_unpause_needs_reentry();
    test_tick_no_overflow();
    test_corner_hits();
    test_action_names();
    test_action_names_stable();
    test_action_menu();
    test_config_roundtrip();
    test_config_garbage();
    test_tick_no_delay_fires_once();
    test_tick_empty_corner();
    test_tick_delay();
    test_tick_leave_cancels();
    test_tick_buttons_block_until_leave();
    test_tick_fullscreen_blocks();
    test_tick_paused();
    if (fails) { printf("%d/%d checks FAILED\n", fails, checks); return 1; }
    printf("ALL PASS (%d checks)\n", checks);
    return 0;
}
