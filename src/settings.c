/* Settings panel: a small acrylic flyout above the tray, hand-drawn with GDI+ (loaded only while open). */
#include "app.h"
#include <dwmapi.h>
#include <shellapi.h>
#include <windowsx.h>

/* ---------- minimal GDI+ flat API, loaded on demand ---------- */
typedef struct { float X, Y, W, H; } RectF;
typedef struct { float X, Y; } PointF;
typedef struct { UINT32 ver; void *cb; BOOL nothread; BOOL nocodecs; } GpStartup;
typedef void *GP;
typedef DWORD ARGB;

#define GP_FUNCS(X) \
    X(GdiplusStartup, (ULONG_PTR *, const GpStartup *, void *)) \
    X(GdiplusShutdown, (ULONG_PTR)) \
    X(GdipCreateBitmapFromScan0, (INT, INT, INT, INT, BYTE *, GP *)) \
    X(GdipGetImageGraphicsContext, (GP, GP *)) \
    X(GdipDisposeImage, (GP)) \
    X(GdipDeleteGraphics, (GP)) \
    X(GdipGraphicsClear, (GP, ARGB)) \
    X(GdipSetSmoothingMode, (GP, INT)) \
    X(GdipSetPixelOffsetMode, (GP, INT)) \
    X(GdipSetTextRenderingHint, (GP, INT)) \
    X(GdipScaleWorldTransform, (GP, float, float, INT)) \
    X(GdipCreatePath, (INT, GP *)) \
    X(GdipDeletePath, (GP)) \
    X(GdipAddPathArc, (GP, float, float, float, float, float, float)) \
    X(GdipClosePathFigure, (GP)) \
    X(GdipCreateSolidFill, (ARGB, GP *)) \
    X(GdipCreateLineBrush, (const PointF *, const PointF *, ARGB, ARGB, INT, GP *)) \
    X(GdipDeleteBrush, (GP)) \
    X(GdipCreatePen1, (ARGB, float, INT, GP *)) \
    X(GdipSetPenLineCap197819, (GP, INT, INT, INT)) \
    X(GdipDeletePen, (GP)) \
    X(GdipFillPath, (GP, GP, GP)) \
    X(GdipDrawPath, (GP, GP, GP)) \
    X(GdipFillEllipse, (GP, GP, float, float, float, float)) \
    X(GdipDrawEllipse, (GP, GP, float, float, float, float)) \
    X(GdipDrawLine, (GP, GP, float, float, float, float)) \
    X(GdipFillRectangle, (GP, GP, float, float, float, float)) \
    X(GdipCreateFontFamilyFromName, (const WCHAR *, GP, GP *)) \
    X(GdipDeleteFontFamily, (GP)) \
    X(GdipCreateFont, (GP, float, INT, INT, GP *)) \
    X(GdipDeleteFont, (GP)) \
    X(GdipCreateStringFormat, (INT, LANGID, GP *)) \
    X(GdipSetStringFormatAlign, (GP, INT)) \
    X(GdipSetStringFormatLineAlign, (GP, INT)) \
    X(GdipSetStringFormatTrimming, (GP, INT)) \
    X(GdipDeleteStringFormat, (GP)) \
    X(GdipDrawString, (GP, const WCHAR *, INT, GP, const RectF *, GP, GP))

#define DECL(name, args) static int (WINAPI *p##name) args;
GP_FUNCS(DECL)
static HMODULE   g_gdip;
static ULONG_PTR g_gdip_token;

static int gdip_load(void) {
    if (g_gdip) return 1;
    g_gdip = LoadLibraryW(L"gdiplus.dll");
    if (!g_gdip) return 0;
#define LOAD(name, args) if (!(p##name = (int (WINAPI *) args)(void *)GetProcAddress(g_gdip, #name))) goto fail;
    GP_FUNCS(LOAD)
    GpStartup in = { 1, NULL, FALSE, TRUE };
    if (pGdiplusStartup(&g_gdip_token, &in, NULL) == 0) return 1;
fail:
    FreeLibrary(g_gdip); g_gdip = NULL;
    return 0;
}
static void gdip_unload(void) {
    if (!g_gdip) return;
    pGdiplusShutdown(g_gdip_token);
    FreeLibrary(g_gdip);
    g_gdip = NULL;
}

/* ---------- layout (DIPs): rounded inset cards with uppercase captions, pills, a switch ---------- */
#define WIN_W   360
#define WIN_H   518
#define EDGE    12      /* gap to the screen edge and the taskbar */
enum { E_NONE = -1, E_PILL0 = 0, E_SEG0 = 4, E_TOGGLE = 9, E_CLOSE = 10, E_COUNT };
static const RectF CLOSE_BTN = { 312, 16, 32, 32 };
static const RectF CARD1     = { 12, 92, 336, 234 };
static const RectF PILLS[4]  = { {26, 106, 150, 34}, {184, 106, 150, 34}, {26, 278, 150, 34}, {184, 278, 150, 34} };
static const RectF SCREEN    = { 82, 150, 196, 118 };
static const RectF CARD2     = { 12, 362, 336, 144 };
static const RectF SEGBOX    = { 26, 400, 308, 32 };
static const RectF TOGGLE    = { 288, 460, 46, 28 };
static const int   DELAYS[5] = { 0, 150, 300, 500, 1000 };
static const WCHAR *SEGTXT[5] = { L"Off", L"0.15 s", L"0.3 s", L"0.5 s", L"1 s" };

static const WCHAR *action_name_w(Action a) {   /* names are ASCII; copied by callers before reuse */
    static WCHAR buf[4][32];
    static int slot;
    WCHAR *out = buf[slot++ & 3];
    MultiByteToWideChar(CP_UTF8, 0, action_name(a), -1, out, 32);
    return out;
}

static HWND  g_win;
static int   g_hover = E_NONE, g_press = E_NONE, g_autostart, g_tracking, g_in_menu;
static int   g_focus = E_NONE;   /* keyboard focus; the ring shows only after a key press (g_kbd) */
static int   g_kbd;
static int   g_solid;            /* no acrylic (older Windows) or High Contrast: paint an opaque background */
static int   g_hc;               /* High Contrast is on: system colours */
static DWORD g_closed_at;   /* when the panel last closed by losing focus (tray click toggles) */

static int in_rect(const RectF *r, float x, float y) { return x >= r->X && x < r->X + r->W && y >= r->Y && y < r->Y + r->H; }
static RectF seg_rect(int k) { RectF r = { SEGBOX.X + 2 + k * (SEGBOX.W - 4) / 5, SEGBOX.Y + 2, (SEGBOX.W - 4) / 5, SEGBOX.H - 4 }; return r; }
static float dpi_scale(void) { return GetDpiForWindow(g_win) / 96.0f; }

static int hit_test(int px, int py) {
    float s = dpi_scale(), x = px / s, y = py / s;
    for (int i = 0; i < 4; i++) if (in_rect(&PILLS[i], x, y)) return E_PILL0 + i;
    for (int k = 0; k < 5; k++) { RectF r = seg_rect(k); if (in_rect(&r, x, y)) return E_SEG0 + k; }
    if (in_rect(&CLOSE_BTN, x, y)) return E_CLOSE;
    RectF t = { TOGGLE.X - 4, TOGGLE.Y - 4, TOGGLE.W + 8, TOGGLE.H + 8 };
    return in_rect(&t, x, y) ? E_TOGGLE : E_NONE;
}

static int delay_index(void) {
    int best = 0;
    for (int k = 1; k < 5; k++)
        if (abs(DELAYS[k] - g_cfg.delay_ms) < abs(DELAYS[best] - g_cfg.delay_ms)) best = k;
    return best;
}

/* ---------- theme: light and dark palettes, one blue accent, green switch ---------- */
typedef struct {
    ARGB text, sub, card, stroke, divider, fill, fill_hover, fill_press, seg_thumb, switch_off, shadow, bg, pill_border;
} Theme;
#define ACCENT     0xFF0A84FFu   /* one accent, both themes */
#define ACCENT_LT  0xFF6EBCFFu
#define SWITCH_ON  0xFF34C759u

static ARGB sys_argb(int idx) {
    COLORREF c = GetSysColor(idx);
    return 0xFF000000u | (GetRValue(c) << 16) | (GetGValue(c) << 8) | GetBValue(c);
}

static Theme theme(void) {
    if (g_hc) {   /* High Contrast: opaque system colours, outlines instead of translucent fills */
        ARGB win = sys_argb(COLOR_WINDOW), txt = sys_argb(COLOR_WINDOWTEXT), gray = sys_argb(COLOR_GRAYTEXT);
        ARGB hi = sys_argb(COLOR_HIGHLIGHT);
        return (Theme){ txt, gray, win, txt, txt, win, win, win, hi, gray, 0, win, txt };
    }
    if (apps_light_theme())
        return (Theme){ 0xFF1C1C1E, 0xFF6E6E73, 0xB3FFFFFF, 0x14000000, 0x14000000,
                        0x1F767680, 0x2E767680, 0x40767680, 0xFFFFFFFF, 0x29787880, 0x26000000, 0xFFEFEFF4, 0 };
    return (Theme){ 0xFFFFFFFF, 0xFF98989D, 0xB32C2C2E, 0x22FFFFFF, 0x1FFFFFFF,
                    0x3D767680, 0x52767680, 0x66767680, 0xFF636366, 0x52787880, 0x40000000, 0xFF1C1C1E, 0 };
}

/* ---------- drawing helpers ---------- */
static GP round_path(RectF r, float rad) {
    GP p; pGdipCreatePath(0, &p);
    float d = rad * 2;
    pGdipAddPathArc(p, r.X, r.Y, d, d, 180, 90);
    pGdipAddPathArc(p, r.X + r.W - d, r.Y, d, d, 270, 90);
    pGdipAddPathArc(p, r.X + r.W - d, r.Y + r.H - d, d, d, 0, 90);
    pGdipAddPathArc(p, r.X, r.Y + r.H - d, d, d, 90, 90);
    pGdipClosePathFigure(p);
    return p;
}
static void fill_round(GP g, RectF r, float rad, ARGB fill, ARGB border) {
    GP p = round_path(r, rad), b, pen;
    if (fill >> 24) { pGdipCreateSolidFill(fill, &b); pGdipFillPath(g, b, p); pGdipDeleteBrush(b); }
    if (border >> 24) { pGdipCreatePen1(border, 1.0f, 2, &pen); pGdipDrawPath(g, pen, p); pGdipDeletePen(pen); }
    pGdipDeletePath(p);
}
static void fill_circle(GP g, float cx, float cy, float r, ARGB c) {
    GP b; pGdipCreateSolidFill(c, &b); pGdipFillEllipse(g, b, cx - r, cy - r, 2 * r, 2 * r); pGdipDeleteBrush(b);
}
static void line(GP g, float x1, float y1, float x2, float y2, float w, ARGB c) {
    GP pen; pGdipCreatePen1(c, w, 2, &pen);
    pGdipSetPenLineCap197819(pen, 2, 2, 2);
    pGdipDrawLine(g, pen, x1, y1, x2, y2);
    pGdipDeletePen(pen);
}

typedef struct { GP body, body_b, small, head, caption, pill; GP fmt_l, fmt_c; } Fonts;
static GP make_font(const WCHAR *const *names, float px, int style) {
    GP fam = NULL, font = NULL;
    for (; *names && !fam; names++) pGdipCreateFontFamilyFromName(*names, NULL, &fam);
    if (!fam) return NULL;
    pGdipCreateFont(fam, px, style, 2, &font);
    pGdipDeleteFontFamily(fam);
    return font;
}
static void text(GP g, const WCHAR *s, GP font, GP fmt, RectF r, ARGB color) {
    GP b; pGdipCreateSolidFill(color, &b);
    pGdipDrawString(g, s, -1, font, &r, fmt, b);
    pGdipDeleteBrush(b);
}
static void chevron_down(GP g, float cx, float cy, ARGB c) {
    line(g, cx - 4, cy - 2, cx, cy + 2, 1.4f, c);
    line(g, cx, cy + 2, cx + 4, cy - 2, 1.4f, c);
}

/* Header badge: the app's tray glyph (tools/make-icons.ps1), in the same line style: a screen outline in
   the secondary shade, its top-left "hot" corner (bracket + dot) in the primary shade. */
static void badge(GP g, float x, float y, const Theme *t) {
    const float sz = 24, w = sz * 0.86f, h = sz * 0.64f, r = sz * 0.15f, leg = sz * 0.22f;
    float bx = x + (sz - w) / 2, by = y + (sz - h) / 2;
    GP p = round_path((RectF){ bx, by, w, h }, r), pen;
    pGdipCreatePen1(t->sub, 1.6f, 2, &pen); pGdipDrawPath(g, pen, p); pGdipDeletePen(pen); pGdipDeletePath(p);
    GP arc; pGdipCreatePath(0, &arc);
    pGdipAddPathArc(arc, bx, by, 2 * r, 2 * r, 180, 90);
    pGdipCreatePen1(t->text, 1.8f, 2, &pen);
    pGdipSetPenLineCap197819(pen, 2, 2, 2);
    pGdipDrawPath(g, pen, arc); pGdipDeletePath(arc);
    pGdipDrawLine(g, pen, bx, by + r, bx, by + r + leg);
    pGdipDrawLine(g, pen, bx + r, by, bx + r + leg, by);
    pGdipDeletePen(pen);
    fill_circle(g, bx + r + sz * 0.07f, by + r + sz * 0.06f, sz * 0.085f, t->text);
}

static void draw_screen(GP g, const Theme *t) {
    RectF s = SCREEN;
    fill_round(g, (RectF){ s.X, s.Y + 2, s.W, s.H }, 10, t->shadow & 0x1FFFFFFF, 0);   /* soft shadow */
    GP p = round_path(s, 10), br;
    PointF a = { s.X, s.Y }, b = { s.X + s.W, s.Y + s.H };
    pGdipCreateLineBrush(&a, &b, ACCENT_LT, ACCENT, 0, &br);
    pGdipFillPath(g, br, p); pGdipDeleteBrush(br); pGdipDeletePath(p);
    fill_round(g, (RectF){ s.X + s.W * 0.32f, s.Y + s.H - 14, s.W * 0.36f, 7 }, 3.5f, 0x8CFFFFFF, 0);   /* taskbar */
    const float in = 12, r = 4.5f;   /* corner markers: filled when the corner has an action */
    PointF c[4] = { { s.X + in, s.Y + in }, { s.X + s.W - in, s.Y + in },
                    { s.X + in, s.Y + s.H - in }, { s.X + s.W - in, s.Y + s.H - in } };
    for (int i = 0; i < 4; i++) {
        float rr = g_hover == E_PILL0 + i ? r + 1.5f : r;
        if (g_cfg.act[i] != ACT_NONE) fill_circle(g, c[i].X, c[i].Y, rr, 0xFFFFFFFF);
        else { GP pen; pGdipCreatePen1(0xB3FFFFFF, 1.5f, 2, &pen); pGdipDrawEllipse(g, pen, c[i].X - rr, c[i].Y - rr, 2 * rr, 2 * rr); pGdipDeletePen(pen); }
    }
}

static void caption(GP g, const Fonts *f, const WCHAR *s, float y, const Theme *t) {
    text(g, s, f->caption, f->fmt_l, (RectF){ CARD1.X + 16, y, 300, 18 }, t->sub);
}

static int corners_set(void) { int n = 0; for (int i = 0; i < 4; i++) n += g_cfg.act[i] != ACT_NONE; return n; }

/* Where each element is, for the keyboard focus ring. */
static RectF elem_rect(int e) {
    if (e >= E_PILL0 && e < E_SEG0) return PILLS[e - E_PILL0];
    if (e >= E_SEG0 && e < E_TOGGLE) return seg_rect(e - E_SEG0);
    if (e == E_TOGGLE) return TOGGLE;
    return CLOSE_BTN;
}

static void render(GP g, const Fonts *f) {
    Theme t = theme();
    if (g_solid) { GP b; pGdipCreateSolidFill(t.bg, &b); pGdipFillRectangle(g, b, 0, 0, WIN_W, WIN_H); pGdipDeleteBrush(b); }

    /* header: badge, title, status line, round close button */
    badge(g, 22, 22, &t);
    text(g, L"Hot Corners", f->head, f->fmt_l, (RectF){ 58, 14, 240, 24 }, t.text);
    WCHAR status[48];
    int n = corners_set();
    if (g_cfg.paused) lstrcpyW(status, L"Paused");
    else if (n == 0) lstrcpyW(status, L"No corners set");
    else wsprintfW(status, n == 1 ? L"1 corner on" : L"%d corners on", n);
    text(g, status, f->small, f->fmt_l, (RectF){ 58, 37, 240, 18 }, t.sub);
    RectF cb = CLOSE_BTN;
    fill_round(g, cb, cb.W / 2, g_press == E_CLOSE ? t.fill_press : g_hover == E_CLOSE ? t.fill_hover : t.fill, t.pill_border);
    float cx = cb.X + cb.W / 2, cy = cb.Y + cb.H / 2;
    line(g, cx - 5, cy - 5, cx + 5, cy + 5, 1.5f, t.text);
    line(g, cx + 5, cy - 5, cx - 5, cy + 5, 1.5f, t.text);

    /* CORNERS card: the screen with a pill at each corner */
    caption(g, f, L"CORNERS", CARD1.Y - 22, &t);
    fill_round(g, CARD1, 12, t.card, t.stroke);
    draw_screen(g, &t);
    for (int i = 0; i < 4; i++) {
        RectF r = PILLS[i];
        fill_round(g, r, r.H / 2, g_press == i ? t.fill_press : g_hover == i ? t.fill_hover : t.fill, t.pill_border);
        int none = g_cfg.act[i] == ACT_NONE;
        /* 13.5 px so the longest name ("Previous Desktop") fits; an ellipsis if a future name does not */
        text(g, none ? L"None" : action_name_w(g_cfg.act[i]), f->pill, f->fmt_l,
             (RectF){ r.X + 13, r.Y, r.W - 37, r.H }, none ? t.sub : t.text);
        chevron_down(g, r.X + r.W - 17, r.Y + r.H / 2, t.sub);
    }

    /* GENERAL card: delay (segmented) and start with Windows (switch) */
    caption(g, f, L"GENERAL", CARD2.Y - 22, &t);
    fill_round(g, CARD2, 12, t.card, t.stroke);
    text(g, L"Delay before action", f->body, f->fmt_l, (RectF){ 26, 372, 300, 22 }, t.text);
    fill_round(g, SEGBOX, 9, t.fill, t.pill_border);
    int sel = delay_index();
    for (int k = 0; k < 5; k++) {
        RectF r = seg_rect(k);
        if (k == sel) { fill_round(g, (RectF){ r.X, r.Y + 1, r.W, r.H }, 7, t.shadow & 0x14FFFFFF, 0); fill_round(g, r, 7, t.seg_thumb, t.pill_border); }
        else if (g_hover == E_SEG0 + k) fill_round(g, r, 7, t.fill, 0);
        text(g, SEGTXT[k], k == sel ? f->body_b : f->body, f->fmt_c, r, t.text);
    }
    line(g, 26, 446.5f, CARD2.X + CARD2.W - 14, 446.5f, 1.0f, t.divider);
    text(g, L"Start with Windows", f->body, f->fmt_l, (RectF){ 26, 455, 250, 22 }, t.text);
    text(g, L"Waits quietly in the tray after sign-in.", f->small, f->fmt_l, (RectF){ 26, 476, 250, 18 }, t.sub);
    RectF tg = TOGGLE;
    fill_round(g, tg, tg.H / 2, g_autostart ? SWITCH_ON : t.switch_off, t.pill_border);
    float kr = tg.H / 2 - 2.5f, kx = g_autostart ? tg.X + tg.W - 2.5f - kr : tg.X + 2.5f + kr, ky = tg.Y + tg.H / 2;
    fill_circle(g, kx, ky + 0.8f, kr + 0.5f, 0x26000000);
    fill_circle(g, kx, ky, kr, 0xFFFFFFFF);

    if (g_kbd && g_focus != E_NONE) {   /* keyboard focus ring */
        RectF r = elem_rect(g_focus);
        float rad = (g_focus >= E_SEG0 && g_focus < E_TOGGLE) ? 9 : r.H / 2 + 3;
        GP p = round_path((RectF){ r.X - 3, r.Y - 3, r.W + 6, r.H + 6 }, rad), pen;
        pGdipCreatePen1(g_hc ? t.text : ACCENT, 2.0f, 2, &pen); pGdipDrawPath(g, pen, p); pGdipDeletePen(pen); pGdipDeletePath(p);
    }
}

/* ---------- paint ---------- */
static void paint(HWND w) {
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(w, &ps);
    RECT rc; GetClientRect(w, &rc);
    int W = rc.right, H = rc.bottom;
    BITMAPINFO bi = { { sizeof(BITMAPINFOHEADER), W, -H, 1, 32, BI_RGB } };
    void *bits;
    HDC mem = CreateCompatibleDC(dc);
    HBITMAP dib = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (dib && g_gdip) {
        HGDIOBJ old = SelectObject(mem, dib);
        GP bmp = NULL, g = NULL;
        if (pGdipCreateBitmapFromScan0(W, H, W * 4, 0x000E200B /* 32bppPARGB */, bits, &bmp) || !bmp ||
            pGdipGetImageGraphicsContext(bmp, &g) || !g) {   /* GDI+ out of resources: skip this paint */
            if (bmp) pGdipDisposeImage(bmp);
            SelectObject(mem, old);
            DeleteObject(dib); DeleteDC(mem); EndPaint(w, &ps);
            return;
        }
        pGdipGraphicsClear(g, 0);
        pGdipSetSmoothingMode(g, 4);
        pGdipSetPixelOffsetMode(g, 4);
        pGdipSetTextRenderingHint(g, 4);
        float s = dpi_scale();
        pGdipScaleWorldTransform(g, s, s, 0);

        static const WCHAR *body[] = { L"Segoe UI Variable Text", L"Segoe UI", NULL };
        static const WCHAR *semi[] = { L"Segoe UI Variable Text Semibold", L"Segoe UI Semibold", L"Segoe UI", NULL };
        Fonts f = { make_font(body, 14, 0), make_font(semi, 14, 0), make_font(body, 12.5f, 0),
                    make_font(semi, 17, 0), make_font(semi, 11.5f, 0), make_font(body, 13.5f, 0), NULL, NULL };
        pGdipCreateStringFormat(0x1000 /* NoWrap */, 0, &f.fmt_l);
        pGdipSetStringFormatLineAlign(f.fmt_l, 1);
        pGdipSetStringFormatTrimming(f.fmt_l, 3 /* EllipsisCharacter: never cut a word silently */);
        pGdipCreateStringFormat(0x1000, 0, &f.fmt_c);
        pGdipSetStringFormatAlign(f.fmt_c, 1);
        pGdipSetStringFormatLineAlign(f.fmt_c, 1);

        render(g, &f);

        pGdipDeleteFont(f.body); pGdipDeleteFont(f.body_b); pGdipDeleteFont(f.small);
        pGdipDeleteFont(f.head); pGdipDeleteFont(f.caption); pGdipDeleteFont(f.pill);
        pGdipDeleteStringFormat(f.fmt_l); pGdipDeleteStringFormat(f.fmt_c);
        pGdipDeleteGraphics(g);
        pGdipDisposeImage(bmp);
        BitBlt(dc, 0, 0, W, H, mem, 0, 0, SRCCOPY);
        SelectObject(mem, old);
    }
    if (dib) DeleteObject(dib);
    DeleteDC(mem);
    EndPaint(w, &ps);
}

/* ---------- window ---------- */
static void apply_window_theme(HWND w) {
    HIGHCONTRASTW hc = { sizeof hc };
    g_hc = SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof hc, &hc, 0) && (hc.dwFlags & HCF_HIGHCONTRASTON);
    BOOL dark = !apps_light_theme();
    DwmSetWindowAttribute(w, 20 /* DWMWA_USE_IMMERSIVE_DARK_MODE */, &dark, sizeof dark);
    int backdrop = g_hc ? 1 /* none */ : 3 /* Acrylic */, corners = 2 /* round */;
    /* the backdrop attribute exists from Windows 11 22H2; without it, paint an opaque background */
    g_solid = g_hc || FAILED(DwmSetWindowAttribute(w, 38 /* DWMWA_SYSTEMBACKDROP_TYPE */, &backdrop, sizeof backdrop));
    DwmSetWindowAttribute(w, 33 /* DWMWA_WINDOW_CORNER_PREFERENCE */, &corners, sizeof corners);
    MARGINS m = { -1, -1, -1, -1 };
    DwmExtendFrameIntoClientArea(w, &m);
}

void enable_dark_menus(void) {
    static int done;
    if (done) return;
    done = 1;
    HMODULE ux = GetModuleHandleW(L"uxtheme.dll");
    if (!ux) ux = LoadLibraryW(L"uxtheme.dll");
    if (!ux) return;
    typedef int (WINAPI *SetPreferredAppMode_t)(int);
    typedef void (WINAPI *Flush_t)(void);
    SetPreferredAppMode_t set = (SetPreferredAppMode_t)(void *)GetProcAddress(ux, MAKEINTRESOURCEA(135));
    Flush_t flush = (Flush_t)(void *)GetProcAddress(ux, MAKEINTRESOURCEA(136));
    if (set) set(1 /* AllowDark: follow system */);
    if (flush) flush();
}

static void pick_action(HWND w, int corner) {
    enable_dark_menus();
    HMENU m = CreatePopupMenu();
    for (int i = 0; i < ACTION_MENU_LEN; i++) {
        int a = ACTION_MENU[i];
        if (a == MENU_SEP) { AppendMenuW(m, MF_SEPARATOR, 0, NULL); continue; }
        AppendMenuW(m, MF_STRING | ((int)g_cfg.act[corner] == a ? MF_CHECKED : 0), 100 + a, action_name_w((Action)a));
    }
    float s = dpi_scale();
    RectF r = PILLS[corner];
    POINT pt = { (LONG)(r.X * s), (LONG)((r.Y + r.H + 4) * s) };
    ClientToScreen(w, &pt);
    g_in_menu = 1;
    int cmd = TrackPopupMenuEx(m, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN, pt.x, pt.y, w, NULL);
    g_in_menu = 0;
    DestroyMenu(m);
    if (cmd >= 100) {
        g_cfg.act[corner] = (Action)(cmd - 100);
        config_save();
    }
    if (GetForegroundWindow() != w) {   /* the user clicked another app while the menu was open */
        g_closed_at = GetTickCount();
        DestroyWindow(w);
        return;
    }
    InvalidateRect(w, NULL, FALSE);
}

static void activate(HWND w, int e) {
    if (e == E_CLOSE) { DestroyWindow(w); return; }
    if (e >= E_PILL0 && e < E_SEG0) { pick_action(w, e - E_PILL0); return; }
    if (e >= E_SEG0 && e < E_TOGGLE) { g_cfg.delay_ms = DELAYS[e - E_SEG0]; config_save(); }
    if (e == E_TOGGLE) { autostart_set(!g_autostart); g_autostart = autostart_get(); }
    InvalidateRect(w, NULL, FALSE);
}

/* Place the panel above the tray: 12 px from the taskbar and the screen edge, on whichever edge the
   taskbar sits (works with an auto-hide taskbar too). */
static void place_panel(HWND w) {
    APPBARDATA ab = { sizeof ab };
    RECT tb = { 0 };
    UINT edge = ABE_BOTTOM;
    if (SHAppBarMessage(ABM_GETTASKBARPOS, &ab)) { tb = ab.rc; edge = ab.uEdge; }
    MONITORINFO mi = { sizeof mi };
    POINT probe = { (tb.left + tb.right) / 2, (tb.top + tb.bottom) / 2 };
    GetMonitorInfoW(MonitorFromPoint(probe, MONITOR_DEFAULTTOPRIMARY), &mi);
    RECT mon = mi.rcMonitor;
    if (IsRectEmpty(&tb)) { tb = mon; tb.top = mi.rcWork.bottom; }
    /* size for the DPI of that monitor: move there first, then size */
    SetWindowPos(w, NULL, mon.left, mon.top, 1, 1, SWP_NOZORDER | SWP_NOACTIVATE);
    UINT dpi = GetDpiForWindow(w);
    int ww = MulDiv(WIN_W, dpi, 96), wh = MulDiv(WIN_H, dpi, 96), m = MulDiv(EDGE, dpi, 96);
    int x = mon.right - m - ww, y = mon.bottom - m - wh;   /* right/bottom corner by default */
    switch (edge) {
    case ABE_BOTTOM: y = tb.top - m - wh; break;
    case ABE_TOP:    y = tb.bottom + m; break;
    case ABE_RIGHT:  x = tb.left - m - ww; break;
    case ABE_LEFT:   x = tb.right + m; break;
    }
    /* keep it on the screen (short screens at high scaling, odd taskbar sizes) */
    if (x + ww > mon.right - m) x = mon.right - m - ww;
    if (y + wh > mon.bottom - m) y = mon.bottom - m - wh;
    if (x < mon.left + m) x = mon.left + m;
    if (y < mon.top + m) y = mon.top + m;
    SetWindowPos(w, HWND_TOPMOST, x, y, ww, wh, SWP_NOACTIVATE);
}

/* Keyboard: Tab / Shift+Tab move through the corners, the delay, the switch and X; arrows also move, and
   change the delay when it has focus; Enter or Space opens a corner's menu or flips the switch; Esc closes. */
static void on_key(HWND w, UINT vk) {
    static const int order[] = { E_PILL0, E_PILL0 + 1, E_PILL0 + 2, E_PILL0 + 3, E_SEG0, E_TOGGLE, E_CLOSE };
    const int n = (int)(sizeof order / sizeof order[0]);
    if (vk == VK_ESCAPE) { DestroyWindow(w); return; }
    int seg = g_focus >= E_SEG0 && g_focus < E_TOGGLE;
    int pos = 0;
    for (int i = 0; i < n; i++) if (order[i] == (seg ? E_SEG0 : g_focus)) pos = i;
    if (!g_kbd || g_focus == E_NONE) {   /* first key press: show where focus is */
        g_kbd = 1;
        if (g_focus == E_NONE) g_focus = E_PILL0;
        if (vk == VK_TAB || vk == VK_LEFT || vk == VK_RIGHT || vk == VK_UP || vk == VK_DOWN) { InvalidateRect(w, NULL, FALSE); return; }
    }
    int back = GetKeyState(VK_SHIFT) < 0;
    if (seg && (vk == VK_LEFT || vk == VK_RIGHT)) {
        int k = delay_index() + (vk == VK_RIGHT ? 1 : -1);
        if (k >= 0 && k < 5) { g_cfg.delay_ms = DELAYS[k]; config_save(); g_focus = E_SEG0 + k; }
    } else if (vk == VK_TAB || vk == VK_LEFT || vk == VK_RIGHT || vk == VK_UP || vk == VK_DOWN) {
        int dir = (vk == VK_TAB) ? (back ? -1 : 1) : (vk == VK_LEFT || vk == VK_UP) ? -1 : 1;
        pos = (pos + dir + n) % n;
        g_focus = order[pos] == E_SEG0 ? E_SEG0 + delay_index() : order[pos];
    } else if (vk == VK_RETURN || vk == VK_SPACE) {
        if (!seg) { activate(w, g_focus); return; }
    } else return;
    InvalidateRect(w, NULL, FALSE);
}

static LRESULT CALLBACK settings_proc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    switch (m) {
    case WM_NCCALCSIZE: if (wp) return 0; break;   /* all client: no frame, DWM still rounds and backs it */
    case WM_NCHITTEST: return HTCLIENT;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: paint(w); return 0;
    case WM_ACTIVATE:   /* click elsewhere closes the panel, like a flyout */
        if (LOWORD(wp) == WA_INACTIVE && !g_in_menu) { g_closed_at = GetTickCount(); DestroyWindow(w); }
        return 0;
    case WM_MOUSEMOVE: {
        if (!g_tracking) { TRACKMOUSEEVENT te = { sizeof te, TME_LEAVE, w, 0 }; TrackMouseEvent(&te); g_tracking = 1; }
        int h = hit_test(GET_X_LPARAM(lp), GET_Y_LPARAM(lp));
        if (h != g_hover) { g_hover = h; InvalidateRect(w, NULL, FALSE); }
        SetCursor(LoadCursorW(NULL, IDC_ARROW));
        return 0;
    }
    case WM_MOUSELEAVE: g_tracking = 0; g_hover = E_NONE; InvalidateRect(w, NULL, FALSE); return 0;
    case WM_SETCURSOR: if (LOWORD(lp) == HTCLIENT) return TRUE; break;
    case WM_LBUTTONDOWN: g_kbd = 0; g_press = hit_test(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)); SetCapture(w); InvalidateRect(w, NULL, FALSE); return 0;
    case WM_LBUTTONUP: {
        ReleaseCapture();
        int e = hit_test(GET_X_LPARAM(lp), GET_Y_LPARAM(lp)), was = g_press;
        g_press = E_NONE;
        if (e != E_NONE && e == was) activate(w, e); else InvalidateRect(w, NULL, FALSE);
        return 0;
    }
    case WM_KEYDOWN: on_key(w, (UINT)wp); return 0;
    case WM_DPICHANGED: place_panel(w); InvalidateRect(w, NULL, FALSE); return 0;
    case WM_SETTINGCHANGE:
        if ((lp && !lstrcmpW((LPCWSTR)lp, L"ImmersiveColorSet")) || wp == SPI_SETHIGHCONTRAST) {
            apply_window_theme(w); InvalidateRect(w, NULL, FALSE);
        }
        return 0;
    case WM_DESTROY:
        g_win = NULL; g_hover = g_press = g_focus = E_NONE; g_tracking = g_kbd = 0;
        gdip_unload();
        app_trim_memory();
        return 0;
    }
    return DefWindowProcW(w, m, wp, lp);
}

int settings_is_open(void) { return g_win != NULL; }

void settings_open(void) {
    if (g_win) { SetForegroundWindow(g_win); return; }
    /* the tray click that just closed the panel (by taking focus) should not reopen it */
    if (GetTickCount() - g_closed_at < 300) return;
    if (!gdip_load()) return;
    static int registered;
    if (!registered) {
        WNDCLASSEXW wc = { sizeof wc };
        wc.lpfnWndProc = settings_proc;
        wc.hInstance = g_inst;
        wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
        wc.hIcon = LoadIconW(g_inst, MAKEINTRESOURCEW(IDI_APP));
        wc.lpszClassName = L"CornersSettings";
        RegisterClassExW(&wc);
        registered = 1;
    }
    g_autostart = autostart_get();
    /* a popup with a thick frame keeps DWM's rounded corners, shadow and acrylic; WM_NCCALCSIZE hides the frame */
    g_win = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, L"CornersSettings", L"Hot Corners",
                            WS_POPUP | WS_THICKFRAME, 0, 0, 1, 1, NULL, NULL, g_inst, NULL);
    if (!g_win) { gdip_unload(); return; }
    apply_window_theme(g_win);
    place_panel(g_win);
    ShowWindow(g_win, SW_SHOW);
    SetForegroundWindow(g_win);
}
