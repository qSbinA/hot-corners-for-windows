#ifndef APP_H
#define APP_H
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "corners.h"

#define IDI_APP        1
#define IDI_TRAY_LIGHT 2   /* dark glyph, for light taskbar */
#define IDI_TRAY_DARK  3   /* white glyph, for dark taskbar */

extern Config    g_cfg;
extern HINSTANCE g_inst;
extern HWND      g_host;   /* hidden tray host window (main.c) */

void config_save(void);
int  autostart_get(void);
void autostart_set(int on);
int  system_light_theme(void);   /* taskbar/system theme */
int  apps_light_theme(void);     /* app theme */
COLORREF accent_color(void);

/* actions.c */
void run_action(Action a);
int  foreground_is_fullscreen(void);

/* settings.c */
void settings_open(void);
int  settings_is_open(void);
void enable_dark_menus(void);
void app_trim_memory(void);
void app_config_changed(void);   /* refresh tray after settings change */

#endif
