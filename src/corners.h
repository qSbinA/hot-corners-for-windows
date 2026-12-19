#ifndef CORNERS_H
#define CORNERS_H

typedef enum {
    ACT_NONE, ACT_ALLWINDOWS, ACT_DESKTOP, ACT_MONITORSOFF, ACT_LOCK,
    ACT_STARTMENU, ACT_NOTIFICATIONS, ACT_HIDEOTHERS,
    /* appended later: enum values are never stored, but keep existing ones stable anyway */
    ACT_NEXTDESKTOP, ACT_PREVDESKTOP, ACT_SCREENSAVER, ACT_QUICKSETTINGS, ACT_WIDGETS,
    ACT_SEARCH, ACT_EXPLORER, ACT_SCREENSHOT, ACT_CLIPBOARD, ACT_TASKMANAGER,
    ACT_PLAYPAUSE, ACT_MUTE, ACT_COUNT
} Action;

/* Corner menu layout: actions in display order, MENU_SEP between groups. */
#define MENU_SEP (-1)
extern const int ACTION_MENU[];
extern const int ACTION_MENU_LEN;

typedef enum { C_NONE = -1, C_TL = 0, C_TR, C_BL, C_BR } Corner;

typedef struct {
    Action act[4];   /* indexed by Corner */
    int delay_ms;
    int paused;
} Config;

typedef struct { Corner cur; int ticks; int fired; } TickState;

const char *action_name(Action a);
Action action_from_name(const char *name);

/* right/bottom are exclusive; margin in pixels */
Corner corner_at(int x, int y, int left, int top, int right, int bottom, int margin);

/* Monitor rectangles (right/bottom exclusive). Returns a bitmask (1 << Corner) of the primary
   monitor's corners that are real screen corners, i.e. not touching another monitor. */
typedef struct { int left, top, right, bottom; } Rc;
int corner_mask(Rc primary, const Rc *monitors, int n);

void config_default(Config *c);
void config_parse(Config *c, const char *text);
int  config_write(const Config *c, char *buf, int cap);

/* Called every tick; returns the action to run now, or ACT_NONE. */
Action tick(TickState *s, const Config *c, Corner hit, int buttons_down, int fullscreen, int tick_ms);

#endif
