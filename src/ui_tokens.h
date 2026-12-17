#pragma once
// Shared visual tokens and GDI primitives. Included before the shell adapters
// so the canvas (empty state, page chrome) can use the same palette.

static constexpr int UI_HEADER_H = 44;
static constexpr int UI_TOOLBAR_H = 52;
static constexpr int UI_STATUS_H = 28;
static constexpr int UI_RADIUS = 8;
static constexpr int UI_CTRL_H = 32;

static COLORREF ChromeColor()  { return g_app.darkMode ? RGB(20,21,24)    : RGB(247,248,250); }
static COLORREF SurfaceColor() { return g_app.darkMode ? RGB(26,27,30)    : RGB(255,255,255); }
static COLORREF CanvasColor()  { return g_app.darkMode ? RGB(14,15,17)    : RGB(239,241,244); }
static COLORREF TextColor()    { return g_app.darkMode ? RGB(232,234,237) : RGB(27,31,36); }
static COLORREF MutedColor()   { return g_app.darkMode ? RGB(150,160,176) : RGB(104,114,133); }
static COLORREF BorderColor()  { return g_app.darkMode ? RGB(44,47,53)    : RGB(226,229,233); }
static COLORREF HairColor()    { return g_app.darkMode ? RGB(33,35,40)    : RGB(240,242,245); }
static COLORREF FieldColor()   { return g_app.darkMode ? RGB(35,37,42)    : RGB(242,244,247); }
static COLORREF HoverColor()   { return g_app.darkMode ? RGB(38,41,46)    : RGB(238,240,244); }
static COLORREF AccentColor()  { return g_app.darkMode ? RGB(86,142,255)  : RGB(37,99,235); }
static COLORREF AccentSoft()   { return g_app.darkMode ? RGB(30,44,68)    : RGB(232,240,254); }
static COLORREF DangerColor()  { return RGB(196,43,28); }
static COLORREF SubtleColor()  { return g_app.darkMode ? RGB(162,172,188) : RGB(94,105,123); }

static HFONT g_hSmall = nullptr;

static void SolidRect(HDC dc, RECT rc, COLORREF color) {
    auto b = CreateSolidBrush(color); FillRect(dc, &rc, b); DeleteObject(b);
}
static void FillRound(HDC dc, RECT rc, int radius, COLORREF color) {
    auto b = CreateSolidBrush(color); auto p = CreatePen(PS_SOLID, 1, color);
    auto ob = SelectObject(dc, b), op = SelectObject(dc, p);
    RoundRect(dc, rc.left, rc.top, rc.right, rc.bottom, radius * 2, radius * 2);
    SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(b); DeleteObject(p);
}
static void StrokeRound(HDC dc, RECT rc, int radius, COLORREF color) {
    auto p = CreatePen(PS_SOLID, 1, color);
    auto ob = SelectObject(dc, GetStockObject(NULL_BRUSH)), op = SelectObject(dc, p);
    RoundRect(dc, rc.left, rc.top, rc.right, rc.bottom, radius * 2, radius * 2);
    SelectObject(dc, ob); SelectObject(dc, op); DeleteObject(p);
}
static void Line(HDC dc, int x, int y, int x2, int y2, COLORREF color) {
    auto p = CreatePen(PS_SOLID, 1, color); auto old = SelectObject(dc, p);
    MoveToEx(dc, x, y, nullptr); LineTo(dc, x2, y2); SelectObject(dc, old); DeleteObject(p);
}
static void CrossGlyph(HDC dc, RECT rc, int size, COLORREF color) {
    int cx = (rc.left + rc.right) / 2, cy = (rc.top + rc.bottom) / 2, s = size / 2;
    Line(dc, cx - s, cy - s, cx + s, cy + s, color);
    Line(dc, cx - s, cy + s, cx + s, cy - s, color);
}
static void ChevronGlyph(HDC dc, RECT rc, int size, COLORREF color, bool left) {
    int cx = (rc.left + rc.right) / 2, cy = (rc.top + rc.bottom) / 2, s = size / 2;
    int dx = left ? -s / 2 : s / 2;
    Line(dc, cx - dx, cy - s, cx + dx, cy, color);
    Line(dc, cx + dx, cy, cx - dx, cy + s, color);
}
