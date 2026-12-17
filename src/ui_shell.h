#pragma once
#include "tool_accessibility.h"
// ---------------------------------------------------------------------------
// Win32 shell adapters for the Fpdf reader.
// Visual language: flat neutral surfaces, hairline separators, one accent
// colour, 8 DIP radii, icon-first toolbar. Document work stays in the reader.
// ---------------------------------------------------------------------------

#include "ui_tokens.h"

static HWND  g_hwndTabStrip = nullptr;
static RECT  g_rcPageField{};
static RECT  g_rcSearchField{};
static RECT  g_rcToolSeg{};
static int   g_sepX[6]{};
static int   g_sepCount = 0;
static int   g_tabHover = -1;
static bool  g_tabHoverClose = false;
static int   g_panelTop = 0;

static void DrawIcon(HDC dc, const wchar_t* glyph, RECT rc, COLORREF color) {
    SetTextColor(dc, color); SelectObject(dc, g_app.hIcons);
    DrawTextW(dc, glyph, -1, &rc, DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_NOPREFIX);
}

// Hover tracking: reliable even when a child's own mouse messages are consumed
// by other subclasses (tooltips). Runs on a light timer while the window is active.
static void UpdateHoverFromCursor() {
    POINT screen{}; GetCursorPos(&screen);
    HWND hit = WindowFromPoint(screen);
    int id = 0;
    if (hit && GetAncestor(hit, GA_ROOT) == g_app.hwndMain) id = GetDlgCtrlID(hit);
    if (id == g_app.hoverId) return;
    HWND previous = g_app.hoverId ? GetDlgItem(g_app.hwndMain, g_app.hoverId) : nullptr;
    g_app.hoverId = id;
    if (previous) InvalidateRect(previous, nullptr, FALSE);
    HWND current = id ? GetDlgItem(g_app.hwndMain, id) : nullptr;
    if (current) InvalidateRect(current, nullptr, FALSE);
}

static void ShowNotice(const std::wstring& text) {
    g_app.notice = text; g_app.noticeUntil = GetTickCount64() + 3500;
    SetTimer(g_app.hwndMain, 2, 3500, nullptr);
    InvalidateRect(g_app.hwndMain, nullptr, FALSE);
}

static void RecreateFonts() {
    for (HFONT* f : {&g_app.hFont, &g_app.hBold, &g_app.hIcons, &g_app.hTitle, &g_hSmall}) { if (*f) DeleteObject(*f); *f = nullptr; }
    auto font = [](int size, int weight, const wchar_t* face) {
        return CreateFontW(-Dip(size), 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, face);
    };
    const wchar_t* face = L"Segoe UI Variable Text";
    g_app.hFont  = font(14, FW_NORMAL,   face);
    g_app.hBold  = font(14, FW_SEMIBOLD, face);
    g_hSmall     = font(13, FW_NORMAL,   face);
    g_app.hTitle = font(20, FW_SEMIBOLD, face);
    g_app.hIcons = font(15, FW_NORMAL,   L"Segoe MDL2 Assets");
    EnumChildWindows(g_app.hwndMain, [](HWND child, LPARAM) -> BOOL {
        SendMessageW(child, WM_SETFONT, (WPARAM)g_app.hFont, TRUE); return TRUE;
    }, 0);
    if (g_app.hwndTab) TabCtrl_SetItemSize(g_app.hwndTab, Dip(220), Dip(32));
    if (g_app.hwndListSearch) SendMessageW(g_app.hwndListSearch, LB_SETITEMHEIGHT, 0, Dip(96));
    if (g_app.hwndListOutline) TreeView_SetItemHeight(g_app.hwndListOutline, Dip(30));
    if (g_hwndTabStrip) InvalidateRect(g_hwndTabStrip, nullptr, FALSE);
}

static void ApplyTheme() {
    if (!g_app.surfaceBrush) {
        auto ini = GetIniPath();
        g_app.themePreference = GetPrivateProfileIntW(L"Preferences", L"Theme", 0, ini.c_str());
        g_app.invertPages = GetPrivateProfileIntW(L"Preferences", L"InvertPages", 0, ini.c_str()) != 0;
    }
    DWORD light = 1, size = sizeof(light);
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                 L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &light, &size);
    g_app.darkMode = g_app.themePreference == 2 || (g_app.themePreference == 0 && !light);
    BOOL dark = g_app.darkMode; DwmSetWindowAttribute(g_app.hwndMain, 20, &dark, sizeof(dark));
    if (g_app.surfaceBrush) DeleteObject(g_app.surfaceBrush); g_app.surfaceBrush = CreateSolidBrush(SurfaceColor());
    if (g_app.fieldBrush) DeleteObject(g_app.fieldBrush);     g_app.fieldBrush = CreateSolidBrush(FieldColor());
    EnumChildWindows(g_app.hwndMain, [](HWND child, LPARAM) -> BOOL {
        SetWindowTheme(child, g_app.darkMode ? L"DarkMode_Explorer" : L"Explorer", nullptr);
        InvalidateRect(child, nullptr, TRUE); return TRUE;
    }, 0);
    TreeView_SetBkColor(g_app.hwndListOutline, SurfaceColor());
    TreeView_SetTextColor(g_app.hwndListOutline, TextColor());
    TreeView_SetLineColor(g_app.hwndListOutline, HairColor());
    wchar_t preference[8]; swprintf_s(preference, L"%d", g_app.themePreference);
    auto ini = GetIniPath();
    WritePrivateProfileStringW(L"Preferences", L"Theme", preference, ini.c_str());
    WritePrivateProfileStringW(L"Preferences", L"InvertPages", g_app.invertPages ? L"1" : L"0", ini.c_str());
    RedrawWindow(g_app.hwndMain, nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN);
}

static void SetReaderTool(reader::Tool tool) {
    g_app.isPanning = g_app.isSelectingArea = g_app.isSelectingText = false;
    if (GetCapture()) ReleaseCapture(); g_app.tool = tool;
    LayoutShell(g_app.hwndMain); SetFocus(g_app.hwndView);
    InvalidateRect(g_app.hwndMain, nullptr, FALSE); InvalidateRect(g_app.hwndView, nullptr, FALSE);
}

// ---------------------------------------------------------------------------
// Tab strip: owner painted pills. The native tab control stays alive, hidden,
// as the document/tab model (names, selection, TCN bookkeeping).
// ---------------------------------------------------------------------------
static std::wstring TabTitleFor(int index) {
    if (index < 0 || index >= (int)g_app.tabs.size()) return L"";
    const std::wstring& path = g_app.tabs[index].filePath;
    const wchar_t* file = wcsrchr(path.c_str(), L'\\');
    std::wstring name = file ? file + 1 : path;
    if (name.empty()) name = L"Fpdf";
    return name;
}
static int TabPillWidth(int index) {
    HDC dc = GetDC(g_app.hwndMain); HDC prev = nullptr;
    if (dc && g_app.hFont) prev = (HDC)SelectObject(dc, g_app.hFont);
    SIZE sz{ 0, 0 };
    std::wstring name = TabTitleFor(index);
    if (dc) GetTextExtentPoint32W(dc, name.c_str(), (int)name.size(), &sz);
    if (dc) { if (prev) SelectObject(dc, prev); ReleaseDC(g_app.hwndMain, dc); }
    return std::clamp<int>(sz.cx + Dip(70), Dip(136), Dip(260));
}
static int TabStripContentWidth() {
    if (!g_app.hwndTab) return 0;
    int total = Dip(4);
    int count = TabCtrl_GetItemCount(g_app.hwndTab);
    for (int i = 0; i < count; ++i) total += TabPillWidth(i) + Dip(4);
    return total;
}
static int TabHitTest(POINT pt, RECT* out, bool* close) {
    int count = g_app.hwndTab ? TabCtrl_GetItemCount(g_app.hwndTab) : 0;
    int x = Dip(4);
    for (int i = 0; i < count; ++i) {
        int w = TabPillWidth(i);
        RECT r{ x, Dip(7), x + w, Dip(7) + Dip(30) };
        if (PtInRect(&r, pt)) {
            if (out) *out = r;
            if (close) *close = pt.x >= r.right - Dip(26);
            return i;
        }
        x += w + Dip(4);
    }
    return -1;
}
static void SelectDocTab(int index) {
    if (index < 0 || index >= (int)g_app.tabs.size()) return;
    if (g_app.hwndTab) TabCtrl_SetCurSel(g_app.hwndTab, index);
    if (index != g_app.activeTab) { SaveCurrentTabState(); LoadTabState(index); }
    if (g_hwndTabStrip) InvalidateRect(g_hwndTabStrip, nullptr, FALSE);
}

static void PaintTabStrip(HWND hwnd) {
    PAINTSTRUCT ps; HDC dc = BeginPaint(hwnd, &ps);
    RECT rc{}; GetClientRect(hwnd, &rc);
    SolidRect(dc, rc, ChromeColor());
    SetBkMode(dc, TRANSPARENT);
    int count = g_app.hwndTab ? TabCtrl_GetItemCount(g_app.hwndTab) : 0;
    if (count == 0) {
        RECT hint{ Dip(48), 0, rc.right, rc.bottom };
        SetTextColor(dc, MutedColor()); if (g_hSmall) SelectObject(dc, g_hSmall);
        DrawTextW(dc, L"Belum ada dokumen terbuka", -1, &hint, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
        EndPaint(hwnd, &ps); return;
    }
    int x = Dip(4);
    for (int i = 0; i < count; ++i) {
        int w = TabPillWidth(i);
        RECT r{ x, Dip(7), x + w, Dip(7) + Dip(30) };
        bool active = i == g_app.activeTab, hover = i == g_tabHover;
        if (active) {
            FillRound(dc, r, Dip(UI_RADIUS), g_app.darkMode ? RGB(34,36,41) : SurfaceColor());
            StrokeRound(dc, r, Dip(UI_RADIUS), g_app.darkMode ? RGB(56,60,67) : BorderColor());
        }
        else if (hover) FillRound(dc, r, Dip(UI_RADIUS), g_app.darkMode ? RGB(32,34,39) : RGB(235,238,242));
        RECT label = r; label.left += Dip(12); label.right -= Dip(30);
        SetTextColor(dc, active ? TextColor() : MutedColor());
        SelectObject(dc, active ? g_app.hBold : g_app.hFont);
        DrawTextW(dc, TabTitleFor(i).c_str(), -1, &label, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
        if (active || hover) {
            RECT cb{ r.right - Dip(26), r.top, r.right - Dip(6), r.bottom };
            if (hover && g_tabHoverClose) {
                RECT bg = cb; InflateRect(&bg, -Dip(3), -Dip(6));
                FillRound(dc, bg, Dip(5), g_app.darkMode ? RGB(52,56,63) : RGB(226,230,236));
            }
            CrossGlyph(dc, cb, Dip(8), active ? MutedColor() : MutedColor());
        }
        x += w + Dip(4);
    }
    EndPaint(hwnd, &ps);
}

static LRESULT CALLBACK TabStripProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l) {
    switch (msg) {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: PaintTabStrip(hwnd); return 0;
    case WM_MOUSEMOVE: {
        POINT p{ GET_X_LPARAM(l), GET_Y_LPARAM(l) };
        RECT r{}; bool close = false; int index = TabHitTest(p, &r, &close);
        if (index != g_tabHover || close != g_tabHoverClose) {
            g_tabHover = index; g_tabHoverClose = close;
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        TRACKMOUSEEVENT t{ sizeof(t), TME_LEAVE, hwnd, 0 }; TrackMouseEvent(&t);
        return 0;
    }
    case WM_MOUSELEAVE:
        if (g_tabHover != -1 || g_tabHoverClose) { g_tabHover = -1; g_tabHoverClose = false; InvalidateRect(hwnd, nullptr, FALSE); }
        return 0;
    case WM_LBUTTONDOWN: {
        POINT p{ GET_X_LPARAM(l), GET_Y_LPARAM(l) };
        RECT r{}; bool close = false; int index = TabHitTest(p, &r, &close);
        if (index >= 0) {
            if (close) CloseTab(index); else SelectDocTab(index);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        POINT screen = p; ClientToScreen(hwnd, &screen);
        SendMessageW(g_app.hwndMain, WM_NCLBUTTONDOWN, HTCAPTION, MAKELPARAM(screen.x, screen.y));
        return 0;
    }
    case WM_LBUTTONDBLCLK: {
        POINT p{ GET_X_LPARAM(l), GET_Y_LPARAM(l) };
        if (TabHitTest(p, nullptr, nullptr) < 0)
            SendMessageW(g_app.hwndMain, WM_SYSCOMMAND, IsZoomed(g_app.hwndMain) ? SC_RESTORE : SC_MAXIMIZE, 0);
        return 0;
    }
    case WM_MBUTTONUP: {
        POINT p{ GET_X_LPARAM(l), GET_Y_LPARAM(l) };
        int index = TabHitTest(p, nullptr, nullptr);
        if (index >= 0) CloseTab(index);
        return 0;
    }
    case WM_RBUTTONUP: {
        POINT p{ GET_X_LPARAM(l), GET_Y_LPARAM(l) };
        int index = TabHitTest(p, nullptr, nullptr);
        HMENU menu = CreatePopupMenu();
        AppendMenuW(menu, MF_STRING | (index >= 0 ? 0 : MF_GRAYED), ID_BTN_OPEN, L"Buka PDF…");
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING, ID_BTN_MORE, L"Menu lainnya");
        POINT screen = p; ClientToScreen(hwnd, &screen);
        int cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, screen.x, screen.y, 0, g_app.hwndMain, nullptr);
        DestroyMenu(menu);
        if (cmd) SendMessageW(g_app.hwndMain, WM_COMMAND, cmd, 0);
        return 0;
    }
    case WM_SETCURSOR: SetCursor(LoadCursorW(nullptr, IDC_ARROW)); return TRUE;
    }
    return DefWindowProcW(hwnd, msg, w, l);
}

// ---------------------------------------------------------------------------
// Generic owner-draw chrome
// ---------------------------------------------------------------------------
enum class BtnStyle { Quiet, Field, Segment, Primary, Outline, Chip, Window };

static BtnStyle StyleFor(int id) {
    switch (id) {
    case ID_EMPTY_OPEN: return BtnStyle::Primary;
    case ID_EMPTY_RECENT: return BtnStyle::Outline;
    case ID_LBL_ZOOM: return BtnStyle::Field;
    case ID_BTN_TEXT: case ID_BTN_HAND_CURSOR: case ID_BTN_AREA_ZOOM: return BtnStyle::Segment;
    case ID_CHK_MATCH_CASE: case ID_CHK_WHOLE_WORD: return BtnStyle::Chip;
    case ID_BTN_WIN_MIN: case ID_BTN_WIN_MAX: case ID_BTN_WIN_CLOSE: return BtnStyle::Window;
    default: return BtnStyle::Quiet;
    }
}

static LRESULT CALLBACK ButtonProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {
    int id = GetDlgCtrlID(hwnd);
    if (msg == WM_GETOBJECT && LONG(l) == OBJID_CLIENT && (id == ID_BTN_TEXT || id == ID_BTN_HAND_CURSOR || id == ID_BTN_AREA_ZOOM))
        return ToolAccessibleObject(hwnd, w);
    if (msg == WM_MOUSEMOVE) {
        if (g_app.hoverId != id) { g_app.hoverId = id; InvalidateRect(hwnd, nullptr, FALSE); }
        TRACKMOUSEEVENT t{ sizeof(t), TME_LEAVE, hwnd, 0 }; TrackMouseEvent(&t);
    }
    if (msg == WM_MOUSELEAVE) { g_app.hoverId = 0; InvalidateRect(hwnd, nullptr, FALSE); }
    if (msg == WM_SETFOCUS || msg == WM_KILLFOCUS) InvalidateRect(hwnd, nullptr, FALSE);
    return DefSubclassProc(hwnd, msg, w, l);
}

static LRESULT CALLBACK TabProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {
    if (msg == WM_KEYDOWN && w == VK_DELETE) { CloseCurrentTab(); return 0; }
    return DefSubclassProc(hwnd, msg, w, l);
}

static LRESULT CALLBACK PanelProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l) {
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_LBUTTONDOWN && GET_X_LPARAM(l) >= Dip(g_app.sidebarWidth - 6)) {
        g_app.resizingSidebar = true; SetCapture(hwnd); return 0;
    }
    if (msg == WM_MOUSEMOVE && g_app.resizingSidebar) {
        g_app.preferredSidebar = std::clamp(MulDiv(GET_X_LPARAM(l), 96, g_app.dpi), 220, 360);
        LayoutShell(g_app.hwndMain); return 0;
    }
    if (msg == WM_LBUTTONUP) { g_app.resizingSidebar = false; if (GetCapture() == hwnd) ReleaseCapture(); return 0; }
    if (msg == WM_CAPTURECHANGED) { g_app.resizingSidebar = false; return 0; }
    if (msg == WM_SETCURSOR) {
        POINT p{}; GetCursorPos(&p); ScreenToClient(hwnd, &p);
        if (p.x >= Dip(g_app.sidebarWidth - 6)) { SetCursor(LoadCursorW(nullptr, IDC_SIZEWE)); return TRUE; }
    }
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps; HDC dc = BeginPaint(hwnd, &ps);
        RECT r{}; GetClientRect(hwnd, &r);
        SolidRect(dc, r, SurfaceColor()); SetBkMode(dc, TRANSPARENT);
        SelectObject(dc, g_app.hBold); SetTextColor(dc, TextColor());
        RECT title{ Dip(16), 0, r.right - Dip(48), Dip(48) };
        DrawTextW(dc, g_app.searchVisible ? L"Cari dalam dokumen" : L"Daftar isi", -1, &title,
                  DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
        Line(dc, 0, Dip(47), r.right, Dip(47), HairColor());
        Line(dc, r.right - 1, 0, r.right - 1, r.bottom, BorderColor());
        // Search field surface lives inside the panel window, so paint it here.
        if (g_app.searchVisible && !IsRectEmpty(&g_rcSearchField)) {
            RECT field = g_rcSearchField; OffsetRect(&field, 0, -Dip(g_panelTop));
            FillRound(dc, field, Dip(7), FieldColor());
            RECT icon = field; icon.left += Dip(10); icon.right = icon.left + Dip(18);
            DrawIcon(dc, L"\xE721", icon, MutedColor());
        }
        SelectObject(dc, g_app.hFont); SetTextColor(dc, MutedColor());
        if (g_app.outlineVisible && !g_app.searchVisible && g_app.outlineItems.empty()) {
            RECT empty{ Dip(16), Dip(64), r.right - Dip(16), Dip(120) };
            DrawTextW(dc, L"Dokumen ini tidak memiliki daftar isi.", -1, &empty, DT_WORDBREAK | DT_NOPREFIX);
        }
        if (g_app.searchVisible) {
            RECT hint{ Dip(16), r.bottom - Dip(30), r.right - Dip(16), r.bottom - Dip(8) };
            SelectObject(dc, g_hSmall);
            DrawTextW(dc, L"Enter berikutnya · Shift+Enter sebelumnya", -1, &hint,
                      DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
        }
        EndPaint(hwnd, &ps); return 0;
    }
    return DefWindowProcW(hwnd, msg, w, l);
}

static HWND MakeButton(HWND parent, int id, const wchar_t* label) {
    HWND h = CreateWindowW(L"BUTTON", label, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                           0, 0, 32, 32, parent, (HMENU)(INT_PTR)id, nullptr, nullptr);
    SetWindowSubclass(h, ButtonProc, 0, 0);
    SendMessageW(h, WM_SETFONT, (WPARAM)g_app.hFont, TRUE);
    return h;
}
static void AddTip(HWND child, const wchar_t* text) {
    TOOLINFOW ti{}; ti.cbSize = sizeof(ti); ti.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
    ti.hwnd = g_app.hwndMain; ti.uId = (UINT_PTR)child; ti.lpszText = (LPWSTR)text;
    SendMessageW(g_app.hwndTooltip, TTM_ADDTOOLW, 0, (LPARAM)&ti);
}

static void CreateShellControls(HWND hwnd) {
    RecreateFonts();
    WNDCLASSW panelClass{}; panelClass.lpfnWndProc = PanelProc; panelClass.hInstance = GetModuleHandleW(nullptr);
    panelClass.lpszClassName = L"FpdfPanel"; panelClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    RegisterClassW(&panelClass);
    g_app.hwndSidebar = CreateWindowW(panelClass.lpszClassName, L"Panel navigasi", WS_CHILD | WS_CLIPSIBLINGS,
                                      0, 0, 260, 400, hwnd, nullptr, panelClass.hInstance, nullptr);

    WNDCLASSW stripClass{}; stripClass.lpfnWndProc = TabStripProc; stripClass.hInstance = GetModuleHandleW(nullptr);
    stripClass.lpszClassName = L"FpdfTabStrip"; stripClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    stripClass.style = CS_DBLCLKS;
    RegisterClassW(&stripClass);
    g_hwndTabStrip = CreateWindowW(stripClass.lpszClassName, L"Tab dokumen", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                                   44, 0, 400, UI_HEADER_H, hwnd, nullptr, stripClass.hInstance, nullptr);

    g_app.hwndTooltip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr,
                                        WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
                                        CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
                                        hwnd, nullptr, nullptr, nullptr);
    SendMessageW(g_app.hwndTooltip, TTM_SETMAXTIPWIDTH, 0, Dip(380));

    // Hidden native tab control: keeps the tab model (names, selection, delete).
    g_app.hwndTab = CreateWindowExW(0, WC_TABCONTROLW, nullptr, WS_CHILD | WS_CLIPCHILDREN,
                                    0, 0, 1, 1, hwnd, (HMENU)ID_TAB_DOCS, nullptr, nullptr);
    SendMessageW(g_app.hwndTab, WM_SETFONT, (WPARAM)g_app.hFont, TRUE);
    TabCtrl_SetItemSize(g_app.hwndTab, Dip(220), Dip(32));
    SetWindowSubclass(g_app.hwndTab, TabProc, 0, 0);

    MakeButton(hwnd, ID_BTN_NEW_TAB, L"Buka tab baru");
    MakeButton(hwnd, ID_BTN_WIN_MIN, L"Minimalkan");
    MakeButton(hwnd, ID_BTN_WIN_MAX, L"Maksimalkan / pulihkan");
    MakeButton(hwnd, ID_BTN_WIN_CLOSE, L"Tutup aplikasi");
    MakeButton(hwnd, ID_BTN_OPEN, L"Buka PDF");
    MakeButton(hwnd, ID_BTN_OUTLINE, L"Daftar isi");
    MakeButton(hwnd, ID_BTN_PREV, L"Halaman sebelumnya");
    MakeButton(hwnd, ID_BTN_NEXT, L"Halaman berikutnya");

    g_app.hwndEditPage = CreateWindowExW(0, L"EDIT", L"0",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_CENTER | ES_NUMBER | ES_AUTOHSCROLL,
        0, 0, 50, 26, hwnd, (HMENU)ID_EDIT_PAGE, nullptr, nullptr);
    SendMessageW(g_app.hwndEditPage, EM_SETLIMITTEXT, 7, 0);
    SendMessageW(g_app.hwndEditPage, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, 0);

    g_app.hwndLblPages = CreateWindowW(L"STATIC", L"/ 0", WS_CHILD | WS_VISIBLE | SS_CENTERIMAGE,
                                       0, 0, 40, 32, hwnd, (HMENU)ID_LBL_PAGES, nullptr, nullptr);

    MakeButton(hwnd, ID_BTN_TEXT, L"Pilih teks");
    g_app.hwndBtnHand = MakeButton(hwnd, ID_BTN_HAND_CURSOR, L"Tangan");
    g_app.hwndBtnAreaZoom = MakeButton(hwnd, ID_BTN_AREA_ZOOM, L"Area zoom");
    MakeButton(hwnd, ID_BTN_ZOOM_OUT, L"Perkecil");
    g_app.hwndLblZoom = MakeButton(hwnd, ID_LBL_ZOOM, L"100%");
    MakeButton(hwnd, ID_BTN_ZOOM_IN, L"Perbesar");
    MakeButton(hwnd, ID_BTN_FIT_MENU, L"Sesuaikan");
    MakeButton(hwnd, ID_BTN_SEARCH, L"Cari");
    MakeButton(hwnd, ID_BTN_PRINT, L"Cetak");
    MakeButton(hwnd, ID_BTN_MORE, L"Menu lainnya");

    g_app.hwndListOutline = CreateWindowExW(0, WC_TREEVIEWW, nullptr,
        WS_CHILD | WS_TABSTOP | TVS_HASBUTTONS | TVS_LINESATROOT | TVS_SHOWSELALWAYS | TVS_NOHSCROLL,
        0, 0, 260, 400, hwnd, (HMENU)ID_LIST_OUTLINE, nullptr, nullptr);
    TreeView_SetItemHeight(g_app.hwndListOutline, Dip(30));

    g_app.hwndEditSearch = CreateWindowExW(0, L"EDIT", L"",
        WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL, 0, 0, 220, 26, hwnd, (HMENU)ID_EDIT_SEARCH, nullptr, nullptr);
    SendMessageW(g_app.hwndEditSearch, EM_SETCUEBANNER, TRUE, (LPARAM)L"Cari dalam dokumen");
    SendMessageW(g_app.hwndEditSearch, EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, Dip(12));

    g_app.hwndChkMatchCase = CreateWindowW(L"BUTTON", L"Aa", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
                                           0, 0, 36, 26, hwnd, (HMENU)ID_CHK_MATCH_CASE, nullptr, nullptr);
    g_app.hwndChkWholeWord = CreateWindowW(L"BUTTON", L"Kata utuh", WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
                                           0, 0, 94, 26, hwnd, (HMENU)ID_CHK_WHOLE_WORD, nullptr, nullptr);
    SetWindowSubclass(g_app.hwndChkMatchCase, ButtonProc, 0, 0);
    SetWindowSubclass(g_app.hwndChkWholeWord, ButtonProc, 0, 0);

    g_app.hwndLblSearchCount = CreateWindowW(L"STATIC", L"Ketik kata untuk mencari",
                                             WS_CHILD | SS_CENTERIMAGE | SS_ENDELLIPSIS,
                                             0, 0, 160, 22, hwnd, (HMENU)ID_LBL_SEARCH_COUNT, nullptr, nullptr);
    g_app.hwndBtnSearchPrev = MakeButton(hwnd, ID_BTN_SEARCH_PREV, L"Hasil sebelumnya");
    g_app.hwndBtnSearchNext = MakeButton(hwnd, ID_BTN_SEARCH_NEXT, L"Hasil berikutnya");
    g_app.hwndBtnSearchClose = MakeButton(hwnd, ID_BTN_SEARCH_CLOSE, L"Tutup pencarian");
    g_app.hwndPanelClose = MakeButton(hwnd, ID_PANEL_CLOSE, L"Tutup panel");
    g_app.hwndListSearch = CreateWindowExW(0, L"LISTBOX", nullptr,
        WS_CHILD | WS_TABSTOP | WS_VSCROLL | LBS_NOTIFY | LBS_OWNERDRAWFIXED | LBS_NOINTEGRALHEIGHT,
        0, 0, 260, 400, hwnd, (HMENU)ID_LIST_SEARCH_RESULTS, nullptr, nullptr);
    SendMessageW(g_app.hwndListSearch, LB_SETITEMHEIGHT, 0, Dip(96));

    EnumChildWindows(hwnd, [](HWND child, LPARAM) -> BOOL {
        SendMessageW(child, WM_SETFONT, (WPARAM)g_app.hFont, TRUE); return TRUE;
    }, 0);

    AddTip(GetDlgItem(hwnd, ID_BTN_OPEN), L"Buka PDF (Ctrl+O)");
    AddTip(GetDlgItem(hwnd, ID_BTN_OUTLINE), L"Daftar isi");
    AddTip(GetDlgItem(hwnd, ID_BTN_TEXT), L"Pilih teks · seret pada satu halaman");
    AddTip(g_app.hwndBtnHand, L"Tangan · seret untuk menggeser (Space sementara)");
    AddTip(g_app.hwndBtnAreaZoom, L"Area zoom · seret area (Shift sementara)");
    AddTip(GetDlgItem(hwnd, ID_BTN_SEARCH), L"Cari dalam dokumen (Ctrl+F)");
    AddTip(GetDlgItem(hwnd, ID_BTN_PRINT), L"Cetak (Ctrl+P)");
    AddTip(g_app.hwndEditPage, L"Nomor halaman · tekan Enter untuk berpindah");
    AddTip(GetDlgItem(hwnd, ID_LBL_ZOOM), L"Zoom dan sesuaikan halaman");
    AddTip(GetDlgItem(hwnd, ID_BTN_MORE), L"Tampilan, tema, salin, file terbaru dan bantuan");
    AddTip(GetDlgItem(hwnd, ID_BTN_NEW_TAB), L"Buka PDF di tab baru (Ctrl+O)");
}

static void Place(HWND h, int x, int y, int w, int height, bool show = true) {
    if (!h) return;
    ShowWindow(h, show ? SW_SHOW : SW_HIDE);
    if (show) MoveWindow(h, Dip(x), Dip(y), Dip(std::max(1, w)), Dip(std::max(1, height)), TRUE);
}

static void LayoutShell(HWND hwnd) {
    if (!hwnd || !g_app.hwndView) return;
    RECT r{}; GetClientRect(hwnd, &r);
    int w = MulDiv(r.right, 96, g_app.dpi), h = MulDiv(r.bottom, 96, g_app.dpi);
    bool doc = g_app.doc != nullptr;
    bool panel = g_app.searchVisible || g_app.outlineVisible;
    bool compact = w < 1000, tiny = w < 860;
    int top = UI_HEADER_H + UI_TOOLBAR_H;
    int side = std::clamp(g_app.preferredSidebar, 220, 360);
    g_app.sidebarWidth = side;

    // Header: window controls, tab strip, new-tab button
    Place(GetDlgItem(hwnd, ID_BTN_WIN_MIN), w - 138, 0, 46, UI_HEADER_H);
    Place(GetDlgItem(hwnd, ID_BTN_WIN_MAX), w - 92, 0, 46, UI_HEADER_H);
    Place(GetDlgItem(hwnd, ID_BTN_WIN_CLOSE), w - 46, 0, 46, UI_HEADER_H);
    if (g_hwndTabStrip)
        MoveWindow(g_hwndTabStrip, Dip(44), 0, Dip(std::max(40, w - 44 - 138)), Dip(UI_HEADER_H), TRUE);
    UpdateNewTabButtonPos(hwnd);

    // Toolbar
    int x = 12, y = UI_HEADER_H + 10;
    g_sepCount = 0;
    auto gap = [&](int amount) { x += amount; };
    auto separator = [&]() { x += 9; if (g_sepCount < 6) g_sepX[g_sepCount++] = x; x += 10; };
    auto item = [&](int id, int width, bool show = true) {
        Place(GetDlgItem(hwnd, id), x, y, width, UI_CTRL_H, show);
        if (show) x += width + 4;
    };

    item(ID_BTN_OPEN, compact ? 36 : 104);
    if (doc) {
        separator();
        item(ID_BTN_PREV, 28);
        RECT pageField{ Dip(x), Dip(y), Dip(x + (tiny ? 42 : 46)), Dip(y + UI_CTRL_H) };
        g_rcPageField = pageField;
        Place(g_app.hwndEditPage, x + 6, y + 4, (tiny ? 42 : 46) - 12, UI_CTRL_H - 8);
        x += (tiny ? 42 : 46) + 2;
        item(ID_LBL_PAGES, tiny ? 32 : 40);
        item(ID_BTN_NEXT, 28);
        separator();
        RECT seg{ Dip(x), Dip(y), Dip(x + 110), Dip(y + UI_CTRL_H) };
        g_rcToolSeg = seg;
        int sy = y + 3, sh = UI_CTRL_H - 6;
        Place(GetDlgItem(hwnd, ID_BTN_TEXT), x + 3, sy, 34, sh);
        Place(GetDlgItem(hwnd, ID_BTN_HAND_CURSOR), x + 39, sy, 34, sh);
        Place(GetDlgItem(hwnd, ID_BTN_AREA_ZOOM), x + 73, sy, 34, sh);
        x += 110 + 4;
        separator();
        item(ID_BTN_ZOOM_OUT, 28, !tiny);
        item(ID_LBL_ZOOM, compact ? 62 : 72);
        item(ID_BTN_ZOOM_IN, 28, !tiny);
    } else {
        g_rcPageField = RECT{};
        g_rcToolSeg = RECT{};
        g_sepCount = 0;
        Place(g_app.hwndEditPage, 0, 0, 1, 1, false);
        Place(g_app.hwndLblPages, 0, 0, 1, 1, false);
        for (int id : { ID_BTN_PREV, ID_BTN_NEXT, ID_BTN_TEXT, ID_BTN_HAND_CURSOR, ID_BTN_AREA_ZOOM,
                        ID_BTN_ZOOM_OUT, ID_LBL_ZOOM, ID_BTN_ZOOM_IN })
            Place(GetDlgItem(hwnd, id), 0, 0, 1, 1, false);
    }
    Place(GetDlgItem(hwnd, ID_BTN_FIT_MENU), 0, 0, 1, 1, false);

    // Right cluster
    int right = w - 12;
    auto rightItem = [&](int id, int width, bool show = true) {
        if (!show) { Place(GetDlgItem(hwnd, id), 0, 0, 1, 1, false); return; }
        right -= width; Place(GetDlgItem(hwnd, id), right, y, width, UI_CTRL_H, true); right -= 4;
    };
    rightItem(ID_BTN_MORE, 32);
    rightItem(ID_BTN_PRINT, 32, doc && !compact);
    rightItem(ID_BTN_SEARCH, 32, doc);
    rightItem(ID_BTN_OUTLINE, 32, doc);
    if (x > right - 8) Place(GetDlgItem(hwnd, ID_BTN_PRINT), 0, 0, 1, 1, false);

    // Canvas + sidebar
    int panelTop = top, panelBot = h - UI_STATUS_H;
    g_panelTop = panelTop;
    int panelH = std::max(40, panelBot - panelTop);
    int sideW = (panel && (w < 900 || !panel)) ? side : side;
    int canvasX = panel ? side : 0;
    Place(g_app.hwndView, canvasX, panelTop, w - canvasX, panelH);
    Place(g_app.hwndSidebar, 0, panelTop, sideW, panelH, panel);
    if (panel) SetWindowPos(g_app.hwndSidebar, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);

    Place(g_app.hwndPanelClose, sideW - 38, panelTop + 11, 26, 26, panel);
    Place(g_app.hwndListOutline, 10, panelTop + 56, sideW - 20, panelH - 68, panel && !g_app.searchVisible);

    RECT searchField{ Dip(16), Dip(panelTop + 56), Dip(sideW - 16), Dip(panelTop + 56 + 36) };
    g_rcSearchField = searchField;
    Place(g_app.hwndEditSearch, 16 + 30, panelTop + 56 + 7, sideW - 16 - 30 - 14, 22, g_app.searchVisible);
    Place(g_app.hwndChkMatchCase, 16, panelTop + 100, 36, 26, g_app.searchVisible);
    Place(g_app.hwndChkWholeWord, 56, panelTop + 100, 94, 26, g_app.searchVisible);
    Place(g_app.hwndLblSearchCount, 16, panelTop + 138, sideW - 32 - 64, 26, g_app.searchVisible);
    Place(g_app.hwndBtnSearchPrev, sideW - 58, panelTop + 138, 26, 26, g_app.searchVisible);
    Place(g_app.hwndBtnSearchNext, sideW - 30, panelTop + 138, 26, 26, g_app.searchVisible);
    Place(g_app.hwndBtnSearchClose, 0, 0, 1, 1, false);
    Place(g_app.hwndListSearch, 10, panelTop + 172, sideW - 20, panelH - 184, g_app.searchVisible);

    if (panel) for (HWND child : { g_app.hwndListOutline, g_app.hwndEditSearch, g_app.hwndChkMatchCase,
                                   g_app.hwndChkWholeWord, g_app.hwndLblSearchCount, g_app.hwndBtnSearchPrev,
                                   g_app.hwndBtnSearchNext, g_app.hwndPanelClose, g_app.hwndListSearch })
        SetWindowPos(child, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);

    // Empty state actions
    int centerX = canvasX + (w - canvasX) / 2;
    int centerY = panelTop + panelH / 2;
    Place(g_app.hwndEmptyOpen, centerX - 134, centerY + 34, 130, 38, !doc);
    Place(g_app.hwndEmptyRecent, centerX + 4, centerY + 34, 130, 38, !doc);
    if (!doc) for (HWND child : { g_app.hwndEmptyOpen, g_app.hwndEmptyRecent })
        SetWindowPos(child, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);

    for (int id : { ID_BTN_OUTLINE, ID_BTN_PREV, ID_EDIT_PAGE, ID_BTN_NEXT, ID_BTN_TEXT, ID_BTN_HAND_CURSOR,
                    ID_BTN_AREA_ZOOM, ID_BTN_ZOOM_OUT, ID_LBL_ZOOM, ID_BTN_ZOOM_IN, ID_BTN_SEARCH, ID_BTN_PRINT })
        EnableWindow(GetDlgItem(hwnd, id), doc);
    if (doc) {
        EnableWindow(GetDlgItem(hwnd, ID_BTN_PREV), GetCurrentPageIndex() > 0);
        EnableWindow(GetDlgItem(hwnd, ID_BTN_NEXT), GetCurrentPageIndex() < int(g_app.pages.size()) - 1);
    }
    RecalcLayout();
    InvalidateRect(hwnd, nullptr, FALSE);
    if (g_hwndTabStrip) InvalidateRect(g_hwndTabStrip, nullptr, FALSE);
    if (panel) InvalidateRect(g_app.hwndSidebar, nullptr, FALSE);
}

static void RefreshOutline() {
    if (!g_app.hwndListOutline) return;
    TreeView_DeleteAllItems(g_app.hwndListOutline);
    std::vector<HTREEITEM> parents;
    for (size_t i = 0; i < g_app.outlineItems.size(); i++) {
        const auto& o = g_app.outlineItems[i];
        int d = std::min(o.depth, int(parents.size())); parents.resize(d);
        std::wstring label = o.title + L"     " + std::to_wstring(o.pageIndex + 1);
        TVINSERTSTRUCTW insert{}; insert.hParent = d ? parents[d - 1] : TVI_ROOT;
        insert.hInsertAfter = TVI_LAST; insert.item.mask = TVIF_TEXT | TVIF_PARAM;
        insert.item.pszText = (LPWSTR)label.c_str(); insert.item.lParam = (LPARAM)i;
        auto node = TreeView_InsertItem(g_app.hwndListOutline, &insert);
        parents.push_back(node);
    }
    auto root = TreeView_GetRoot(g_app.hwndListOutline);
    while (root) { TreeView_Expand(g_app.hwndListOutline, root, TVE_EXPAND); root = TreeView_GetNextSibling(g_app.hwndListOutline, root); }
}

static void RefreshSearchList() {
    if (!g_app.hwndListSearch) return;
    SendMessageW(g_app.hwndListSearch, LB_RESETCONTENT, 0, 0);
    for (size_t i = 0; i < g_app.searchResults.size(); i++)
        SendMessageW(g_app.hwndListSearch, LB_ADDSTRING, 0, (LPARAM)i);
    if (g_app.activeMatch >= 0) SendMessageW(g_app.hwndListSearch, LB_SETCURSEL, g_app.activeMatch, 0);
    std::wstring count = g_app.searchResults.empty()
        ? L"Ketik kata untuk mencari"
        : L"Hasil " + std::to_wstring(g_app.activeMatch + 1) + L" dari " + std::to_wstring(g_app.searchResults.size());
    SetWindowTextW(g_app.hwndLblSearchCount, count.c_str());
    InvalidateRect(g_app.hwndListSearch, nullptr, TRUE);
}

static const wchar_t* IconFor(int id) {
    switch (id) {
    case ID_BTN_OPEN: case ID_EMPTY_OPEN: return L"\xE8E5";
    case ID_BTN_OUTLINE: return L"\xE8A0";
    case ID_BTN_PREV: case ID_BTN_SEARCH_PREV: return L"\xE76B";
    case ID_BTN_NEXT: case ID_BTN_SEARCH_NEXT: return L"\xE76C";
    case ID_BTN_TEXT: return L"\xE8B0";
    case ID_BTN_HAND_CURSOR: return L"\xE7C9";
    case ID_BTN_AREA_ZOOM: return L"\xE71E";
    case ID_BTN_ZOOM_OUT: return L"\xE738";
    case ID_BTN_ZOOM_IN: case ID_BTN_NEW_TAB: return L"\xE710";
    case ID_BTN_SEARCH: return L"\xE721";
    case ID_BTN_PRINT: return L"\xE749";
    case ID_BTN_MORE: return L"\xE712";
    case ID_PANEL_CLOSE: return L"\xE8BB";
    case ID_EMPTY_RECENT: return L"\xE81C";
    default: return L"";
    }
}

static void DrawWindowGlyph(HDC dc, int id, RECT r, COLORREF fg) {
    int cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2;
    int s = Dip(5);
    if (id == ID_BTN_WIN_MIN) { Line(dc, cx - s, cy, cx + s, cy, fg); return; }
    if (id == ID_BTN_WIN_MAX) {
        if (IsZoomed(g_app.hwndMain)) {
            RECT a{ cx - s, cy - s + 2, cx + s - 2, cy + s };
            StrokeRound(dc, a, 1, fg);
            RECT b{ cx - s + 2, cy - s, cx + s, cy + s - 2 };
            StrokeRound(dc, b, 1, fg);
        } else {
            RECT a{ cx - s, cy - s, cx + s, cy + s };
            StrokeRound(dc, a, 1, fg);
        }
        return;
    }
    if (id == ID_BTN_WIN_CLOSE) CrossGlyph(dc, r, Dip(9), fg);
}

// Truncate text with a trailing ellipsis so it fits a measured box without
// cutting a line in half (used by the search result snippets).
static std::wstring TruncateToHeight(HDC dc, const std::wstring& text, int width, int maxHeight, UINT flags) {
    if (text.empty() || width <= 0 || maxHeight <= 0) return text;
    RECT calc{ 0, 0, width, 0 };
    DrawTextW(dc, text.c_str(), -1, &calc, flags | DT_CALCRECT);
    if (calc.bottom <= maxHeight) return text;
    std::wstring candidate = text;
    for (int guard = 0; guard < 24 && !candidate.empty(); ++guard) {
        int keep = std::max<int>(1, int(candidate.size()) - 6);
        std::wstring cut = candidate.substr(0, keep);
        size_t space = cut.rfind(L' ');
        if (space != std::wstring::npos && space > 8) cut.resize(space);
        cut += L"…";
        RECT c2{ 0, 0, width, 0 };
        DrawTextW(dc, cut.c_str(), -1, &c2, flags | DT_CALCRECT);
        if (c2.bottom <= maxHeight) return cut;
        candidate = candidate.substr(0, keep);
    }
    return candidate + L"…";
}

static LRESULT DrawShellItem(DRAWITEMSTRUCT* d) {
    if (!d) return FALSE;
    HDC dc = d->hDC; RECT r = d->rcItem;
    SetBkMode(dc, TRANSPARENT);
    int id = d->CtlID;

    if (d->CtlType == ODT_LISTBOX) {
        SolidRect(dc, r, SurfaceColor());
        if (d->itemID >= g_app.searchResults.size()) return TRUE;
        auto& m = g_app.searchResults[d->itemID];
        bool active = (d->itemState & ODS_SELECTED) != 0;
        RECT card = r; InflateRect(&card, -Dip(6), -Dip(2));
        if (active) { FillRound(dc, card, Dip(7), AccentSoft()); StrokeRound(dc, card, Dip(7), g_app.darkMode ? RGB(45,68,105) : RGB(205,222,250)); }
        RECT text = card; text.left += Dip(12); text.right -= Dip(12);
        text.top += Dip(10); text.bottom = text.top + Dip(18);
        SelectObject(dc, g_hSmall); SetTextColor(dc, active ? AccentColor() : MutedColor());
        std::wstring label = L"Halaman " + std::to_wstring(m.pageIndex + 1);
        DrawTextW(dc, label.c_str(), -1, &text, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
        text.top += Dip(22); text.bottom = card.bottom - Dip(8);
        SelectObject(dc, g_app.hFont); SetTextColor(dc, TextColor());
        std::wstring snippet = TruncateToHeight(dc, m.snippet, text.right - text.left,
                                                text.bottom - text.top, DT_WORDBREAK | DT_NOPREFIX);
        DrawTextW(dc, snippet.c_str(), -1, &text, DT_WORDBREAK | DT_NOPREFIX);
        if (d->itemState & ODS_FOCUS) { RECT f = card; InflateRect(&f, -Dip(2), -Dip(2)); DrawFocusRect(dc, &f); }
        return TRUE;
    }
    if (d->CtlType == ODT_BUTTON) {
        RECT client{}; GetClientRect(g_app.hwndMain, &client);
        int width = MulDiv(client.right, 96, g_app.dpi);
        BtnStyle style = StyleFor(id);
        bool doc = g_app.doc != nullptr, disabled = (d->itemState & ODS_DISABLED) != 0;
        bool hover = g_app.hoverId == id, pressed = (d->itemState & ODS_SELECTED) != 0;
        bool checked = SendMessageW(d->hwndItem, BM_GETCHECK, 0, 0) == BST_CHECKED;
        COLORREF bg = SurfaceColor(), fg = TextColor(), border = SurfaceColor();
        bool drawBg = false, drawBorder = false, radius = Dip(UI_RADIUS);

        auto activeTool = [&]() {
            switch (id) {
            case ID_BTN_TEXT: return g_app.tool == reader::Tool::Text;
            case ID_BTN_HAND_CURSOR: return g_app.tool == reader::Tool::Hand;
            case ID_BTN_AREA_ZOOM: return g_app.tool == reader::Tool::Area;
            }
            return false;
        }();

        switch (style) {
        case BtnStyle::Primary:
            bg = AccentColor(); fg = RGB(255,255,255); drawBg = true;
            if (disabled) { bg = FieldColor(); fg = MutedColor(); }
            else if (pressed) bg = g_app.darkMode ? RGB(64,116,224) : RGB(29,78,190);
            else if (hover) bg = g_app.darkMode ? RGB(96,150,255) : RGB(45,112,244);
            break;
        case BtnStyle::Outline:
            bg = SurfaceColor(); fg = TextColor(); border = BorderColor(); drawBg = drawBorder = true;
            if (disabled) fg = MutedColor();
            else if (hover || pressed) bg = HoverColor();
            break;
        case BtnStyle::Field:
            bg = FieldColor(); fg = TextColor(); drawBg = true;
            if (disabled) fg = MutedColor();
            else if (hover) bg = g_app.darkMode ? RGB(44,47,53) : RGB(234,237,241);
            break;
        case BtnStyle::Segment:
            bg = FieldColor(); fg = MutedColor(); drawBg = true;
            if (!doc) fg = g_app.darkMode ? RGB(80,86,96) : RGB(178,185,195);
            else if (activeTool) { bg = AccentSoft(); fg = AccentColor(); }
            else if (hover) { bg = g_app.darkMode ? RGB(46,50,57) : RGB(228,232,238); fg = TextColor(); }
            radius = Dip(6);
            break;
        case BtnStyle::Chip:
            bg = FieldColor(); fg = checked ? AccentColor() : MutedColor(); drawBg = true;
            if (checked) { bg = AccentSoft(); drawBorder = true; border = g_app.darkMode ? RGB(45,68,105) : RGB(205,222,250); }
            else if (hover) bg = g_app.darkMode ? RGB(44,47,53) : RGB(236,239,243);
            radius = Dip(6);
            break;
        case BtnStyle::Window:
            bg = ChromeColor(); fg = g_app.darkMode ? RGB(200,205,214) : RGB(70,78,90);
            if (hover || pressed) {
                drawBg = true;
                if (id == ID_BTN_WIN_CLOSE) { bg = DangerColor(); fg = RGB(255,255,255); }
                else bg = g_app.darkMode ? RGB(38,41,47) : RGB(232,235,240);
            }
            radius = 0;
            break;
        case BtnStyle::Quiet:
            if ((id == ID_BTN_SEARCH && g_app.searchVisible) || (id == ID_BTN_OUTLINE && g_app.outlineVisible)) {
                bg = AccentSoft(); fg = AccentColor(); drawBg = true;
            } else if (hover || pressed) { bg = HoverColor(); fg = TextColor(); drawBg = true; }
            if (disabled) fg = g_app.darkMode ? RGB(80,86,96) : RGB(178,185,195);
            radius = Dip(UI_RADIUS);
            break;
        }

        // Base fill so rounded corners blend into their surface
        SolidRect(dc, r, style == BtnStyle::Window ? ChromeColor()
                            : (style == BtnStyle::Segment ? FieldColor() : SurfaceColor()));
        if (drawBg) {
            if (radius) FillRound(dc, r, radius, bg);
            else { SolidRect(dc, r, bg); }
        }
        if (drawBorder) StrokeRound(dc, r, radius, border);

        if (style == BtnStyle::Window) { DrawWindowGlyph(dc, id, r, fg); 
            if (d->itemState & ODS_FOCUS) DrawFocusRect(dc, &r);
            return TRUE; }

        wchar_t label[128]{}; GetWindowTextW(d->hwndItem, label, 128);
        std::wstring text = label;
        const wchar_t* icon = IconFor(id);
        bool hasIcon = *icon != 0;
        bool isChip = style == BtnStyle::Chip;
        bool isZoom = id == ID_LBL_ZOOM;
        bool showText = isChip || isZoom || id == ID_EMPTY_OPEN || id == ID_EMPTY_RECENT ||
                        (id == ID_BTN_OPEN && width >= 1000);
        SetTextColor(dc, fg);
        RECT content = r;
        if (hasIcon) {
            SelectObject(dc, g_app.hIcons);
            RECT ir = r;
            if (showText) { ir.left += Dip(10); ir.right = ir.left + Dip(20); content.left = ir.right + Dip(6); }
            DrawTextW(dc, icon, -1, &ir, DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_NOPREFIX);
        }
        if (showText) {
            if (isChip) { SelectObject(dc, checked ? g_app.hBold : g_app.hFont); }
            else if (id == ID_EMPTY_OPEN || id == ID_EMPTY_RECENT) SelectObject(dc, g_app.hBold);
            else if (isZoom) SelectObject(dc, g_app.hFont);
            else SelectObject(dc, g_app.hFont);
            if (isZoom) content.right -= Dip(18);
            DrawTextW(dc, text.c_str(), -1, &content,
                      DT_SINGLELINE | DT_VCENTER | (hasIcon ? DT_LEFT : DT_CENTER) | DT_NOPREFIX | DT_END_ELLIPSIS);
            if (isZoom) {
                RECT arrow = r; arrow.left = r.right - Dip(20); arrow.right = r.right - Dip(6);
                ChevronGlyph(dc, arrow, Dip(9), fg, false);
            }
        }
        if (d->itemState & ODS_FOCUS) {
            RECT f = r; InflateRect(&f, -Dip(2), -Dip(2));
            if (radius) StrokeRound(dc, f, radius, AccentColor()); else DrawFocusRect(dc, &f);
        }
        return TRUE;
    }
    return FALSE;
}

static void PaintShell(HWND hwnd) {
    PAINTSTRUCT ps; HDC dc = BeginPaint(hwnd, &ps);
    RECT r{}; GetClientRect(hwnd, &r);
    int w = r.right, h = r.bottom;
    SolidRect(dc, r, SurfaceColor());
    SetBkMode(dc, TRANSPARENT);

    // Header
    int headerH = Dip(UI_HEADER_H);
    SolidRect(dc, { 0, 0, w, headerH }, ChromeColor());
    RECT logo{ Dip(12), Dip(9), Dip(12) + Dip(26), Dip(9) + Dip(26) };
    FillRound(dc, logo, Dip(7), AccentColor());
    SelectObject(dc, g_app.hBold); SetTextColor(dc, RGB(255,255,255));
    DrawTextW(dc, L"F", -1, &logo, DT_SINGLELINE | DT_VCENTER | DT_CENTER);
    Line(dc, 0, headerH - 1, w, headerH - 1, BorderColor());

    // Toolbar
    int toolbarTop = headerH, toolbarH = Dip(UI_TOOLBAR_H);
    SolidRect(dc, { 0, toolbarTop, w, toolbarTop + toolbarH }, SurfaceColor());
    Line(dc, 0, toolbarTop + toolbarH - 1, w, toolbarTop + toolbarH - 1, BorderColor());
    for (int i = 0; i < g_sepCount; ++i) {
        int sx = g_sepX[i];
        Line(dc, sx, toolbarTop + Dip(17), sx, toolbarTop + toolbarH - Dip(17), HairColor());
    }
    if (!IsRectEmpty(&g_rcPageField)) FillRound(dc, g_rcPageField, Dip(7), FieldColor());
    if (!IsRectEmpty(&g_rcToolSeg)) { FillRound(dc, g_rcToolSeg, Dip(8), FieldColor()); StrokeRound(dc, g_rcToolSeg, Dip(8), BorderColor()); }

    // Status bar
    int statusTop = h - Dip(UI_STATUS_H);
    if (statusTop > 0) {
        SolidRect(dc, { 0, statusTop, w, h }, SurfaceColor());
        Line(dc, 0, statusTop, w, statusTop, BorderColor());
        SelectObject(dc, g_hSmall); SetTextColor(dc, SubtleColor());
        RECT left{ Dip(14), statusTop, w / 2, h };
        std::wstring leftText;
        if (!g_app.notice.empty()) leftText = g_app.notice;
        else if (g_app.doc) leftText = L"Halaman " + std::to_wstring(GetCurrentPageIndex() + 1) + L" dari " + std::to_wstring(g_app.pages.size());
        else leftText = L"Siap membaca";
        DrawTextW(dc, leftText.c_str(), -1, &left, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
        if (MulDiv(w, 96, g_app.dpi) >= 900) {
            RECT mid{ w / 2 - Dip(220), statusTop, w / 2 + Dip(220), h };
            const wchar_t* hint = !g_app.doc ? L"Seret PDF ke jendela atau tekan Ctrl+O"
                : g_app.tool == reader::Tool::Hand ? L"Tangan · seret halaman, Space untuk geser sementara"
                : g_app.tool == reader::Tool::Area ? L"Area zoom · seret kotak untuk memperbesar"
                : L"Pilih teks · seret untuk menyalin";
            DrawTextW(dc, hint, -1, &mid, DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
        }
        if (g_app.doc) {
            wchar_t zoom[16]; swprintf_s(zoom, L"%d%%", int(std::round(g_app.zoom * 100)));
            RECT right{ w - Dip(76), statusTop, w - Dip(14), h };
            DrawTextW(dc, zoom, -1, &right, DT_SINGLELINE | DT_VCENTER | DT_RIGHT | DT_NOPREFIX);
        }
    }

    // Notice toast
    if (!g_app.notice.empty()) {
        HDC measure = dc; SelectObject(measure, g_hSmall);
        SIZE sz{}; GetTextExtentPoint32W(measure, g_app.notice.c_str(), (int)g_app.notice.size(), &sz);
        int tw = std::min<int>(w - Dip(40), int(sz.cx) + Dip(36)), th = Dip(34);
        RECT toast{ (w - tw) / 2, statusTop - th - Dip(14), (w - tw) / 2 + tw, statusTop - Dip(14) };
        FillRound(dc, toast, Dip(9), g_app.darkMode ? RGB(38,41,47) : RGB(33,37,44));
        SetTextColor(dc, RGB(255,255,255));
        DrawTextW(dc, g_app.notice.c_str(), -1, &toast, DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_END_ELLIPSIS | DT_NOPREFIX);
    }
    EndPaint(hwnd, &ps);
}

static void PopupCommand(HWND hwnd, HMENU menu, int button) {
    RECT r{}; GetWindowRect(GetDlgItem(hwnd, button), &r);
    int command = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTALIGN, r.right, r.bottom + Dip(4), 0, hwnd, nullptr);
    DestroyMenu(menu);
    if (command) SendMessageW(hwnd, WM_COMMAND, command, 0);
}
static void AddFitItems(HMENU menu) {
    AppendMenuW(menu, MF_STRING | (g_app.fitMode == FIT_WIDTH ? MF_CHECKED : 0), ID_BTN_FIT_WIDTH, L"Sesuaikan lebar");
    AppendMenuW(menu, MF_STRING | (g_app.fitMode == FIT_PAGE ? MF_CHECKED : 0), ID_BTN_FIT_PAGE, L"Sesuaikan halaman\tCtrl+0");
    AppendMenuW(menu, MF_STRING | (g_app.fitMode == FIT_HEIGHT ? MF_CHECKED : 0), ID_BTN_FIT_HEIGHT, L"Sesuaikan tinggi");
}
static void ShowFitMenu(HWND hwnd) { auto menu = CreatePopupMenu(); AddFitItems(menu); PopupCommand(hwnd, menu, ID_LBL_ZOOM); }
static void ShowToolMenu(HWND hwnd) {
    auto menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING | (g_app.tool == reader::Tool::Text ? MF_CHECKED : 0), ID_BTN_TEXT, L"Pilih teks");
    AppendMenuW(menu, MF_STRING | (g_app.tool == reader::Tool::Hand ? MF_CHECKED : 0), ID_BTN_HAND_CURSOR, L"Tangan");
    AppendMenuW(menu, MF_STRING | (g_app.tool == reader::Tool::Area ? MF_CHECKED : 0), ID_BTN_AREA_ZOOM, L"Area zoom");
    RECT r{}; GetWindowRect(GetDlgItem(hwnd, ID_BTN_TEXT), &r);
    int command = TrackPopupMenu(menu, TPM_RETURNCMD, r.left, r.bottom, 0, hwnd, nullptr);
    DestroyMenu(menu);
    if (command) SetReaderTool(command == ID_BTN_TEXT ? reader::Tool::Text
                             : command == ID_BTN_HAND_CURSOR ? reader::Tool::Hand : reader::Tool::Area);
}
static void ShowMoreMenu(HWND hwnd) {
    auto menu = CreatePopupMenu(); bool doc = g_app.doc;
    UINT needsDoc = MF_STRING | (doc ? 0 : MF_GRAYED);
    auto view = CreatePopupMenu(); AddFitItems(view);
    AppendMenuW(view, MF_STRING, ID_BTN_ZOOM_IN, L"Perbesar\tCtrl++");
    AppendMenuW(view, MF_STRING, ID_BTN_ZOOM_OUT, L"Perkecil\tCtrl+-");
    AppendMenuW(view, MF_STRING, ID_BTN_ROTATE, L"Putar 90°");
    AppendMenuW(menu, MF_POPUP | (doc ? 0 : MF_GRAYED), (UINT_PTR)view, L"Tampilan");
    AppendMenuW(menu, MF_STRING, ID_BTN_FULLSCREEN, L"Layar penuh\tF11");
    auto theme = CreatePopupMenu();
    for (int i = 0; i < 3; i++)
        AppendMenuW(theme, MF_STRING | (g_app.themePreference == i ? MF_CHECKED : 0), ID_THEME_SYSTEM + i,
                    i == 0 ? L"Ikuti sistem" : i == 1 ? L"Terang" : L"Gelap");
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)theme, L"Tema aplikasi");
    AppendMenuW(menu, MF_STRING | (g_app.invertPages ? MF_CHECKED : 0), ID_INVERT, L"Balik warna halaman");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, needsDoc, ID_BTN_COPY_TEXT, L"Salin teks\tCtrl+C");
    AppendMenuW(menu, needsDoc, ID_SELECT_ALL, L"Pilih semua di halaman\tCtrl+A");
    AppendMenuW(menu, needsDoc, ID_BTN_SNAPSHOT, L"Salin tampilan sebagai gambar");
    AppendMenuW(menu, needsDoc, ID_BTN_PRINT, L"Cetak…\tCtrl+P");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    auto recent = CreatePopupMenu();
    for (size_t i = 0; i < g_app.recentFiles.size(); i++) {
        std::wstring name = g_app.recentFiles[i], safe;
        for (auto c : name) { safe += c; if (c == L'&') safe += c; }
        AppendMenuW(recent, MF_STRING, 5000 + i, safe.c_str());
    }
    if (g_app.recentFiles.empty()) AppendMenuW(recent, MF_GRAYED, 0, L"Belum ada file terbaru");
    AppendMenuW(menu, MF_POPUP, (UINT_PTR)recent, L"File terbaru");
    AppendMenuW(menu, MF_STRING, ID_BTN_DEFAULT_APP, L"Pengaturan aplikasi default Windows…");
    AppendMenuW(menu, MF_STRING, ID_HELP, L"Pintasan keyboard");
    PopupCommand(hwnd, menu, ID_BTN_MORE);
}
static void EnforceCacheBudget(int keep) {
    auto bytes = [](const PageInfo& p) -> uint64_t {
        BITMAP bm{}; if (!p.hBitmap || !GetObjectW(p.hBitmap, sizeof(bm), &bm)) return 0;
        return uint64_t(bm.bmWidthBytes) * bm.bmHeight;
    };
    uint64_t total = 0;
    for (auto& p : g_app.pages) total += bytes(p);
    for (auto& t : g_app.tabs) for (auto& p : t.pages) total += bytes(p);
    const uint64_t budget = 256ull * 1024 * 1024;
    for (auto& t : g_app.tabs) for (auto& p : t.pages) if (total > budget) { total -= bytes(p); FreePageBitmap(p); }
    for (int distance = int(g_app.pages.size()); distance >= 0 && total > budget; distance--)
        for (int i = 0; i < int(g_app.pages.size()); i++)
            if (i != keep && std::abs(i - keep) == distance) { total -= bytes(g_app.pages[i]); FreePageBitmap(g_app.pages[i]); }
}
