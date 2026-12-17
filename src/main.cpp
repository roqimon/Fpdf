#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <commdlg.h>
#include <commctrl.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <shlobj.h>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <cstdio>
#include <thread>
#include <mutex>
#include <atomic>
#include <cwctype>
#include "pdfium_api.h"
#include "reader_core.h"
#include "pdf_worker.h"
#include <uxtheme.h>
#include <memory>
#include <deque>
#include <windowsx.h>

#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "msimg32.lib")

#define WM_APP_SEARCH_DONE (WM_APP + 1)
#define WM_APP_RENDER_DONE (WM_APP + 2)

// Control IDs
enum {
    ID_BTN_OPEN = 101,
    ID_BTN_PREV,
    ID_EDIT_PAGE,
    ID_LBL_PAGES,
    ID_BTN_NEXT,
    ID_BTN_ZOOM_OUT,
    ID_LBL_ZOOM,
    ID_BTN_ZOOM_IN,
    ID_BTN_FIT_WIDTH,
    ID_BTN_FIT_PAGE,
    ID_BTN_FIT_HEIGHT,
    ID_BTN_HAND_CURSOR,
    ID_BTN_AREA_ZOOM,
    ID_BTN_DARK_MODE,
    ID_BTN_NEW_TAB,
    ID_BTN_WIN_MIN,
    ID_BTN_WIN_MAX,
    ID_BTN_WIN_CLOSE,
    ID_EDIT_SEARCH,
    ID_BTN_SEARCH_PREV,
    ID_BTN_SEARCH_NEXT,
    ID_LBL_SEARCH_COUNT,
    ID_CHK_MATCH_CASE,
    ID_CHK_WHOLE_WORD,
    ID_BTN_SEARCH_CLOSE,
    ID_LIST_SEARCH_RESULTS,
    ID_TAB_DOCS,
    ID_BTN_RECENT,
    ID_BTN_OUTLINE,
    ID_BTN_HIST_BACK,
    ID_BTN_HIST_FWD,
    ID_BTN_TWOPAGE,
    ID_BTN_ROTATE,
    ID_BTN_FULLSCREEN,
    ID_LIST_OUTLINE,
    ID_BTN_PRINT,
    ID_BTN_SNAPSHOT,
    ID_BTN_COPY_TEXT,
    ID_BTN_DEFAULT_APP,
    ID_BTN_TEXT, ID_BTN_SEARCH, ID_BTN_FIT_MENU, ID_BTN_MORE,
    ID_THEME_SYSTEM, ID_THEME_LIGHT, ID_THEME_DARK, ID_INVERT, ID_HELP, ID_SELECT_ALL,
    ID_PANEL_CLOSE, ID_EMPTY_OPEN, ID_EMPTY_RECENT,
};

enum FitMode {
    FIT_NONE = 0,
    FIT_WIDTH,
    FIT_PAGE,
    FIT_HEIGHT
};

struct PageInfo {
    double widthPt = 612.0;
    double heightPt = 792.0;
    double topPx = 0.0;      // Y offset in document space at current zoom
    int widthPx = 0;
    int heightPx = 0;

    // Cached rendered bitmap
    HBITMAP hBitmap = nullptr;
    int cachedW = 0;
    int cachedH = 0;
    bool cachedDark = false;
    uint64_t renderToken = 0;
    int pendingW=0,pendingH=0,pendingRotation=0;
    bool pendingInvert=false;
    bool renderFailed=false;
};

struct OutlineItem {
    std::wstring title;
    int pageIndex = 0;
    int depth = 0;
};

struct PdfRect {
    double left, top, right, bottom;
};

struct SearchMatch {
    int pageIndex = 0;
    int charIndex = 0;
    int charCount = 0;
    std::wstring snippet;
    std::vector<PdfRect> rects;
};

struct DocTab {
    FPDF_DOCUMENT doc = nullptr;
    std::wstring filePath;
    std::vector<PageInfo> pages;
    std::vector<std::wstring> textCache;
    bool textCacheBuilt = false;
    double zoom = 1.0;
    FitMode fitMode = FIT_WIDTH;
    int scrollX = 0;
    int scrollY = 0;
    int rotation = 0; // 0, 1, 2, 3 (x90 deg CW)
    bool twoPage = false;
    std::vector<int> jumpHistory;
    int jumpPos = -1;
    std::vector<OutlineItem> outline;
    reader::Tool tool=reader::Tool::Text;
    std::wstring query;
    bool matchCase=false,wholeWord=false;
    bool searchVisible=false;
    std::vector<SearchMatch> results;
    int activeMatch=-1;
};

struct AppState {
    PdfiumAPI pdf;
    PdfWorker renderWorker, searchWorker;
    std::atomic<uint64_t> docEpoch{1};
    std::atomic<uint64_t> renderGeneration{1};
    uint64_t nextRenderToken=0;
    std::mutex renderMutex;
    struct RenderResult {
        uint64_t epoch=0,token=0;int page=0,w=0,h=0,virtualW=0,virtualH=0,rotation=0;bool invert=false;HBITMAP bitmap=nullptr;
        ~RenderResult(){if(bitmap)DeleteObject(bitmap);}
    };
    std::deque<std::unique_ptr<RenderResult>> renderResults;
    UINT dpi=96;
    HFONT hBold=nullptr,hIcons=nullptr,hTitle=nullptr;
    HWND hwndTooltip=nullptr,hwndPanelClose=nullptr,hwndEmptyOpen=nullptr,hwndEmptyRecent=nullptr,hwndSidebar=nullptr;
    HBRUSH surfaceBrush=nullptr,fieldBrush=nullptr;
    int sidebarWidth=260,preferredSidebar=260,hoverId=0,themePreference=0;
    bool resizingSidebar=false;
    bool invertPages=false,previousOutline=false,suppressSearch=false,searching=false;
    reader::Position restoredPosition;
    reader::Tool tool=reader::Tool::Text;
    std::wstring notice;
    ULONGLONG noticeUntil=0;
    std::mutex pdfMutex;
    FPDF_DOCUMENT doc = nullptr;
    std::wstring currentFile;
    std::vector<PageInfo> pages;
    std::vector<std::wstring> textCache;
    bool textCacheBuilt = false;

    std::vector<DocTab> tabs;
    int activeTab = -1;
    std::vector<std::wstring> recentFiles;
    int rotation = 0;
    bool twoPageMode = false;
    bool fullscreen = false;
    WINDOWPLACEMENT savedPlacement{ sizeof(WINDOWPLACEMENT) };
    DWORD savedStyle = WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU;
    bool outlineVisible = false;
    std::vector<OutlineItem> outlineItems;
    std::vector<int> jumpHistory;
    int jumpPos = -1;

    HWND hwndTab = nullptr;
    HWND hwndListOutline = nullptr;

    HWND hwndMain = nullptr;
    HWND hwndToolbar = nullptr;
    HWND hwndView = nullptr;
    HWND hwndEditPage = nullptr;
    HWND hwndLblPages = nullptr;
    HWND hwndLblZoom = nullptr;
    HWND hwndBtnAreaZoom = nullptr;
    HWND hwndBtnDark = nullptr;
    HFONT hFont = nullptr;

    // Search UI
    bool searchVisible = false;
    HWND hwndEditSearch = nullptr;
    HWND hwndBtnSearchPrev = nullptr;
    HWND hwndBtnSearchNext = nullptr;
    HWND hwndLblSearchCount = nullptr;
    HWND hwndChkMatchCase = nullptr;
    HWND hwndChkWholeWord = nullptr;
    HWND hwndBtnSearchClose = nullptr;
    HWND hwndListSearch = nullptr;

    // Search state
    std::atomic<uint64_t> searchGen{0};
    std::mutex searchMutex;
    std::vector<SearchMatch> searchResults;
    std::vector<SearchMatch> pendingResults;
    int activeMatch = -1;

    double zoom = 1.0;          // 1.0 = 100% (96 DPI / 72 pt = 1.333 scale)
    const double minZoom = 0.25; // 25% minimum zoom
    const double maxZoom = 8.0;  // 800% maximum zoom
    FitMode fitMode = FIT_WIDTH;

    int scrollX = 0;
    int scrollY = 0;
    int totalDocW = 0;
    int totalDocH = 0;
    int pageGap = 20;

    bool darkMode = false;

    HWND hwndBtnHand = nullptr;

    // Panning state
    bool isPanning = false;
    bool rPanMoved = false;
    POINT panStartMouse{};
    int panStartScrollX = 0;
    int panStartScrollY = 0;

    // Marquee / Area Zoom state
    bool isSelectingArea = false;
    POINT areaStart{};
    POINT areaEnd{};

    // Text selection (blok kata) state
    bool isSelectingText = false;
    POINT selStartPt{};
    int selPage = -1;
    int selAnchorChar = -1;
    int selEndChar = -1;
    std::vector<PdfRect> selRects;
    std::wstring selText;
};

static AppState g_app;
static void LayoutShell(HWND hwnd);
static void ApplyTheme();
static void RefreshOutline();
static void RefreshSearchList();
static void ShowNotice(const std::wstring& text);
static void SetReaderTool(reader::Tool tool);
static void CancelDocumentJobs();
static void CloseTab(int index);
static int Dip(int value){return MulDiv(value,g_app.dpi,96);}
#include "ui_tokens.h"

static std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int len = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    std::string s(len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], len, nullptr, nullptr);
    return s;
}

static void FreePageBitmap(PageInfo& p) {
    if (p.hBitmap) {
        DeleteObject(p.hBitmap);
        p.hBitmap = nullptr;
        p.cachedW = 0;
        p.cachedH = 0;
        p.renderToken = 0;
        p.renderFailed = false;
    }
}

static void FreeAllBitmaps() {
    ++g_app.renderGeneration;g_app.renderWorker.Cancel();
    for (auto& p : g_app.pages) {
        FreePageBitmap(p);
    }
}

static double EffectiveWidthPt(const PageInfo& p) {
    return (g_app.rotation % 2 == 1) ? p.heightPt : p.widthPt;
}

static double EffectiveHeightPt(const PageInfo& p) {
    return (g_app.rotation % 2 == 1) ? p.widthPt : p.heightPt;
}

static int GetPageDrawX(const PageInfo& p, int viewW) {
    return (p.widthPx < viewW)
        ? (viewW - p.widthPx) / 2 - g_app.scrollX
        : 20 - g_app.scrollX;
}

static void RecalcLayout() {
    if (g_app.pages.empty()) {
        g_app.totalDocW = 0;
        g_app.totalDocH = 0;
        if (g_app.hwndView) { ShowScrollBar(g_app.hwndView, SB_VERT, FALSE); ShowScrollBar(g_app.hwndView, SB_HORZ, FALSE); }
        return;
    }

    RECT rc{};
    GetClientRect(g_app.hwndView, &rc);
    int viewW = std::max(100, (int)(rc.right - rc.left));
    int viewH = std::max(100, (int)(rc.bottom - rc.top));

    if (g_app.fitMode == FIT_WIDTH) {
        double maxPtW = 0;
        for (const auto& p : g_app.pages) maxPtW = std::max(maxPtW, EffectiveWidthPt(p));
        if (maxPtW > 0) {
            g_app.zoom = (viewW - 40.0) / (maxPtW * (g_app.dpi / 72.0));
            g_app.zoom = std::clamp(g_app.zoom, g_app.minZoom, g_app.maxZoom);
        }
    } else if (g_app.fitMode == FIT_HEIGHT) {
        double maxPtH = 0;
        for (const auto& p : g_app.pages) maxPtH = std::max(maxPtH, EffectiveHeightPt(p));
        if (maxPtH > 0) {
            g_app.zoom = std::clamp((viewH - 32.0) / (maxPtH * (g_app.dpi / 72.0)), g_app.minZoom, g_app.maxZoom);
        }
    } else if (g_app.fitMode == FIT_PAGE) {
        // Fit first visible page or max page
        double maxPtW = 0, maxPtH = 0;
        for (const auto& p : g_app.pages) {
            maxPtW = std::max(maxPtW, EffectiveWidthPt(p));
            maxPtH = std::max(maxPtH, EffectiveHeightPt(p));
        }
        if (maxPtW > 0 && maxPtH > 0) {
            double zw = (viewW - 40.0) / (maxPtW * (g_app.dpi / 72.0));
            double zh = (viewH - 32.0) / (maxPtH * (g_app.dpi / 72.0));
            g_app.zoom = std::clamp(std::min(zw, zh), g_app.minZoom, g_app.maxZoom);
        }
    }

    double scale = g_app.zoom * (g_app.dpi / 72.0);
    double y = g_app.pageGap;
    int maxW = 0;
    bool geometryChanged=false;

    for (auto& p : g_app.pages) {
        double effW = EffectiveWidthPt(p);
        double effH = EffectiveHeightPt(p);
        double pScale = scale;
        if (g_app.fitMode == FIT_WIDTH && effW > 0) {
            pScale = (viewW - 40.0) / effW;
        } else if (g_app.fitMode == FIT_HEIGHT && effH > 0) {
            pScale = (viewH - 32.0) / effH;
        } else if (g_app.fitMode == FIT_PAGE && effW > 0 && effH > 0) {
            pScale = std::min((viewW - 40.0) / effW, (viewH - 32.0) / effH);
        }
        pScale=std::clamp(pScale,g_app.minZoom*(g_app.dpi/72.),g_app.maxZoom*(g_app.dpi/72.));
        int width=std::max(1,(int)std::round(effW*pScale)),height=std::max(1,(int)std::round(effH*pScale));
        geometryChanged=geometryChanged||p.widthPx!=width||p.heightPx!=height;
        p.widthPx=width;p.heightPx=height;
        p.topPx = y;
        y += p.heightPx + g_app.pageGap;
        maxW = std::max(maxW, p.widthPx);
    }

    if(geometryChanged){++g_app.renderGeneration;g_app.renderWorker.Cancel();for(auto& p:g_app.pages){p.renderToken=0;p.renderFailed=false;}}

    g_app.totalDocW = maxW + 40;
    g_app.totalDocH = (int)std::ceil(y);

    // Clamp scroll
    int maxScrollX = std::max(0, g_app.totalDocW - viewW);
    int maxScrollY = std::max(0, g_app.totalDocH - viewH);
    g_app.scrollX = std::clamp(g_app.scrollX, 0, maxScrollX);
    g_app.scrollY = std::clamp(g_app.scrollY, 0, maxScrollY);

    // Update scrollbars
    SCROLLINFO si{};
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    si.nMin = 0;
    si.nMax = std::max(0, g_app.totalDocH - 1);
    si.nPage = viewH;
    si.nPos = g_app.scrollY;
    SetScrollInfo(g_app.hwndView, SB_VERT, &si, TRUE);

    si.nMax = std::max(0, g_app.totalDocW - 1);
    si.nPage = viewW;
    si.nPos = g_app.scrollX;
    SetScrollInfo(g_app.hwndView, SB_HORZ, &si, TRUE);

    // Hide scrollbars that are not needed so the canvas stays clean.
    static bool adjustingScrollbars = false;
    if (!adjustingScrollbars) {
        adjustingScrollbars = true;
        ShowScrollBar(g_app.hwndView, SB_VERT, g_app.totalDocH > viewH);
        ShowScrollBar(g_app.hwndView, SB_HORZ, g_app.totalDocW > viewW);
        adjustingScrollbars = false;
    }

    // Update zoom label
    if (g_app.hwndLblZoom) {
        wchar_t buf[32];
        swprintf_s(buf, L"%d%%", (int)std::round(g_app.zoom * 100.0));
        SetWindowTextW(g_app.hwndLblZoom, buf);
    }
}

static int GetCurrentPageIndex() {
    if (g_app.pages.empty()) return 0;
    RECT rc{};
    GetClientRect(g_app.hwndView, &rc);
    int midY = g_app.scrollY + (rc.bottom - rc.top) / 2;
    for (int i = 0; i < (int)g_app.pages.size(); ++i) {
        const auto& p = g_app.pages[i];
        if (midY >= p.topPx - g_app.pageGap && midY <= p.topPx + p.heightPx + g_app.pageGap) {
            return i;
        }
    }
    return midY >= g_app.pages.back().topPx ? (int)g_app.pages.size()-1 : 0;
}

static void UpdatePageIndicator() {
    if (!g_app.hwndEditPage || !g_app.hwndLblPages) return;
    if (g_app.pages.empty()) {
        SetWindowTextW(g_app.hwndEditPage, L"0");
        SetWindowTextW(g_app.hwndLblPages, L"/ 0");
        if (g_app.hwndLblZoom) SetWindowTextW(g_app.hwndLblZoom, L"100%");
        return;
    }
    int cur = GetCurrentPageIndex() + 1;
    wchar_t zb[32];swprintf_s(zb,L"%d%%",int(std::round(g_app.zoom*100)));SetWindowTextW(g_app.hwndLblZoom,zb);
    EnableWindow(GetDlgItem(g_app.hwndMain,ID_BTN_PREV),cur>1);
    EnableWindow(GetDlgItem(g_app.hwndMain,ID_BTN_NEXT),cur<(int)g_app.pages.size());
    InvalidateRect(g_app.hwndMain,nullptr,FALSE);
    wchar_t buf[32];
    swprintf_s(buf, L"%d", cur);
    if (GetFocus() != g_app.hwndEditPage) {
        SetWindowTextW(g_app.hwndEditPage, buf);
    }
    swprintf_s(buf, L"/ %d", (int)g_app.pages.size());
    SetWindowTextW(g_app.hwndLblPages, buf);
}

static void JumpToPage(int pageIndex) {
    if (g_app.pages.empty()) return;
    pageIndex = std::clamp(pageIndex, 0, (int)g_app.pages.size() - 1);
    g_app.scrollY = std::max(0, (int)g_app.pages[pageIndex].topPx - g_app.pageGap);
    RecalcLayout();
    UpdatePageIndicator();
    InvalidateRect(g_app.hwndView, nullptr, FALSE);
}

static void SetZoom(double newZoom, POINT* anchorClientPt = nullptr) {
    double oldZoom = g_app.zoom;
    g_app.fitMode = FIT_NONE;
    g_app.zoom = std::clamp(newZoom, g_app.minZoom, g_app.maxZoom);
    if (std::abs(g_app.zoom - oldZoom) < 1e-5) return;

    RECT rc{};
    GetClientRect(g_app.hwndView, &rc);
    int viewW = std::max(100, (int)(rc.right - rc.left));
    int viewH = std::max(100, (int)(rc.bottom - rc.top));

    int ax = anchorClientPt ? anchorClientPt->x : viewW / 2;
    int ay = anchorClientPt ? anchorClientPt->y : viewH / 2;

    if (!g_app.pages.empty()) {
        // Find page under cursor (or nearest page) before layout changes
        double docY = g_app.scrollY + ay;
        int anchorPage = 0;
        double bestDist = 1e18;
        for (int i = 0; i < (int)g_app.pages.size(); ++i) {
            const auto& p = g_app.pages[i];
            if (docY >= p.topPx && docY <= p.topPx + p.heightPx) {
                anchorPage = i;
                break;
            }
            double dist = (docY < p.topPx) ? (p.topPx - docY) : (docY - (p.topPx + p.heightPx));
            if (dist < bestDist) {
                bestDist = dist;
                anchorPage = i;
            }
        }

        const auto& pBefore = g_app.pages[anchorPage];
        int drawXBefore = GetPageDrawX(pBefore, viewW);
        double normX = (pBefore.widthPx > 0) ? (ax - drawXBefore) / (double)pBefore.widthPx : 0.5;
        double normY = (pBefore.heightPx > 0) ? (docY - pBefore.topPx) / (double)pBefore.heightPx : 0.0;

        RecalcLayout();

        const auto& pAfter = g_app.pages[anchorPage];
        int drawXTarget = (pAfter.widthPx < viewW) ? (viewW - pAfter.widthPx) / 2 : 20;
        int targetScrollX = (int)std::round(drawXTarget + normX * pAfter.widthPx - ax);
        int targetScrollY = (int)std::round(pAfter.topPx + normY * pAfter.heightPx - ay);

        int maxScrollX = std::max(0, g_app.totalDocW - viewW);
        int maxScrollY = std::max(0, g_app.totalDocH - viewH);
        g_app.scrollX = std::clamp(targetScrollX, 0, maxScrollX);
        g_app.scrollY = std::clamp(targetScrollY, 0, maxScrollY);
        SetScrollPos(g_app.hwndView, SB_HORZ, g_app.scrollX, TRUE);
        SetScrollPos(g_app.hwndView, SB_VERT, g_app.scrollY, TRUE);
    } else {
        RecalcLayout();
    }

    UpdatePageIndicator();
    InvalidateRect(g_app.hwndView, nullptr, FALSE);
}

static void RenderPageToCache(int idx) {
    auto& p=g_app.pages[idx];
    if(p.hBitmap && p.cachedW==p.widthPx && p.cachedH==p.heightPx && p.cachedDark==g_app.invertPages)return;
    if((p.renderToken||p.renderFailed) && p.pendingW==p.widthPx && p.pendingH==p.heightPx && p.pendingRotation==g_app.rotation && p.pendingInvert==g_app.invertPages)return;
    const uint64_t token=++g_app.nextRenderToken,epoch=g_app.docEpoch.load();
    p.renderToken=token;p.renderFailed=false;p.pendingW=p.widthPx;p.pendingH=p.heightPx;p.pendingRotation=g_app.rotation;p.pendingInvert=g_app.invertPages;
    int vw=p.widthPx,vh=p.heightPx,rotation=g_app.rotation;bool invert=g_app.invertPages;
    auto doc=g_app.doc;uint64_t generation=g_app.renderGeneration.load();
    g_app.renderWorker.Submit([idx,token,epoch,generation,vw,vh,rotation,invert,doc]{
        if(epoch!=g_app.docEpoch.load()||generation!=g_app.renderGeneration.load())return;
        auto result=std::make_unique<AppState::RenderResult>();
        result->epoch=epoch;result->token=token;result->page=idx;result->virtualW=vw;result->virtualH=vh;result->rotation=rotation;result->invert=invert;
        auto size=reader::BitmapSize(vw,vh);result->w=size.w;result->h=size.h;
        { std::unique_lock<std::mutex> lock(g_app.pdfMutex);
          if(epoch!=g_app.docEpoch.load())return;
          FPDF_PAGE page=g_app.pdf.LoadPage(doc,idx);
          FPDF_BITMAP bmp=page?g_app.pdf.BitmapCreate(size.w,size.h,0):nullptr;
          if(bmp){
            g_app.pdf.BitmapFillRect(bmp,0,0,size.w,size.h,0xFFFFFFFF);
            bool rendered=true;
            if(g_app.pdf.RenderStart && g_app.pdf.RenderContinue && g_app.pdf.RenderClose){
              struct PauseData{uint64_t epoch,generation;ULONGLONG deadline;};PauseData data{epoch,generation,GetTickCount64()+8};
              IFSDK_PAUSE pause{1,[](IFSDK_PAUSE* p)->FPDF_BOOL{auto* d=static_cast<PauseData*>(p->user);return g_app.docEpoch.load()!=d->epoch||g_app.renderGeneration.load()!=d->generation||GetTickCount64()>=d->deadline;},&data};
              int status=g_app.pdf.RenderStart(bmp,page,0,0,size.w,size.h,rotation,FPDF_ANNOT|FPDF_LCD_TEXT,&pause);
              while(status==1&&epoch==g_app.docEpoch.load()&&generation==g_app.renderGeneration.load()){
                lock.unlock();std::this_thread::yield();lock.lock();data.deadline=GetTickCount64()+8;
                if(epoch!=g_app.docEpoch.load()||generation!=g_app.renderGeneration.load())break;status=g_app.pdf.RenderContinue(page,&pause);
              }
              g_app.pdf.RenderClose(page);rendered=status==2;
            }else g_app.pdf.RenderPageBitmap(bmp,page,0,0,size.w,size.h,rotation,FPDF_ANNOT|FPDF_LCD_TEXT);
            if(rendered&&epoch==g_app.docEpoch.load()&&generation==g_app.renderGeneration.load()){

            auto* buffer=static_cast<unsigned char*>(g_app.pdf.BitmapGetBuffer(bmp));int stride=g_app.pdf.BitmapGetStride(bmp);
            BITMAPINFO bmi{};bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bmi.bmiHeader.biWidth=size.w;bmi.bmiHeader.biHeight=-size.h;bmi.bmiHeader.biPlanes=1;bmi.bmiHeader.biBitCount=32;
            void* pixels=nullptr;result->bitmap=CreateDIBSection(nullptr,&bmi,DIB_RGB_COLORS,&pixels,nullptr,0);
            if(buffer&&pixels){for(int y=0;y<size.h;y++){auto* dest=static_cast<unsigned char*>(pixels)+size_t(y)*size.w*4;memcpy(dest,buffer+size_t(y)*stride,size_t(size.w)*4);if(invert)for(int x=0;x<size.w*4;x++)if(x%4!=3)dest[x]=(255-dest[x])*210/255+28;}}
            else if(result->bitmap){DeleteObject(result->bitmap);result->bitmap=nullptr;}
            }
            g_app.pdf.BitmapDestroy(bmp);
          }
          if(page)g_app.pdf.ClosePage(page);
        }
        if(epoch!=g_app.docEpoch.load()||generation!=g_app.renderGeneration.load())return;
        {std::lock_guard<std::mutex> lock(g_app.renderMutex);g_app.renderResults.push_back(std::move(result));}
        PostMessageW(g_app.hwndMain,WM_APP_RENDER_DONE,0,0);
    });
}

static std::wstring GetIniPath() {
    wchar_t overridePath[32768]{};
    if(GetEnvironmentVariableW(L"FPDF_STATE_PATH",overridePath,32768)){wchar_t full[32768]{};DWORD n=GetFullPathNameW(overridePath,32768,full,nullptr);return n&&n<32768?full:overridePath;}
    wchar_t appData[MAX_PATH]{};
    if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, appData))) {
        std::wstring dir = std::wstring(appData) + L"\\Fpdf";
        CreateDirectoryW(dir.c_str(), nullptr);
        return dir + L"\\state.ini";
    }
    return L"fpdf_state.ini";
}

static void SaveFileState(const std::wstring& path,int scrollY,double zoom) {
    if(path.empty())return;
    auto* pages=&g_app.pages;int rotation=g_app.rotation,fit=g_app.fitMode;auto tool=g_app.tool;
    for(auto& tab:g_app.tabs)if(tab.filePath==path && !tab.pages.empty()){pages=&tab.pages;rotation=tab.rotation;fit=tab.fitMode;tool=tab.tool;break;}
    int page=0;double anchor=0;
    for(int i=0;i<int(pages->size());i++)if((*pages)[i].topPx<=scrollY+g_app.pageGap)page=i;
    if(!pages->empty())anchor=std::clamp((scrollY-(*pages)[page].topPx)/std::max(1,(*pages)[page].heightPx),0.,1.);
    wchar_t value[160];swprintf_s(value,L"v2,%d,%.6f,%.6f,%d,%d,%d",page,anchor,std::clamp(zoom,.25,8.),fit,rotation,int(tool));
    WritePrivateProfileStringW(L"Positions",path.c_str(),value,GetIniPath().c_str());
}
static void LoadFileState(const std::wstring& path,int& scrollY,double& zoom,bool& found) {
    wchar_t value[192]{};GetPrivateProfileStringW(L"Positions",path.c_str(),L"",value,192,GetIniPath().c_str());
    auto p=reader::ParsePosition(value);found=p.valid;g_app.restoredPosition=p;
    if(p.valid){zoom=p.zoom;if(p.legacy)scrollY=p.offset;else{g_app.rotation=p.rotation;g_app.tool=reader::Tool(p.tool);g_app.fitMode=FitMode(p.fit);}}
}

static void AddRecentFile(const std::wstring& path) {
    if (path.empty()) return;
    auto it = std::find(g_app.recentFiles.begin(), g_app.recentFiles.end(), path);
    if (it != g_app.recentFiles.end()) g_app.recentFiles.erase(it);
    g_app.recentFiles.insert(g_app.recentFiles.begin(), path);
    if (g_app.recentFiles.size() > 10) g_app.recentFiles.resize(10);

    std::wstring ini = GetIniPath();
    for (size_t i = 0; i < g_app.recentFiles.size(); ++i) {
        wchar_t key[16];
        swprintf_s(key, L"R%zu", i);
        WritePrivateProfileStringW(L"Recent", key, g_app.recentFiles[i].c_str(), ini.c_str());
    }
}

static void LoadRecentFiles() {
    std::wstring ini = GetIniPath();
    g_app.recentFiles.clear();
    for (int i = 0; i < 10; ++i) {
        wchar_t key[16], val[MAX_PATH]{};
        swprintf_s(key, L"R%d", i);
        GetPrivateProfileStringW(L"Recent", key, L"", val, MAX_PATH, ini.c_str());
        if (val[0]) g_app.recentFiles.push_back(val);
    }
}

static void CollectOutline(FPDF_BOOKMARK bm, int depth) {
    if(depth>64)return;
    while (bm) {
        wchar_t titleBuf[256]{};
        if (g_app.pdf.BookmarkGetTitle) {
            g_app.pdf.BookmarkGetTitle(bm, titleBuf, sizeof(titleBuf));
        }
        int pageIdx = 0;
        if (g_app.pdf.BookmarkGetDest && g_app.pdf.DestGetDestPageIndex) {
            FPDF_DEST dest = g_app.pdf.BookmarkGetDest(g_app.doc, bm);
            if (dest) {
                int p = g_app.pdf.DestGetDestPageIndex(g_app.doc, dest);
                if (p >= 0) pageIdx = p;
            }
        }
        std::wstring indent(depth * 2, L' ');
        g_app.outlineItems.push_back({ titleBuf, pageIdx, depth });
        if (g_app.pdf.BookmarkGetFirstChild) {
            FPDF_BOOKMARK child = g_app.pdf.BookmarkGetFirstChild(g_app.doc, bm);
            if (child) CollectOutline(child, depth + 1);
        }
        bm = g_app.pdf.BookmarkGetNextSibling ? g_app.pdf.BookmarkGetNextSibling(g_app.doc, bm) : nullptr;
    }
}

#include "printing.h"

static void PrintDocument() {
    if(!g_app.doc || g_app.pages.empty())return;
    PRINTDLGW pd{};pd.lStructSize=sizeof(pd);pd.hwndOwner=g_app.hwndMain;pd.Flags=PD_RETURNDC|PD_USEDEVMODECOPIESANDCOLLATE;
    pd.nFromPage=pd.nMinPage=1;pd.nToPage=pd.nMaxPage=(WORD)std::min<size_t>(65535,g_app.pages.size());
    if(!PrintDlgW(&pd)||!pd.hDC){if(pd.hDevMode)GlobalFree(pd.hDevMode);if(pd.hDevNames)GlobalFree(pd.hDevNames);return;}
    int first=(pd.Flags&PD_PAGENUMS)?pd.nFromPage-1:0,last=(pd.Flags&PD_PAGENUMS)?pd.nToPage-1:int(g_app.pages.size())-1;
    bool ok=PrintPagesToDC(pd.hDC,first,last);
    DeleteDC(pd.hDC);if(pd.hDevMode)GlobalFree(pd.hDevMode);if(pd.hDevNames)GlobalFree(pd.hDevNames);
    ShowNotice(ok?L"Dokumen dikirim ke printer.":L"Cetak gagal. Periksa printer dan coba lagi.");
}

static void CopyViewportSnapshot() {
    RECT rc{};
    GetClientRect(g_app.hwndView, &rc);
    int w = rc.right - rc.left, h = rc.bottom - rc.top;
    if (w <= 0 || h <= 0) return;
    HDC hdcView = GetDC(g_app.hwndView);
    HDC hdcMem = CreateCompatibleDC(hdcView);
    HBITMAP hBmp = CreateCompatibleBitmap(hdcView, w, h);
    HBITMAP hOld = (HBITMAP)SelectObject(hdcMem, hBmp);
    BitBlt(hdcMem, 0, 0, w, h, hdcView, 0, 0, SRCCOPY);
    SelectObject(hdcMem, hOld);
    bool copied=false;
    if(hBmp&&OpenClipboard(g_app.hwndMain)){EmptyClipboard();copied=SetClipboardData(CF_BITMAP,hBmp)!=nullptr;CloseClipboard();}
    if(!copied&&hBmp)DeleteObject(hBmp);
    DeleteDC(hdcMem);
    ReleaseDC(g_app.hwndView, hdcView);
    ShowNotice(copied?L"Tampilan disalin sebagai gambar.":L"Clipboard tidak tersedia. Coba lagi.");
}

static std::wstring ExtractTextRange(FPDF_TEXTPAGE tp, int start, int count) {
    if (!tp || count <= 0 || !g_app.pdf.TextGetText) return {};
    std::vector<unsigned short> buf(count + 2, 0);
    int written = g_app.pdf.TextGetText(tp, start, count, buf.data());
    if (written <= 0) return {};
    int len = std::min(written, (int)buf.size() - 1);
    while (len > 0 && buf[len - 1] == 0) --len;
    std::wstring out;
    out.reserve(len);
    for (int i = 0; i < len; ++i) {
        out.push_back(buf[i] ? (wchar_t)buf[i] : L' ');
    }
    return out;
}

static PdfRect PageRectToNorm(FPDF_PAGE page, const PageInfo& p, double l, double t, double r, double b) {
    PdfRect out{};
    if (page && g_app.pdf.PageToDevice) {
        int x1 = 0, y1 = 0, x2 = 0, y2 = 0;
        const int kScale = 10000;
        if (g_app.pdf.PageToDevice(page, 0, 0, kScale, kScale, 0, l, t, &x1, &y1) &&
            g_app.pdf.PageToDevice(page, 0, 0, kScale, kScale, 0, r, b, &x2, &y2)) {
            double nx1 = x1 / (double)kScale;
            double ny1 = y1 / (double)kScale;
            double nx2 = x2 / (double)kScale;
            double ny2 = y2 / (double)kScale;
            out.left = std::clamp(std::min(nx1, nx2), 0.0, 1.0);
            out.right = std::clamp(std::max(nx1, nx2), 0.0, 1.0);
            out.top = std::clamp(std::min(ny1, ny2), 0.0, 1.0);
            out.bottom = std::clamp(std::max(ny1, ny2), 0.0, 1.0);
            return out;
        }
    }
    double w = p.widthPt > 0 ? p.widthPt : 1.0;
    double h = p.heightPt > 0 ? p.heightPt : 1.0;
    double nx1 = l / w, nx2 = r / w;
    double ny1 = (h - t) / h, ny2 = (h - b) / h;
    out.left = std::clamp(std::min(nx1, nx2), 0.0, 1.0);
    out.right = std::clamp(std::max(nx1, nx2), 0.0, 1.0);
    out.top = std::clamp(std::min(ny1, ny2), 0.0, 1.0);
    out.bottom = std::clamp(std::max(ny1, ny2), 0.0, 1.0);
    return out;
}

static RECT NormRectToViewPx(const PdfRect& nr, int drawX, int drawY, int widthPx, int heightPx, int rotation) {
    double u1 = nr.left, v1 = nr.top, u2 = nr.right, v2 = nr.bottom;
    double rx1, ry1, rx2, ry2;
    switch (rotation & 3) {
    case 1:
        rx1 = 1.0 - v2; ry1 = u1;
        rx2 = 1.0 - v1; ry2 = u2;
        break;
    case 2:
        rx1 = 1.0 - u2; ry1 = 1.0 - v2;
        rx2 = 1.0 - u1; ry2 = 1.0 - v1;
        break;
    case 3:
        rx1 = v1; ry1 = 1.0 - u2;
        rx2 = v2; ry2 = 1.0 - u1;
        break;
    default:
        rx1 = u1; ry1 = v1;
        rx2 = u2; ry2 = v2;
        break;
    }
    RECT rc{};
    rc.left   = drawX + (int)std::round(rx1 * widthPx);
    rc.top    = drawY + (int)std::round(ry1 * heightPx);
    rc.right  = drawX + (int)std::round(rx2 * widthPx);
    rc.bottom = drawY + (int)std::round(ry2 * heightPx);
    if (rc.right - rc.left < 2) rc.right = rc.left + 2;
    if (rc.bottom - rc.top < 2) rc.bottom = rc.top + 2;
    return rc;
}

static void UpdateTextSelection(int pageIdx, int startChar, int endChar) {
    g_app.selRects.clear();
    g_app.selText.clear();
    if (pageIdx < 0 || pageIdx >= (int)g_app.pages.size() || startChar < 0 || endChar < 0) return;
    int s = std::min(startChar, endChar);
    int e = std::max(startChar, endChar);
    int count = e - s + 1;
    if (count <= 0) return;

    std::lock_guard<std::mutex> lock(g_app.pdfMutex);
    FPDF_PAGE page = g_app.pdf.LoadPage(g_app.doc, pageIdx);
    if (!page) return;
    FPDF_TEXTPAGE tp = g_app.pdf.TextLoadPage ? g_app.pdf.TextLoadPage(page) : nullptr;
    if (tp) {
        g_app.selText = ExtractTextRange(tp, s, count);
        if (g_app.pdf.TextCountRects && g_app.pdf.TextGetRect) {
            int rcCount = g_app.pdf.TextCountRects(tp, s, count);
            for (int r = 0; r < rcCount; ++r) {
                double l = 0, t = 0, ri = 0, b = 0;
                if (g_app.pdf.TextGetRect(tp, r, &l, &t, &ri, &b)) {
                    g_app.selRects.push_back(PageRectToNorm(page, g_app.pages[pageIdx], l, t, ri, b));
                }
            }
        }
        g_app.pdf.TextClosePage(tp);
    }
    g_app.pdf.ClosePage(page);
}

static int FindNearestCharFallback(FPDF_PAGE page, FPDF_TEXTPAGE tp, double curNx, double curNy) {
    if (!page || !tp || !g_app.pdf.TextCountChars || !g_app.pdf.TextGetCharBox || !g_app.pdf.PageToDevice) {
        return -1;
    }
    int total = g_app.pdf.TextCountChars(tp);
    if (total <= 0) return -1;

    const int kScale = 10000;
    int ox = 0, oy = 0, xx = 0, xy = 0, yx = 0, yy = 0;
    if (!g_app.pdf.PageToDevice(page, 0, 0, kScale, kScale, g_app.rotation, 0.0, 0.0, &ox, &oy) ||
        !g_app.pdf.PageToDevice(page, 0, 0, kScale, kScale, g_app.rotation, 100.0, 0.0, &xx, &xy) ||
        !g_app.pdf.PageToDevice(page, 0, 0, kScale, kScale, g_app.rotation, 0.0, 100.0, &yx, &yy)) {
        return -1;
    }
    double oNx = ox / (double)kScale, oNy = oy / (double)kScale;
    double ux = (xx - ox) / (100.0 * kScale), uy = (xy - oy) / (100.0 * kScale);
    double vx = (yx - ox) / (100.0 * kScale), vy = (yy - oy) / (100.0 * kScale);

    int bestSameLine = -1;
    double bestSameLineDx = 1e18;
    int bestAny = -1;
    double bestAnyScore = 1e18;

    for (int k = 0; k < total; ++k) {
        double cl = 0, cr = 0, cb = 0, ct = 0;
        if (!g_app.pdf.TextGetCharBox(tp, k, &cl, &cr, &cb, &ct)) continue;
        if (std::abs(cr - cl) < 1e-4 && std::abs(ct - cb) < 1e-4) continue;

        double ax = oNx + cl * ux + cb * vx;
        double ay = oNy + cl * uy + cb * vy;
        double bx = oNx + cr * ux + ct * vx;
        double by = oNy + cr * uy + ct * vy;

        double bLeft = std::min(ax, bx), bRight = std::max(ax, bx);
        double bTop = std::min(ay, by), bBot = std::max(ay, by);

        double dx = 0.0;
        if (curNx < bLeft) dx = bLeft - curNx;
        else if (curNx > bRight) dx = curNx - bRight;

        double tolY = std::max(0.006, (bBot - bTop) * 0.45);
        if (curNy >= bTop - tolY && curNy <= bBot + tolY) {
            if (dx < bestSameLineDx) {
                bestSameLineDx = dx;
                bestSameLine = k;
            }
        } else {
            double dy = (curNy < bTop) ? (bTop - curNy) : (curNy - bBot);
            double score = dy * 100.0 + dx;
            if (score < bestAnyScore) {
                bestAnyScore = score;
                bestAny = k;
            }
        }
    }
    return (bestSameLine >= 0) ? bestSameLine : bestAny;
}

static bool ScreenToPageChar(POINT pt, int& outPage, int& outChar, bool clampToPage = false, int forcedPage = -1, bool allowMarginFallback = false) {
    outPage = -1;
    outChar = -1;
    if (g_app.pages.empty() || !g_app.doc) return false;
    RECT rc{};
    GetClientRect(g_app.hwndView, &rc);
    int viewW = rc.right - rc.left;
    int docY = pt.y + g_app.scrollY;

    int startIdx = 0;
    int endIdx = (int)g_app.pages.size();
    if (forcedPage >= 0 && forcedPage < (int)g_app.pages.size()) {
        startIdx = forcedPage;
        endIdx = forcedPage + 1;
    }

    for (int i = startIdx; i < endIdx; ++i) {
        const auto& p = g_app.pages[i];
        if (forcedPage >= 0 || (docY >= p.topPx && docY <= p.topPx + p.heightPx)) {
            int drawX = GetPageDrawX(p, viewW);
            double pxX = pt.x - drawX;
            double pxY = docY - p.topPx;
            if (!clampToPage && (pxX < 0 || pxX > p.widthPx || pxY < 0 || pxY > p.heightPx)) return false;
            if (clampToPage) {
                pxX = std::clamp(pxX, 0.0, (double)p.widthPx);
                pxY = std::clamp(pxY, 0.0, (double)p.heightPx);
            }
            outPage = i;

            std::lock_guard<std::mutex> lock(g_app.pdfMutex);
            FPDF_PAGE page = g_app.pdf.LoadPage(g_app.doc, i);
            if (page) {
                double pageX = 0.0, pageY = 0.0;
                if (g_app.pdf.DeviceToPage) {
                    g_app.pdf.DeviceToPage(page, 0, 0, p.widthPx, p.heightPx, g_app.rotation,
                        (int)std::round(pxX), (int)std::round(pxY), &pageX, &pageY);
                } else {
                    double effW = EffectiveWidthPt(p);
                    double effH = EffectiveHeightPt(p);
                    pageX = (pxX / std::max(1, p.widthPx)) * effW;
                    pageY = effH - (pxY / std::max(1, p.heightPx)) * effH;
                }

                FPDF_TEXTPAGE tp = g_app.pdf.TextLoadPage ? g_app.pdf.TextLoadPage(page) : nullptr;
                if (tp && g_app.pdf.TextGetCharIndexAtPos) {
                    int ch = g_app.pdf.TextGetCharIndexAtPos(tp, pageX, pageY, 10.0, 10.0);
                    if (ch < 0) {
                        ch = g_app.pdf.TextGetCharIndexAtPos(tp, pageX, pageY, 40.0, 20.0);
                    }
                    if (ch < 0 && allowMarginFallback) {
                        double curNx = pxX / std::max(1, p.widthPx);
                        double curNy = pxY / std::max(1, p.heightPx);
                        ch = FindNearestCharFallback(page, tp, curNx, curNy);
                    }
                    if (ch >= 0) {
                        outChar = ch;
                    }
                }
                if (tp) g_app.pdf.TextClosePage(tp);
                g_app.pdf.ClosePage(page);
            }
            return outPage >= 0 && outChar >= 0;
        }
    }
    return false;
}

static void CopyCurrentPageText() {
    if (!g_app.doc || g_app.pages.empty()) return;
    std::wstring text = g_app.selText;
    if (text.empty()) {
        int idx = GetCurrentPageIndex();
        if (g_app.textCacheBuilt && idx < (int)g_app.textCache.size()) {
            text = g_app.textCache[idx];
        } else {
            std::lock_guard<std::mutex> lock(g_app.pdfMutex);
            FPDF_PAGE page = g_app.pdf.LoadPage(g_app.doc, idx);
            if (page) {
                FPDF_TEXTPAGE tp = g_app.pdf.TextLoadPage ? g_app.pdf.TextLoadPage(page) : nullptr;
                if (tp) {
                    int n = g_app.pdf.TextCountChars ? g_app.pdf.TextCountChars(tp) : 0;
                    if (n > 0) {
                        text = ExtractTextRange(tp, 0, n);
                    }
                    g_app.pdf.TextClosePage(tp);
                }
                g_app.pdf.ClosePage(page);
            }
        }
    }
    if (text.empty()) { ShowNotice(L"Tidak ada teks yang dapat disalin pada halaman ini.");return; }
    bool opened = false;
    for (int attempt = 0; attempt < 5; ++attempt) {
        if (OpenClipboard(g_app.hwndMain)) {
            opened = true;
            break;
        }
        Sleep(10);
    }
    bool copied=false;
    if (opened) {
        EmptyClipboard();
        HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, (text.size() + 1) * sizeof(wchar_t));
        if (hMem) {
            void* locked = GlobalLock(hMem);
            if (locked) {
                memcpy(locked, text.c_str(), (text.size() + 1) * sizeof(wchar_t));
                GlobalUnlock(hMem);
                if (!SetClipboardData(CF_UNICODETEXT, hMem)) {
                    GlobalFree(hMem);
                } else copied=true;
            } else {
                GlobalFree(hMem);
            }
        }
        CloseClipboard();
    }
    ShowNotice(copied?L"Teks disalin ke clipboard.":L"Clipboard tidak tersedia. Coba lagi.");
}

static void ToggleFullscreen() {
    g_app.fullscreen = !g_app.fullscreen;
    if (g_app.fullscreen) {
        g_app.savedStyle = GetWindowLongW(g_app.hwndMain, GWL_STYLE);
        GetWindowPlacement(g_app.hwndMain, &g_app.savedPlacement);
        SetWindowLongW(g_app.hwndMain, GWL_STYLE, g_app.savedStyle & ~WS_THICKFRAME);
        MONITORINFO mi{ sizeof(mi) };
        GetMonitorInfoW(MonitorFromWindow(g_app.hwndMain, MONITOR_DEFAULTTONEAREST), &mi);
        SetWindowPos(g_app.hwndMain, HWND_TOP,
            mi.rcMonitor.left, mi.rcMonitor.top,
            mi.rcMonitor.right - mi.rcMonitor.left,
            mi.rcMonitor.bottom - mi.rcMonitor.top,
            SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    } else {
        SetWindowLongW(g_app.hwndMain, GWL_STYLE, g_app.savedStyle);
        SetWindowPlacement(g_app.hwndMain, &g_app.savedPlacement);
        if (g_app.savedPlacement.showCmd == SW_SHOWMAXIMIZED) {
            MONITORINFO mi{ sizeof(mi) };
            GetMonitorInfoW(MonitorFromWindow(g_app.hwndMain, MONITOR_DEFAULTTONEAREST), &mi);
            SetWindowPos(g_app.hwndMain, nullptr,
                mi.rcWork.left, mi.rcWork.top,
                mi.rcWork.right - mi.rcWork.left,
                mi.rcWork.bottom - mi.rcWork.top,
                SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        } else {
            SetWindowPos(g_app.hwndMain, nullptr, 0, 0, 0, 0,
                SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        }
    }
}

static void SaveCurrentTabState() {
    if (g_app.activeTab < 0 || g_app.activeTab >= (int)g_app.tabs.size()) return;
    DocTab& t = g_app.tabs[g_app.activeTab];
    t.doc = g_app.doc;
    t.filePath = g_app.currentFile;
    t.pages = std::move(g_app.pages);
    t.textCache = std::move(g_app.textCache);
    t.textCacheBuilt = g_app.textCacheBuilt;
    t.zoom = g_app.zoom;
    t.fitMode = g_app.fitMode;
    t.scrollX = g_app.scrollX;
    t.scrollY = g_app.scrollY;
    t.rotation = g_app.rotation;
    t.tool=g_app.tool;
    t.searchVisible=g_app.searchVisible;
    wchar_t query[512]{};GetWindowTextW(g_app.hwndEditSearch,query,512);t.query=query;
    t.matchCase=SendMessageW(g_app.hwndChkMatchCase,BM_GETCHECK,0,0)==BST_CHECKED;
    t.wholeWord=SendMessageW(g_app.hwndChkWholeWord,BM_GETCHECK,0,0)==BST_CHECKED;
    t.results=g_app.searchResults;t.activeMatch=g_app.activeMatch;
    t.outline = std::move(g_app.outlineItems);
}

static void LoadTabState(int idx) {
    CancelDocumentJobs();
    if (idx < 0 || idx >= (int)g_app.tabs.size()) return;
    g_app.activeTab = idx;
    DocTab& t = g_app.tabs[idx];
    g_app.isPanning=g_app.isSelectingText=g_app.isSelectingArea=false;if(GetCapture())ReleaseCapture();
    g_app.doc = t.doc;
    g_app.currentFile = t.filePath;
    g_app.pages = std::move(t.pages);
    g_app.textCache = std::move(t.textCache);
    g_app.textCacheBuilt = t.textCacheBuilt;
    g_app.zoom = t.zoom;
    g_app.fitMode = t.fitMode;
    g_app.scrollX = t.scrollX;
    g_app.scrollY = t.scrollY;
    g_app.rotation = t.rotation;
    g_app.tool=t.tool;
    g_app.searchVisible=t.searchVisible;
    g_app.suppressSearch=true;SetWindowTextW(g_app.hwndEditSearch,t.query.c_str());g_app.suppressSearch=false;
    SendMessageW(g_app.hwndChkMatchCase,BM_SETCHECK,t.matchCase?BST_CHECKED:BST_UNCHECKED,0);
    SendMessageW(g_app.hwndChkWholeWord,BM_SETCHECK,t.wholeWord?BST_CHECKED:BST_UNCHECKED,0);
    g_app.outlineItems = std::move(t.outline);

    RefreshOutline();
    g_app.selPage = -1;
    g_app.selRects.clear();
    g_app.selText.clear();
    g_app.searchGen++;
    g_app.searchResults.clear();
    g_app.activeMatch = -1;

    g_app.searchResults=t.results;g_app.activeMatch=t.activeMatch;RefreshSearchList();
    LayoutShell(g_app.hwndMain);
    RecalcLayout();
    UpdatePageIndicator();
    const wchar_t* fname = wcsrchr(g_app.currentFile.c_str(), L'\\');
    std::wstring title = (fname ? fname + 1 : g_app.currentFile.c_str()) + std::wstring(L" - Fpdf");
    SetWindowTextW(g_app.hwndMain, title.c_str());
    InvalidateRect(g_app.hwndView, nullptr, FALSE);
    if(g_app.searchVisible&&!t.query.empty()&&g_app.searchResults.empty())SetTimer(g_app.hwndMain,1,200,nullptr);
}

static void UpdateNewTabButtonPos(HWND hwnd);

static void CancelDocumentJobs() {
    ++g_app.searchGen;++g_app.docEpoch;KillTimer(g_app.hwndMain,1);
    g_app.renderWorker.Cancel();g_app.searchWorker.Cancel();
    g_app.renderWorker.Drain();g_app.searchWorker.Drain();
    {std::lock_guard<std::mutex> l(g_app.renderMutex);g_app.renderResults.clear();}
    g_app.searching=false;
    for(auto& p:g_app.pages)p.renderToken=0;
    for(auto& t:g_app.tabs)for(auto& p:t.pages)p.renderToken=0;
}
static void CloseTab(int index) {
    if(index<0||index>=int(g_app.tabs.size()))return;
    CancelDocumentJobs();SaveCurrentTabState();
    int next=reader::NextTabAfterClose(int(g_app.tabs.size()),g_app.activeTab,index);
    auto& t=g_app.tabs[index];
    SaveFileState(t.filePath,t.scrollY,t.zoom);
    for(auto& p:t.pages)FreePageBitmap(p);
    {std::lock_guard<std::mutex> l(g_app.pdfMutex);if(t.doc)g_app.pdf.CloseDocument(t.doc);}
    g_app.tabs.erase(g_app.tabs.begin()+index);TabCtrl_DeleteItem(g_app.hwndTab,index);
    g_app.doc=nullptr;g_app.pages.clear();g_app.activeTab=-1;g_app.searchResults.clear();g_app.activeMatch=-1;
    if(next>=0){TabCtrl_SetCurSel(g_app.hwndTab,next);LoadTabState(next);}
    else{g_app.searchVisible=false;g_app.outlineVisible=false;g_app.currentFile.clear();g_app.outlineItems.clear();g_app.textCache.clear();g_app.textCacheBuilt=false;g_app.scrollX=g_app.scrollY=0;SetWindowTextW(g_app.hwndMain,L"Fpdf");RefreshOutline();RefreshSearchList();UpdatePageIndicator();}
    LayoutShell(g_app.hwndMain);UpdateNewTabButtonPos(g_app.hwndMain);InvalidateRect(g_app.hwndView,nullptr,FALSE);
}
static void CloseCurrentTab(){CloseTab(g_app.activeTab);}

struct PasswordDialogState {
    std::wstring password;
    bool accepted = false;
    bool done = false;
    HWND hwndEdit = nullptr;
};

static LRESULT CALLBACK PasswordDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    auto* state = reinterpret_cast<PasswordDialogState*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    switch (msg) {
    case WM_CREATE: {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        return 0;
    }
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == IDOK && state) {
            int len = GetWindowTextLengthW(state->hwndEdit);
            std::wstring buf(len + 1, L'\0');
            GetWindowTextW(state->hwndEdit, &buf[0], len + 1);
            buf.resize(len);
            state->password = std::move(buf);
            state->accepted = true;
            state->done = true;
            DestroyWindow(hwnd);
            return 0;
        }
        if (id == IDCANCEL && state) {
            state->accepted = false;
            state->done = true;
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    }
    case WM_CLOSE:
        if (state) {
            state->accepted = false;
            state->done = true;
        }
        DestroyWindow(hwnd);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static bool PromptPdfPassword(HWND hwndOwner, const std::wstring& filePath, bool wrongPassword, std::wstring& outPassword) {
    static bool classRegistered = false;
    const wchar_t* kClassName = L"FpdfPasswordDialog";
    if (!classRegistered) {
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = PasswordDlgProc;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_BTNFACE + 1);
        wc.lpszClassName = kClassName;
        RegisterClassExW(&wc);
        classRegistered = true;
    }

    std::wstring fileName = filePath;
    size_t slash = filePath.find_last_of(L"\\/");
    if (slash != std::wstring::npos) fileName = filePath.substr(slash + 1);

    int dlgW = 380;
    int dlgH = wrongPassword ? 185 : 165;
    RECT rcOwner = {};
    if (hwndOwner && IsWindowVisible(hwndOwner)) {
        GetWindowRect(hwndOwner, &rcOwner);
    } else {
        rcOwner.right = GetSystemMetrics(SM_CXSCREEN);
        rcOwner.bottom = GetSystemMetrics(SM_CYSCREEN);
    }
    int x = rcOwner.left + ((rcOwner.right - rcOwner.left) - dlgW) / 2;
    int y = rcOwner.top + ((rcOwner.bottom - rcOwner.top) - dlgH) / 2;

    PasswordDialogState state;
    HWND hwndDlg = CreateWindowExW(
        WS_EX_DLGMODALFRAME, kClassName, L"Password PDF",
        WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        x, y, dlgW, dlgH, hwndOwner, nullptr, GetModuleHandleW(nullptr), &state);
    if (!hwndDlg) return false;

    HFONT hFont = reinterpret_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
    std::wstring prompt = L"File \"" + fileName + L"\" dilindungi password.\nMasukkan password:";
    HWND hLbl = CreateWindowExW(0, L"STATIC", prompt.c_str(),
        WS_CHILD | WS_VISIBLE, 16, 14, dlgW - 36, 36, hwndDlg, nullptr, nullptr, nullptr);
    SendMessageW(hLbl, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);

    int editY = 56;
    if (wrongPassword) {
        HWND hErr = CreateWindowExW(0, L"STATIC", L"Password salah. Silakan coba lagi.",
            WS_CHILD | WS_VISIBLE, 16, 52, dlgW - 36, 18, hwndDlg, nullptr, nullptr, nullptr);
        SendMessageW(hErr, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);
        editY = 74;
    }

    state.hwndEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_PASSWORD | ES_AUTOHSCROLL,
        16, editY, dlgW - 38, 24, hwndDlg, reinterpret_cast<HMENU>(1001), nullptr, nullptr);
    SendMessageW(state.hwndEdit, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);

    int btnY = editY + 36;
    HWND hOk = CreateWindowExW(0, L"BUTTON", L"Buka",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
        dlgW - 186, btnY, 78, 26, hwndDlg, reinterpret_cast<HMENU>(IDOK), nullptr, nullptr);
    SendMessageW(hOk, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);

    HWND hCancel = CreateWindowExW(0, L"BUTTON", L"Batal",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        dlgW - 100, btnY, 78, 26, hwndDlg, reinterpret_cast<HMENU>(IDCANCEL), nullptr, nullptr);
    SendMessageW(hCancel, WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);

    if (hwndOwner) EnableWindow(hwndOwner, FALSE);
    SetFocus(state.hwndEdit);

    MSG msg;
    while (!state.done && GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (msg.message == WM_KEYDOWN) {
            if (msg.wParam == VK_RETURN) {
                SendMessageW(hwndDlg, WM_COMMAND, IDOK, 0);
                continue;
            }
            if (msg.wParam == VK_ESCAPE) {
                SendMessageW(hwndDlg, WM_COMMAND, IDCANCEL, 0);
                continue;
            }
        }
        if (!IsDialogMessageW(hwndDlg, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    if (hwndOwner) {
        EnableWindow(hwndOwner, TRUE);
        SetForegroundWindow(hwndOwner);
    }

    if (state.accepted) {
        outPassword = std::move(state.password);
        return true;
    }
    return false;
}

static const wchar_t* PdfOpenError(unsigned long code) {
    switch(code){case 2:return L"File tidak dapat dibuka. Periksa lokasi dan izin akses.";case 3:return L"Format PDF tidak valid atau file rusak.";case 5:return L"Skema keamanan PDF ini tidak didukung.";case 6:return L"Struktur halaman PDF tidak dapat dibaca.";default:return L"PDF gagal dibuka. Penyebab tidak tersedia dari engine.";}
}
// PDFium dimuat malas (lazy): DLL 7,8 MB + InitLibrary hanya disentuh saat PDF
// pertama dibuka, jadi jendela kosong tampil tanpa menunggu engine.
static std::wstring g_pdfiumPath;
static bool EnsurePdfium() {
    if (g_app.pdf.hDll) return true;
    if (g_app.pdf.Load(g_pdfiumPath.c_str())) return true;
    MessageBoxW(g_app.hwndMain, L"Gagal memuat pdfium.dll. Pastikan pdfium.dll berada di folder yang sama.", L"Fpdf", MB_ICONERROR);
    return false;
}
static bool OpenPdfFile(const std::wstring& inputPath) {
    if (!EnsurePdfium()) return false;
    wchar_t absolute[32768]{};DWORD n=GetFullPathNameW(inputPath.c_str(),32768,absolute,nullptr);
    std::wstring path=n&&n<32768?absolute:inputPath;
    // If already open in a tab, switch to it
    for (int i = 0; i < (int)g_app.tabs.size(); ++i) {
        if (_wcsicmp(g_app.tabs[i].filePath.c_str(), path.c_str()) == 0) {
            if (i != g_app.activeTab) {
                SaveCurrentTabState();
                TabCtrl_SetCurSel(g_app.hwndTab, i);
                LoadTabState(i);
            }
            return true;
        }
    }

    std::string utf8 = WideToUtf8(path);
    unsigned long openError=0;FPDF_DOCUMENT newDoc;{std::lock_guard<std::mutex> l(g_app.pdfMutex);newDoc=g_app.pdf.LoadDocument(utf8.c_str(),nullptr);if(!newDoc&&g_app.pdf.GetLastError)openError=g_app.pdf.GetLastError();}
    if (!newDoc) {
        const unsigned long FPDF_ERR_PASSWORD_CODE = 4;
        if(openError==FPDF_ERR_PASSWORD_CODE) {
            bool wrongPassword = false;
            while (!newDoc) {
                std::wstring pass;
                if (!PromptPdfPassword(g_app.hwndMain, path, wrongPassword, pass)) {
                    return false;
                }
                std::string utf8Pass = WideToUtf8(pass);
                {std::lock_guard<std::mutex> l(g_app.pdfMutex);newDoc=g_app.pdf.LoadDocument(utf8.c_str(),utf8Pass.c_str());if(!newDoc&&g_app.pdf.GetLastError)openError=g_app.pdf.GetLastError();}
                SecureZeroMemory(utf8Pass.data(),utf8Pass.size());SecureZeroMemory(pass.data(),pass.size()*sizeof(wchar_t));
                if (!newDoc) {
                    if(openError==FPDF_ERR_PASSWORD_CODE) {
                        wrongPassword = true;
                        continue;
                    }
                    MessageBoxW(g_app.hwndMain,PdfOpenError(openError),L"Fpdf",MB_ICONERROR);
                    return false;
                }
            }
        } else {
            MessageBoxW(g_app.hwndMain,PdfOpenError(openError),L"Fpdf",MB_ICONERROR);
            return false;
        }
    }

    CancelDocumentJobs();
    SaveCurrentTabState();
    g_app.doc = newDoc;
    g_app.currentFile = path;
    g_app.pages.clear();
    g_app.textCache.clear();
    g_app.textCacheBuilt = false;
    g_app.rotation = 0;
    g_app.tool=reader::Tool::Text;
    g_app.suppressSearch=true;SetWindowTextW(g_app.hwndEditSearch,L"");g_app.suppressSearch=false;
    g_app.selPage = -1;
    g_app.selRects.clear();
    g_app.selText.clear();
    g_app.searchGen++;
    g_app.searchResults.clear();
    g_app.activeMatch = -1;
    if (g_app.hwndListSearch) SendMessageW(g_app.hwndListSearch, LB_RESETCONTENT, 0, 0);
    if (g_app.hwndLblSearchCount) SetWindowTextW(g_app.hwndLblSearchCount, L"0 dari 0");

    int count;{std::lock_guard<std::mutex> l(g_app.pdfMutex);count=g_app.pdf.GetPageCount(g_app.doc);}
    g_app.pages.resize(count);
    for (int i = 0; i < count; ++i) {
        double w = 612.0, h = 792.0;
        {std::lock_guard<std::mutex> l(g_app.pdfMutex);g_app.pdf.GetPageSizeByIndex(g_app.doc,i,&w,&h);}
        if(!std::isfinite(w)||w<=0)w=612;if(!std::isfinite(h)||h<=0)h=792;
        g_app.pages[i].widthPt = w;
        g_app.pages[i].heightPt = h;
    }

    g_app.scrollX = 0;
    g_app.scrollY = 0;
    g_app.fitMode = FIT_WIDTH;
    bool foundState = false;
    LoadFileState(path, g_app.scrollY, g_app.zoom, foundState);
    if(foundState&&g_app.restoredPosition.legacy)g_app.fitMode=FIT_NONE;
    AddRecentFile(path);

    g_app.outlineItems.clear();
    if (g_app.pdf.BookmarkGetFirstChild) {
        std::lock_guard<std::mutex> l(g_app.pdfMutex);CollectOutline(g_app.pdf.BookmarkGetFirstChild(g_app.doc,nullptr),0);
    }
    RefreshOutline();
    LayoutShell(g_app.hwndMain);
    RecalcLayout();
    if(foundState&&!g_app.restoredPosition.legacy&&!g_app.pages.empty()){
      auto pos=g_app.restoredPosition;auto& page=g_app.pages[std::min(pos.page,int(g_app.pages.size())-1)];g_app.scrollY=int(page.topPx+pos.anchor*page.heightPx);RecalcLayout();
    }
    UpdatePageIndicator();

    const wchar_t* fname = wcsrchr(path.c_str(), L'\\');
    const wchar_t* shortName = fname ? fname + 1 : path.c_str();
    std::wstring title = std::wstring(shortName) + std::wstring(L" - Fpdf");
    SetWindowTextW(g_app.hwndMain, title.c_str());

    DocTab newTab{};
    g_app.tabs.push_back(std::move(newTab));
    int newIdx = (int)g_app.tabs.size() - 1;
    g_app.activeTab = newIdx;
    g_app.tabs[newIdx].filePath=path;g_app.tabs[newIdx].doc=newDoc;
    TCITEMW tie{};
    tie.mask = TCIF_TEXT;
    std::wstring tabLabel = std::wstring(shortName) + L"  ×";
    tie.pszText = (LPWSTR)tabLabel.c_str();
    TabCtrl_InsertItem(g_app.hwndTab, newIdx, &tie);
    TabCtrl_SetCurSel(g_app.hwndTab, newIdx);
    UpdateNewTabButtonPos(g_app.hwndMain);
    LayoutShell(g_app.hwndMain);
    ApplyTheme();
    InvalidateRect(g_app.hwndView, nullptr, FALSE);
    return true;
}

static void ShowOpenDialog() {
    wchar_t fileBuf[MAX_PATH] = {};
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g_app.hwndMain;
    ofn.lpstrFilter = L"PDF Files (*.pdf)\0*.pdf\0All Files (*.*)\0*.*\0";
    ofn.lpstrFile = fileBuf;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) {
        OpenPdfFile(fileBuf);
    }
}

static void ScrollToMatch(int matchIdx) {
    if (matchIdx < 0 || matchIdx >= (int)g_app.searchResults.size()) return;
    g_app.activeMatch = matchIdx;
    const SearchMatch& m = g_app.searchResults[matchIdx];
    const PageInfo& p = g_app.pages[m.pageIndex];

    RECT rc{};
    GetClientRect(g_app.hwndView, &rc);
    int viewW = rc.right - rc.left;
    int viewH = rc.bottom - rc.top;

    double targetY = p.topPx + p.heightPx * 0.5;
    int newScrollX = g_app.scrollX;

    if (p.widthPx <= viewW) {
        // Page fits inside viewport: keep it centered horizontally
        newScrollX = 0;
    } else {
        int pageMaxScrollX = std::max(0, 40 + p.widthPx - viewW);
        newScrollX = std::clamp(newScrollX, 0, pageMaxScrollX);
        if (!m.rects.empty() && p.heightPx > 0) {
            RECT rcMatch = NormRectToViewPx(m.rects[0], 0, 0, p.widthPx, p.heightPx, g_app.rotation);
            int screenLeft = 20 - newScrollX + rcMatch.left;
            int screenRight = 20 - newScrollX + rcMatch.right;
            int pad = std::min(40, viewW / 8);
            if (screenLeft < pad || screenRight > viewW - pad) {
                double pxX = (rcMatch.left + rcMatch.right) * 0.5;
                newScrollX = std::clamp((int)std::round(20.0 + pxX - viewW * 0.5), 0, pageMaxScrollX);
            }
        }
    }

    if (!m.rects.empty() && p.widthPx > 0 && p.heightPx > 0) {
        RECT rcMatch = NormRectToViewPx(m.rects[0], 0, 0, p.widthPx, p.heightPx, g_app.rotation);
        double pxY = (rcMatch.top + rcMatch.bottom) * 0.5;
        targetY = p.topPx + pxY;
    }

    g_app.scrollX = newScrollX;
    g_app.scrollY = std::clamp((int)std::round(targetY - viewH * 0.5), 0, std::max(0, g_app.totalDocH - viewH));

    SetScrollPos(g_app.hwndView, SB_HORZ, g_app.scrollX, TRUE);
    SetScrollPos(g_app.hwndView, SB_VERT, g_app.scrollY, TRUE);
    UpdatePageIndicator();

    wchar_t buf[64];
    swprintf_s(buf, L"%d dari %d", matchIdx + 1, (int)g_app.searchResults.size());
    SetWindowTextW(g_app.hwndLblSearchCount, buf);
    if (g_app.hwndListSearch) {
        SendMessageW(g_app.hwndListSearch, LB_SETCURSEL, matchIdx, 0);
    }
    InvalidateRect(g_app.hwndView, nullptr, FALSE);
}

static void StartBackgroundSearch() {
    if(g_app.suppressSearch)return;
    uint64_t gen=++g_app.searchGen;g_app.searchWorker.Cancel();
    g_app.searchResults.clear();g_app.activeMatch=-1;RefreshSearchList();
    wchar_t q[512]{};GetWindowTextW(g_app.hwndEditSearch,q,512);std::wstring query=q;
    if(!g_app.doc||query.empty()||!g_app.searchVisible){g_app.searching=false;InvalidateRect(g_app.hwndView,nullptr,FALSE);return;}
    SetWindowTextW(g_app.hwndLblSearchCount,L"Mencari…");g_app.searching=true;
    auto doc=g_app.doc;auto pages=g_app.pages;uint64_t epoch=g_app.docEpoch.load();
    bool mc=SendMessageW(g_app.hwndChkMatchCase,BM_GETCHECK,0,0)==BST_CHECKED,ww=SendMessageW(g_app.hwndChkWholeWord,BM_GETCHECK,0,0)==BST_CHECKED;
    g_app.searchWorker.Submit([doc,pages=std::move(pages),epoch,gen,query,mc,ww]{
      std::vector<SearchMatch> results;bool anyText=false;
      for(int i=0;i<int(pages.size());i++){
        if(gen!=g_app.searchGen.load()||epoch!=g_app.docEpoch.load())return;
        {std::lock_guard<std::mutex> l(g_app.pdfMutex);
          auto page=g_app.pdf.LoadPage(doc,i);auto tp=page&&g_app.pdf.TextLoadPage?g_app.pdf.TextLoadPage(page):nullptr;
          if(tp){int n=g_app.pdf.TextCountChars?g_app.pdf.TextCountChars(tp):0;auto text=ExtractTextRange(tp,0,n);anyText=anyText||!text.empty();
            for(int pos:reader::FindMatches(text,query,mc,ww)){
              if(gen!=g_app.searchGen.load())break;
              SearchMatch m;m.pageIndex=i;m.charIndex=pos;m.charCount=int(query.size());
              int start=std::max(0,pos-35),end=std::min(int(text.size()),pos+m.charCount+65);m.snippet=text.substr(start,end-start);for(auto& c:m.snippet)if(c==L'\r'||c==L'\n'||c==L'\t')c=L' ';
              if(start)m.snippet=L"… "+m.snippet;if(end<int(text.size()))m.snippet+=L" …";
              if(g_app.pdf.TextCountRects&&g_app.pdf.TextGetRect){int count=g_app.pdf.TextCountRects(tp,pos,m.charCount);for(int j=0;j<count;j++){double left,top,right,bottom;if(g_app.pdf.TextGetRect(tp,j,&left,&top,&right,&bottom))m.rects.push_back(PageRectToNorm(page,pages[i],left,top,right,bottom));}}
              results.push_back(std::move(m));
            }
            g_app.pdf.TextClosePage(tp);
          }if(page)g_app.pdf.ClosePage(page);
        }
        std::this_thread::yield();
      }
      if(gen!=g_app.searchGen.load()||epoch!=g_app.docEpoch.load())return;
      {std::lock_guard<std::mutex> l(g_app.searchMutex);g_app.pendingResults=std::move(results);}
      PostMessageW(g_app.hwndMain,WM_APP_SEARCH_DONE,WPARAM(gen),anyText?1:0);
    });
}

static void ShowSearchBar(bool show) {
    if(show&&!g_app.doc)return;
    if(show&&!g_app.searchVisible)g_app.previousOutline=g_app.outlineVisible;
    g_app.searchVisible=show;
    if(show){g_app.outlineVisible=false;LayoutShell(g_app.hwndMain);SetFocus(g_app.hwndEditSearch);SendMessageW(g_app.hwndEditSearch,EM_SETSEL,0,-1);StartBackgroundSearch();}
    else{++g_app.searchGen;KillTimer(g_app.hwndMain,1);g_app.searchWorker.Cancel();g_app.searching=false;g_app.searchResults.clear();g_app.activeMatch=-1;g_app.outlineVisible=g_app.previousOutline;LayoutShell(g_app.hwndMain);InvalidateRect(g_app.hwndView,nullptr,FALSE);SetFocus(g_app.hwndView);}
}

static void ToggleDarkMode() {
    g_app.themePreference=g_app.darkMode?1:2;ApplyTheme();
}

static LRESULT CALLBACK ViewWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_ERASEBKGND:
        return 1; // Prevent flicker; handled in WM_PAINT

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc{};
        GetClientRect(hwnd, &rc);
        int viewW = rc.right - rc.left;
        int viewH = rc.bottom - rc.top;

        if(viewW<=0||viewH<=0){EndPaint(hwnd,&ps);return 0;}
        HDC memDC = CreateCompatibleDC(hdc);
        HBITMAP memBmp = CreateCompatibleBitmap(hdc, viewW, viewH);
        HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, memBmp);

        COLORREF bgCol = CanvasColor();
        HBRUSH bgBrush = CreateSolidBrush(bgCol);
        FillRect(memDC, &rc, bgBrush);
        DeleteObject(bgBrush);

        if (!g_app.pages.empty()) {
            int visTop = g_app.scrollY;
            int visBot = g_app.scrollY + viewH;

            for (int i = 0; i < (int)g_app.pages.size(); ++i) {
                PageInfo& p = g_app.pages[i];
                int pTop = (int)p.topPx;
                int pBot = pTop + p.heightPx;

                // Lazy rendering: only render visible pages; evict far off-screen bitmaps
                if (pBot < visTop - viewH || pTop > visBot + viewH) {
                    if (p.hBitmap) FreePageBitmap(p);
                    continue;
                }

                if (pBot < visTop || pTop > visBot) continue;

                RenderPageToCache(i);

                int drawX = GetPageDrawX(p, viewW);
                int drawY = pTop - g_app.scrollY;

                RECT shadowFar{drawX-1,drawY+2,drawX+p.widthPx+1,drawY+p.heightPx+3};
                HBRUSH shadeFar=CreateSolidBrush(g_app.darkMode?RGB(10,11,13):RGB(224,228,233));FillRect(memDC,&shadowFar,shadeFar);DeleteObject(shadeFar);
                RECT shadow{drawX,drawY+2,drawX+p.widthPx,drawY+p.heightPx+2};
                HBRUSH shade=CreateSolidBrush(g_app.darkMode?RGB(8,9,11):RGB(212,217,224));FillRect(memDC,&shadow,shade);DeleteObject(shade);
                RECT paper{drawX,drawY,drawX+p.widthPx,drawY+p.heightPx};FillRect(memDC,&paper,(HBRUSH)GetStockObject(WHITE_BRUSH));
                Line(memDC,drawX-1,drawY-1,drawX+p.widthPx,drawY-1,g_app.darkMode?RGB(38,41,47):RGB(226,230,236));
                Line(memDC,drawX-1,drawY,drawX-1,drawY+p.heightPx,g_app.darkMode?RGB(38,41,47):RGB(226,230,236));
                if (p.hBitmap) {
                    HDC pageDC = CreateCompatibleDC(memDC);
                    HBITMAP oldPageBmp = (HBITMAP)SelectObject(pageDC, p.hBitmap);
                    BITMAP bm{};GetObjectW(p.hBitmap,sizeof(bm),&bm);SetStretchBltMode(memDC,HALFTONE);
                    StretchBlt(memDC,drawX,drawY,p.widthPx,p.heightPx,pageDC,0,0,bm.bmWidth,bm.bmHeight,SRCCOPY);
                    SelectObject(pageDC, oldPageBmp);
                    DeleteDC(pageDC);
                }

                // Draw search highlights on this visible page
                if (!g_app.searchResults.empty() && p.widthPx > 0 && p.heightPx > 0) {
                    HDC hlDC = CreateCompatibleDC(memDC);
                    HBITMAP hlBmp = CreateCompatibleBitmap(memDC, 1, 1);
                    HBITMAP oldHl = (HBITMAP)SelectObject(hlDC, hlBmp);
                    BLENDFUNCTION bf{ AC_SRC_OVER, 0, 110, 0 };

                    for (int mIdx = 0; mIdx < (int)g_app.searchResults.size(); ++mIdx) {
                        const auto& m = g_app.searchResults[mIdx];
                        if (m.pageIndex != i) continue;
                        bool isActive = (mIdx == g_app.activeMatch);
                        SetPixel(hlDC, 0, 0, isActive ? RGB(255, 110, 0) : RGB(255, 235, 59));
                        bf.SourceConstantAlpha = isActive ? 150 : 95;

                        for (const auto& r : m.rects) {
                            RECT hr = NormRectToViewPx(r, drawX, drawY, p.widthPx, p.heightPx, g_app.rotation);
                            AlphaBlend(memDC, hr.left, hr.top, hr.right - hr.left, hr.bottom - hr.top, hlDC, 0, 0, 1, 1, bf);
                        }
                    }

                    SelectObject(hlDC, oldHl);
                    DeleteObject(hlBmp);
                    DeleteDC(hlDC);
                }

                // Draw text selection highlights (blue)
                if (g_app.selPage == i && !g_app.selRects.empty() && p.widthPx > 0 && p.heightPx > 0) {
                    HDC selDC = CreateCompatibleDC(memDC);
                    HBITMAP selBmp = CreateCompatibleBitmap(memDC, 1, 1);
                    HBITMAP oldSel = (HBITMAP)SelectObject(selDC, selBmp);
                    SetPixel(selDC, 0, 0, RGB(0, 120, 215));
                    BLENDFUNCTION bf{ AC_SRC_OVER, 0, 100, 0 };
                    for (const auto& r : g_app.selRects) {
                        RECT sr = NormRectToViewPx(r, drawX, drawY, p.widthPx, p.heightPx, g_app.rotation);
                        AlphaBlend(memDC, sr.left, sr.top, sr.right - sr.left, sr.bottom - sr.top, selDC, 0, 0, 1, 1, bf);
                    }
                    SelectObject(selDC, oldSel);
                    DeleteObject(selBmp);
                    DeleteDC(selDC);
                }
            }
        } else {
            SetBkMode(memDC, TRANSPARENT);
            int cx = (rc.left + rc.right) / 2;
            int cy = viewH / 2;
            // Mark: rounded tile with a sheet of paper
            int tile = Dip(64);
            RECT iconRc{ cx - tile / 2, cy - Dip(120), cx - tile / 2 + tile, cy - Dip(120) + tile };
            FillRound(memDC, iconRc, Dip(18), g_app.darkMode ? RGB(29,43,67) : RGB(232,240,254));
            int pw = Dip(24), ph = Dip(30);
            RECT sheet{ cx - pw / 2, iconRc.top + (tile - ph) / 2, cx - pw / 2 + pw, iconRc.top + (tile - ph) / 2 + ph };
            FillRound(memDC, sheet, Dip(3), g_app.darkMode ? RGB(22,26,33) : RGB(255,255,255));
            StrokeRound(memDC, sheet, Dip(3), g_app.darkMode ? RGB(48,64,92) : RGB(196,214,246));
            COLORREF mark = AccentColor();
            for (int i = 0; i < 3; ++i) {
                int ly = sheet.top + Dip(8) + i * Dip(6);
                Line(memDC, sheet.left + Dip(6), ly, sheet.right - Dip(6) - (i == 2 ? Dip(6) : 0), ly, mark);
            }
            SetTextColor(memDC, TextColor());
            SelectObject(memDC, g_app.hTitle);
            RECT title{ cx - Dip(320), cy - Dip(44), cx + Dip(320), cy - Dip(8) };
            DrawTextW(memDC, L"Belum ada dokumen", -1, &title, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
            SelectObject(memDC, g_app.hFont);
            SetTextColor(memDC, g_app.darkMode ? RGB(158,168,184) : RGB(88,99,117));
            RECT sub{ cx - Dip(340), cy - Dip(2), cx + Dip(340), cy + Dip(22) };
            DrawTextW(memDC, L"Buka PDF untuk mulai membaca · posisi terakhir kembali otomatis", -1, &sub,
                      DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
            if (g_hSmall) SelectObject(memDC, g_hSmall); else SelectObject(memDC, g_app.hFont);
            SetTextColor(memDC, g_app.darkMode ? RGB(132,143,160) : RGB(113,124,142));
            RECT hint{ cx - Dip(300), cy + Dip(84), cx + Dip(300), cy + Dip(106) };
            DrawTextW(memDC, L"Ctrl + O untuk membuka · atau seret file PDF ke sini", -1, &hint,
                      DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
        }

        // Draw Area Zoom marquee rectangle if active
        if (g_app.isSelectingArea) {
            RECT sel{
                std::min(g_app.areaStart.x, g_app.areaEnd.x),
                std::min(g_app.areaStart.y, g_app.areaEnd.y),
                std::max(g_app.areaStart.x, g_app.areaEnd.x),
                std::max(g_app.areaStart.y, g_app.areaEnd.y)
            };
            HPEN pen = CreatePen(PS_DASH, 2, RGB(0, 120, 215));
            HPEN oldPen = (HPEN)SelectObject(memDC, pen);
            HBRUSH oldBr = (HBRUSH)SelectObject(memDC, GetStockObject(NULL_BRUSH));
            Rectangle(memDC, sel.left, sel.top, sel.right, sel.bottom);
            SelectObject(memDC, oldBr);
            SelectObject(memDC, oldPen);
            DeleteObject(pen);
        }

        BitBlt(hdc, 0, 0, viewW, viewH, memDC, 0, 0, SRCCOPY);
        SelectObject(memDC, oldBmp);
        DeleteObject(memBmp);
        DeleteDC(memDC);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_SIZE:
        RecalcLayout();
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;

    case WM_VSCROLL: {
        SCROLLINFO si{ sizeof(si), SIF_ALL };
        GetScrollInfo(hwnd, SB_VERT, &si);
        int pos = si.nPos;
        switch (LOWORD(wParam)) {
        case SB_LINEUP: pos -= 48; break;
        case SB_LINEDOWN: pos += 48; break;
        case SB_PAGEUP: pos -= si.nPage; break;
        case SB_PAGEDOWN: pos += si.nPage; break;
        case SB_THUMBTRACK: pos = si.nTrackPos; break;
        }
        g_app.scrollY = std::clamp(pos, 0, std::max(0, g_app.totalDocH - (int)si.nPage));
        SetScrollPos(hwnd, SB_VERT, g_app.scrollY, TRUE);
        UpdatePageIndicator();
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_HSCROLL: {
        SCROLLINFO si{ sizeof(si), SIF_ALL };
        GetScrollInfo(hwnd, SB_HORZ, &si);
        int pos = si.nPos;
        switch (LOWORD(wParam)) {
        case SB_LINELEFT: pos -= 48; break;
        case SB_LINERIGHT: pos += 48; break;
        case SB_PAGELEFT: pos -= si.nPage; break;
        case SB_PAGERIGHT: pos += si.nPage; break;
        case SB_THUMBTRACK: pos = si.nTrackPos; break;
        }
        g_app.scrollX = std::clamp(pos, 0, std::max(0, g_app.totalDocW - (int)si.nPage));
        SetScrollPos(hwnd, SB_HORZ, g_app.scrollX, TRUE);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_MOUSEWHEEL: {
        int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        bool ctrlDown = (GetKeyState(VK_CONTROL) & 0x8000) || (GET_KEYSTATE_WPARAM(wParam) & MK_CONTROL);
        if (ctrlDown) {
            POINT pt{ (short)LOWORD(lParam), (short)HIWORD(lParam) };
            ScreenToClient(hwnd, &pt);
            // Progressive zoom step normalized for high-res mice & trackpad pinch
            double step = 0.10;
            if (g_app.zoom >= 4.0) step = 0.40;
            else if (g_app.zoom >= 2.0) step = 0.25;
            else if (g_app.zoom >= 1.0) step = 0.15;
            double notches = (double)delta / (double)WHEEL_DELTA;
            double factor = std::pow(1.0 + step, notches);
            SetZoom(g_app.zoom * factor, &pt);
        } else {
            RECT rc{};
            GetClientRect(hwnd, &rc);
            int viewH = rc.bottom - rc.top;
            g_app.scrollY = std::clamp(g_app.scrollY - (delta / 2), 0, std::max(0, g_app.totalDocH - viewH));
            SetScrollPos(hwnd, SB_VERT, g_app.scrollY, TRUE);
            UpdatePageIndicator();
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    }

    case WM_MOUSEHWHEEL: {
        int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        RECT rc{};
        GetClientRect(hwnd, &rc);
        int viewW = rc.right - rc.left;
        g_app.scrollX = std::clamp(g_app.scrollX + (delta / 2), 0, std::max(0, g_app.totalDocW - viewW));
        SetScrollPos(hwnd, SB_HORZ, g_app.scrollX, TRUE);
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_CAPTURECHANGED:
        g_app.isPanning=g_app.isSelectingArea=g_app.isSelectingText=false;InvalidateRect(hwnd,nullptr,FALSE);return 0;
    case WM_SETCURSOR: {
        if (LOWORD(lParam) == HTCLIENT) {
            if (g_app.isPanning) {
                SetCursor(LoadCursor(nullptr, IDC_SIZEALL));
            } else if ((g_app.tool == reader::Tool::Area)) {
                SetCursor(LoadCursor(nullptr, IDC_CROSS));
            } else if ((g_app.tool == reader::Tool::Hand)) {
                SetCursor(LoadCursor(nullptr, IDC_HAND));
            } else {
                SetCursor(LoadCursor(nullptr, IDC_IBEAM));
            }
            return TRUE;
        }
        break;
    }

    case WM_LBUTTONDOWN: {
        SetFocus(hwnd);
        SetCapture(hwnd);
        POINT pt{ (short)LOWORD(lParam), (short)HIWORD(lParam) };
        auto gesture=reader::ResolveTool(g_app.tool,(GetKeyState(VK_SHIFT)&0x8000)!=0,(GetKeyState(VK_SPACE)&0x8000)!=0);
        if(gesture==reader::Tool::Area) {
            g_app.isSelectingArea = true;
            g_app.areaStart = pt;
            g_app.areaEnd = pt;
        } else if(gesture==reader::Tool::Hand) {
            g_app.isPanning = true;
            g_app.panStartMouse = pt;
            g_app.panStartScrollX = g_app.scrollX;
            g_app.panStartScrollY = g_app.scrollY;
            SetCursor(LoadCursor(nullptr, IDC_SIZEALL));
        } else {
            int pIdx = -1, cIdx = -1;
            g_app.selStartPt = pt;
            if (ScreenToPageChar(pt, pIdx, cIdx, false, -1, false)) {
                g_app.isSelectingText = true;
                g_app.selPage = pIdx;
                g_app.selAnchorChar = cIdx;
                g_app.selEndChar = cIdx;
                UpdateTextSelection(pIdx, cIdx, cIdx);
            } else if (ScreenToPageChar(pt, pIdx, cIdx, true, -1, false)) {
                g_app.isSelectingText = true;
                g_app.selPage = pIdx;
                g_app.selAnchorChar = cIdx;
                g_app.selEndChar = cIdx;
                UpdateTextSelection(pIdx, cIdx, cIdx);
            } else if (pIdx >= 0) {
                g_app.isSelectingText = true;
                g_app.selPage = pIdx;
                g_app.selAnchorChar = -1;
                g_app.selEndChar = -1;
                g_app.selRects.clear();
                g_app.selText.clear();
            } else {
                g_app.selPage = -1;
                g_app.selRects.clear();
                g_app.selText.clear();
            }
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    }

    case WM_MBUTTONDOWN: {
        SetFocus(hwnd);
        SetCapture(hwnd);
        POINT pt{ (short)LOWORD(lParam), (short)HIWORD(lParam) };
        g_app.isPanning = true;
        g_app.panStartMouse = pt;
        g_app.panStartScrollX = g_app.scrollX;
        g_app.panStartScrollY = g_app.scrollY;
        SetCursor(LoadCursor(nullptr, IDC_SIZEALL));
        return 0;
    }

    case WM_MBUTTONUP:
        if (GetCapture() == hwnd) ReleaseCapture();
        if (g_app.isPanning) {
            g_app.isPanning = false;
            SetCursor(LoadCursor(nullptr, (g_app.tool == reader::Tool::Hand) ? IDC_HAND : IDC_IBEAM));
        }
        return 0;

    case WM_RBUTTONDOWN: {
        SetFocus(hwnd);
        SetCapture(hwnd);
        POINT pt{ (short)LOWORD(lParam), (short)HIWORD(lParam) };
        g_app.isPanning = true;
        g_app.rPanMoved = false;
        g_app.panStartMouse = pt;
        g_app.panStartScrollX = g_app.scrollX;
        g_app.panStartScrollY = g_app.scrollY;
        SetCursor(LoadCursor(nullptr, IDC_SIZEALL));
        return 0;
    }

    case WM_RBUTTONUP: {
        if (g_app.isSelectingText) {
            g_app.isSelectingText = false;
        }
        bool wasClick = g_app.isPanning && !g_app.rPanMoved;
        if (g_app.isPanning) {
            g_app.isPanning = false;
            g_app.rPanMoved = false;
            SetCursor(LoadCursor(nullptr, (g_app.tool == reader::Tool::Hand) ? IDC_HAND : IDC_IBEAM));
        }
        if(GetCapture()==hwnd)ReleaseCapture();
        if (wasClick && g_app.doc) {
            HMENU hMenu = CreatePopupMenu();
            AppendMenuW(hMenu, MF_STRING, 7001, L"Salin Teks (Ctrl+C)");
            AppendMenuW(hMenu, MF_STRING, 7002, L"Pilih Semua di Halaman (Ctrl+A)");
            POINT spt{};
            GetCursorPos(&spt);
            int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_LEFTALIGN | TPM_TOPALIGN, spt.x, spt.y, 0, g_app.hwndMain, nullptr);
            DestroyMenu(hMenu);
            if (cmd == 7001) {
                CopyCurrentPageText();
            } else if (cmd == 7002) {
                if(g_app.selPage<0)g_app.selPage=GetCurrentPageIndex();
                int n = 0;
                {
                    std::lock_guard<std::mutex> lock(g_app.pdfMutex);
                    FPDF_PAGE pg = g_app.pdf.LoadPage(g_app.doc, g_app.selPage);
                    if (pg) {
                        FPDF_TEXTPAGE tp = g_app.pdf.TextLoadPage ? g_app.pdf.TextLoadPage(pg) : nullptr;
                        if (tp && g_app.pdf.TextCountChars) n = g_app.pdf.TextCountChars(tp);
                        if (tp) g_app.pdf.TextClosePage(tp);
                        g_app.pdf.ClosePage(pg);
                    }
                }
                if (n > 0) {
                    g_app.selAnchorChar = 0;
                    g_app.selEndChar = n - 1;
                    UpdateTextSelection(g_app.selPage, 0, n - 1);
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            }
        }
        return 0;
    }

    case WM_MOUSEMOVE: {
        POINT pt{ (short)LOWORD(lParam), (short)HIWORD(lParam) };
        if (g_app.isSelectingArea) {
            g_app.areaEnd = pt;
            InvalidateRect(hwnd, nullptr, FALSE);
        } else if (g_app.isSelectingText) {
            int pIdx = -1, cIdx = -1;
            if (g_app.selAnchorChar < 0 &&
                (std::abs(pt.x - g_app.selStartPt.x) > 3 || std::abs(pt.y - g_app.selStartPt.y) > 3)) {
                int ap = -1, ac = -1;
                if (ScreenToPageChar(g_app.selStartPt, ap, ac, true, g_app.selPage, true)) {
                    g_app.selAnchorChar = ac;
                }
            }
            if (ScreenToPageChar(pt, pIdx, cIdx, true, g_app.selPage, true) && pIdx == g_app.selPage) {
                if (g_app.selAnchorChar < 0) {
                    g_app.selAnchorChar = cIdx;
                }
                if (cIdx != g_app.selEndChar || g_app.selRects.empty()) {
                    g_app.selEndChar = cIdx;
                    UpdateTextSelection(g_app.selPage, g_app.selAnchorChar, g_app.selEndChar);
                    InvalidateRect(hwnd, nullptr, FALSE);
                }
            }
        } else if (g_app.isPanning) {
            int dx = g_app.panStartMouse.x - pt.x;
            int dy = g_app.panStartMouse.y - pt.y;
            if (std::abs(dx) > 4 || std::abs(dy) > 4) {
                g_app.rPanMoved = true;
            }
            RECT rc{};
            GetClientRect(hwnd, &rc);
            int viewW = rc.right - rc.left;
            int viewH = rc.bottom - rc.top;
            g_app.scrollX = std::clamp(g_app.panStartScrollX + dx, 0, std::max(0, g_app.totalDocW - viewW));
            g_app.scrollY = std::clamp(g_app.panStartScrollY + dy, 0, std::max(0, g_app.totalDocH - viewH));
            SetScrollPos(hwnd, SB_HORZ, g_app.scrollX, TRUE);
            SetScrollPos(hwnd, SB_VERT, g_app.scrollY, TRUE);
            UpdatePageIndicator();
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;
    }

    case WM_LBUTTONUP: {
        if (g_app.isSelectingArea) {
            g_app.isSelectingArea = false;
            int selW = std::abs(g_app.areaEnd.x - g_app.areaStart.x);
            int selH = std::abs(g_app.areaEnd.y - g_app.areaStart.y);
            if (selW > 12 && selH > 12) {
                RECT rc{};
                GetClientRect(hwnd, &rc);
                int viewW = rc.right - rc.left;
                int viewH = rc.bottom - rc.top;
                double scaleFactor = std::min((double)viewW / selW, (double)viewH / selH);
                int centerX = (g_app.areaStart.x + g_app.areaEnd.x) / 2;
                int centerY = (g_app.areaStart.y + g_app.areaEnd.y) / 2;

                POINT anchor{centerX,centerY};SetZoom(g_app.zoom*scaleFactor,&anchor);
                g_app.scrollX+=centerX-viewW/2;g_app.scrollY+=centerY-viewH/2;RecalcLayout();
                UpdatePageIndicator();
            }
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        if (g_app.isSelectingText) {
            g_app.isSelectingText = false;
        }
        if (g_app.isPanning) {
            g_app.isPanning = false;
            SetCursor(LoadCursor(nullptr, IDC_ARROW));
        }
        if(GetCapture()==hwnd)ReleaseCapture();
        return 0;
    }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

#include "ui_shell.h"

static void UpdateNewTabButtonPos(HWND hwnd) {
    if(!hwnd||!g_app.hwndTab)return;
    RECT rc{};GetClientRect(hwnd,&rc);
    int x=Dip(44)+TabStripContentWidth()+Dip(8);
    int limit=std::max(Dip(48),int(rc.right)-Dip(138)-Dip(32));
    x=std::min(x,limit);
    MoveWindow(GetDlgItem(hwnd,ID_BTN_NEW_TAB),x,Dip(8),Dip(28),Dip(28),TRUE);
}

static LRESULT CALLBACK MainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        SetWindowLongPtrW(hwnd,GWL_STYLE,GetWindowLongPtrW(hwnd,GWL_STYLE)|WS_CLIPCHILDREN);
        g_app.hwndMain=hwnd;CreateShellControls(hwnd);LoadRecentFiles();
        WNDCLASSW vc{};vc.lpfnWndProc=ViewWndProc;vc.hInstance=GetModuleHandleW(nullptr);vc.hCursor=LoadCursor(nullptr,IDC_ARROW);vc.lpszClassName=L"FpdfViewClass";RegisterClassW(&vc);
        g_app.hwndView=CreateWindowExW(0,L"FpdfViewClass",nullptr,WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS|WS_VSCROLL|WS_HSCROLL,0,100,800,500,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);
        g_app.hwndEmptyOpen=CreateWindowW(L"BUTTON",L"Buka PDF",WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,0,0,140,40,hwnd,(HMENU)ID_EMPTY_OPEN,nullptr,nullptr);
        g_app.hwndEmptyRecent=CreateWindowW(L"BUTTON",L"File terbaru",WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,0,0,140,40,hwnd,(HMENU)ID_EMPTY_RECENT,nullptr,nullptr);
        ApplyTheme();LayoutShell(hwnd);DragAcceptFiles(hwnd,TRUE);return 0;
    }

    case WM_DRAWITEM: return DrawShellItem((DRAWITEMSTRUCT*)lParam);
    case WM_PAINT: PaintShell(hwnd);return 0;
    case WM_ERASEBKGND:return 1;
    case WM_CTLCOLOREDIT:case WM_CTLCOLORSTATIC:case WM_CTLCOLORLISTBOX:case WM_CTLCOLORBTN:{
        HDC dc=(HDC)wParam;int id=GetDlgCtrlID((HWND)lParam);
        bool field=id==ID_EDIT_PAGE||id==ID_EDIT_SEARCH;
        bool quiet=id==ID_LBL_PAGES||id==ID_LBL_SEARCH_COUNT;
        SetTextColor(dc,quiet?MutedColor():TextColor());SetBkColor(dc,field?FieldColor():SurfaceColor());
        return (LRESULT)(field?g_app.fieldBrush:g_app.surfaceBrush);
    }
    case WM_SETTINGCHANGE:if(!g_app.themePreference)ApplyTheme();return 0;
    case WM_ACTIVATE:if(LOWORD(wParam)!=WA_INACTIVE){SetTimer(hwnd,3,100,nullptr);}else{KillTimer(hwnd,3);g_app.hoverId=0;InvalidateRect(hwnd,nullptr,FALSE);}return 0;
    case WM_DPICHANGED:{g_app.dpi=HIWORD(wParam);auto* rect=(RECT*)lParam;SetWindowPos(hwnd,nullptr,rect->left,rect->top,rect->right-rect->left,rect->bottom-rect->top,SWP_NOZORDER|SWP_NOACTIVATE);RecreateFonts();ApplyTheme();LayoutShell(hwnd);return 0;}
    case WM_TIMER:
        if(wParam==3){UpdateHoverFromCursor();return 0;}
        if(wParam==1){KillTimer(hwnd,1);StartBackgroundSearch();}
        if(wParam==2){KillTimer(hwnd,2);g_app.notice.clear();InvalidateRect(hwnd,nullptr,FALSE);}
        return 0;
    case WM_APP_RENDER_DONE:{
      std::deque<std::unique_ptr<AppState::RenderResult>> ready;{std::lock_guard<std::mutex> l(g_app.renderMutex);ready.swap(g_app.renderResults);}
      for(auto& r:ready){if(r->epoch!=g_app.docEpoch.load()||r->page>=int(g_app.pages.size()))continue;auto& p=g_app.pages[r->page];
        if(p.renderToken!=r->token)continue;p.renderToken=0;
        if(r->virtualW!=p.widthPx||r->virtualH!=p.heightPx||r->rotation!=g_app.rotation||r->invert!=g_app.invertPages)continue;
        if(r->bitmap){FreePageBitmap(p);p.hBitmap=r->bitmap;r->bitmap=nullptr;p.cachedW=p.widthPx;p.cachedH=p.heightPx;p.cachedDark=r->invert;EnforceCacheBudget(r->page);}
        else {p.renderFailed=true;ShowNotice(L"Halaman gagal dirender. Coba perkecil zoom.");}
      }InvalidateRect(g_app.hwndView,nullptr,FALSE);return 0;
    }

    case WM_NOTIFY: {
        LPNMHDR nm = (LPNMHDR)lParam;
        if(nm->idFrom==ID_LIST_OUTLINE && nm->code==TVN_SELCHANGEDW){auto* tv=(NMTREEVIEWW*)lParam;if(tv->itemNew.lParam>=0 && tv->itemNew.lParam<(LPARAM)g_app.outlineItems.size())JumpToPage(g_app.outlineItems[tv->itemNew.lParam].pageIndex);return 0;}
        if (nm->idFrom == ID_TAB_DOCS && nm->code == TCN_SELCHANGE) {
            int sel = TabCtrl_GetCurSel(g_app.hwndTab);
            if (sel >= 0 && sel != g_app.activeTab && sel < (int)g_app.tabs.size()) {
                SaveCurrentTabState();
                LoadTabState(sel);
            }
        }
        break;
    }

    case WM_GETMINMAXINFO: {
        MINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
        mmi->ptMinTrackSize.x = Dip(640);
        mmi->ptMinTrackSize.y = Dip(420);
        if (!g_app.fullscreen) {
            HMONITOR hMon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
            MONITORINFO mi{ sizeof(mi) };
            if (GetMonitorInfoW(hMon, &mi)) {
                mmi->ptMaxPosition.x = mi.rcWork.left - mi.rcMonitor.left;
                mmi->ptMaxPosition.y = mi.rcWork.top - mi.rcMonitor.top;
                mmi->ptMaxSize.x = mi.rcWork.right - mi.rcWork.left;
                mmi->ptMaxSize.y = mi.rcWork.bottom - mi.rcMonitor.top;
            }
        }
        return 0;
    }

    case WM_NCHITTEST: {
        LRESULT hit = DefWindowProcW(hwnd, msg, wParam, lParam);
        if (hit == HTCLIENT) {
            POINT pt{ (short)LOWORD(lParam), (short)HIWORD(lParam) };
            ScreenToClient(hwnd, &pt);
            RECT rc{}; GetClientRect(hwnd, &rc);
            if (!g_app.fullscreen && !IsZoomed(hwnd)) {
                if (pt.x < 6) return HTLEFT;
                if (pt.x > rc.right - 6) return HTRIGHT;
                if (pt.y < 6) return HTTOP;
                if (pt.y > rc.bottom - 6) return HTBOTTOM;
            }
            if (!g_app.fullscreen && pt.y < Dip(UI_HEADER_H)) return HTCAPTION;
        }
        return hit;
    }

    case WM_SIZE:LayoutShell(hwnd);return 0;

    case WM_APP_SEARCH_DONE: {
        uint64_t gen = (uint64_t)wParam;
        if (gen != g_app.searchGen.load()) return 0;
        g_app.searching=false;
        {
            std::lock_guard<std::mutex> lock(g_app.searchMutex);
            g_app.searchResults = std::move(g_app.pendingResults);
        }
        RefreshSearchList();
        if (g_app.searchResults.empty()) {
            g_app.activeMatch = -1;
            SetWindowTextW(g_app.hwndLblSearchCount, lParam?L"Tidak ditemukan":L"Tidak ada teks yang dapat dicari.");
            InvalidateRect(g_app.hwndView, nullptr, FALSE);
        } else {
            ScrollToMatch(0);
        }
        return 0;
    }

    case WM_DROPFILES: {
        HDROP hDrop = (HDROP)wParam;
        UINT count = DragQueryFileW(hDrop, 0xFFFFFFFF, nullptr, 0);
        for (UINT i = 0; i < count; ++i) {
            wchar_t path[MAX_PATH]{};
            if (DragQueryFileW(hDrop, i, path, MAX_PATH)) {
                OpenPdfFile(path);
            }
        }
        DragFinish(hDrop);
        return 0;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);
        if (id == ID_EDIT_SEARCH && code == EN_CHANGE) {
            if(g_app.suppressSearch)return 0;
            ++g_app.searchGen;g_app.searchWorker.Cancel();g_app.searchResults.clear();g_app.activeMatch=-1;RefreshSearchList();
            SetWindowTextW(g_app.hwndLblSearchCount,L"Mencari…");SetTimer(hwnd,1,200,nullptr);InvalidateRect(g_app.hwndView,nullptr,FALSE);
            return 0;
        }
        if (id == ID_LIST_SEARCH_RESULTS && code == LBN_SELCHANGE) {
            int sel = (int)SendMessageW(g_app.hwndListSearch, LB_GETCURSEL, 0, 0);
            if (sel >= 0) ScrollToMatch(sel);
            return 0;
        }
        if(id>=5000&&id<5000+(int)g_app.recentFiles.size()){OpenPdfFile(g_app.recentFiles[id-5000]);return 0;}
        switch (id) {
        case ID_EMPTY_OPEN:
        case ID_BTN_NEW_TAB:
        case ID_BTN_OPEN: ShowOpenDialog(); break;
        case ID_BTN_WIN_MIN: ShowWindow(hwnd, SW_MINIMIZE); break;
        case ID_BTN_WIN_MAX: ShowWindow(hwnd, IsZoomed(hwnd) ? SW_RESTORE : SW_MAXIMIZE); break;
        case ID_BTN_WIN_CLOSE: PostMessageW(hwnd, WM_CLOSE, 0, 0); break;
        case ID_BTN_PREV: JumpToPage(GetCurrentPageIndex() - 1); break;
        case ID_BTN_NEXT: JumpToPage(GetCurrentPageIndex() + 1); break;
        case ID_BTN_ZOOM_OUT: SetZoom(g_app.zoom / 1.2); break;
        case ID_BTN_ZOOM_IN: SetZoom(g_app.zoom * 1.2); break;
        case ID_LBL_ZOOM: {
            static const int presets[] = { 50, 75, 100, 125, 150, 200, 300, 400, 800 };
            HMENU hMenu = CreatePopupMenu();
            AddFitItems(hMenu);
            AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
            for (int i = 0; i < 9; ++i) {
                wchar_t buf[16];
                swprintf_s(buf, L"%d%%", presets[i]);
                AppendMenuW(hMenu, MF_STRING, 6000 + i, buf);
            }
            RECT rBtn{};
            GetWindowRect(g_app.hwndLblZoom, &rBtn);
            int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_LEFTALIGN, rBtn.left, rBtn.bottom, 0, hwnd, nullptr);
            DestroyMenu(hMenu);
            if (cmd >= 6000 && cmd < 6009) {
                SetZoom(presets[cmd - 6000] / 100.0);
            }
            break;
        }
        case ID_BTN_FIT_WIDTH: {
            int cur = GetCurrentPageIndex();
            g_app.fitMode = FIT_WIDTH;
            RecalcLayout();
            g_app.scrollX = 0;
            if (!g_app.pages.empty()) {
                g_app.scrollY = std::max(0, (int)g_app.pages[cur].topPx - g_app.pageGap);
            }
            SetScrollPos(g_app.hwndView, SB_HORZ, g_app.scrollX, TRUE);
            SetScrollPos(g_app.hwndView, SB_VERT, g_app.scrollY, TRUE);
            UpdatePageIndicator();
            InvalidateRect(g_app.hwndView, nullptr, FALSE);
            break;
        }
        case ID_BTN_FIT_PAGE: {
            int cur = GetCurrentPageIndex();
            g_app.fitMode = FIT_PAGE;
            RecalcLayout();
            g_app.scrollX = 0;
            if (!g_app.pages.empty()) {
                g_app.scrollY = std::max(0, (int)g_app.pages[cur].topPx - g_app.pageGap);
            }
            SetScrollPos(g_app.hwndView, SB_HORZ, g_app.scrollX, TRUE);
            SetScrollPos(g_app.hwndView, SB_VERT, g_app.scrollY, TRUE);
            UpdatePageIndicator();
            InvalidateRect(g_app.hwndView, nullptr, FALSE);
            break;
        }
        case ID_BTN_FIT_HEIGHT: {
            int cur = GetCurrentPageIndex();
            g_app.fitMode = FIT_HEIGHT;
            RecalcLayout();
            g_app.scrollX = 0;
            if (!g_app.pages.empty()) {
                g_app.scrollY = std::max(0, (int)g_app.pages[cur].topPx - g_app.pageGap);
            }
            SetScrollPos(g_app.hwndView, SB_HORZ, g_app.scrollX, TRUE);
            SetScrollPos(g_app.hwndView, SB_VERT, g_app.scrollY, TRUE);
            UpdatePageIndicator();
            InvalidateRect(g_app.hwndView, nullptr, FALSE);
            break;
        }
        case ID_BTN_TEXT:SetReaderTool(reader::Tool::Text);break;
        case ID_BTN_HAND_CURSOR:SetReaderTool(reader::Tool::Hand);break;
        case ID_BTN_AREA_ZOOM:SetReaderTool(reader::Tool::Area);break;
        case ID_BTN_SEARCH:ShowSearchBar(true);break;
        case ID_BTN_FIT_MENU:ShowFitMenu(hwnd);break;
        case ID_BTN_MORE:ShowMoreMenu(hwnd);break;
        case ID_PANEL_CLOSE:if(g_app.searchVisible)ShowSearchBar(false);else{g_app.outlineVisible=false;LayoutShell(hwnd);}break;
        case ID_THEME_SYSTEM:case ID_THEME_LIGHT:case ID_THEME_DARK:g_app.themePreference=id-ID_THEME_SYSTEM;ApplyTheme();break;
        case ID_INVERT:g_app.invertPages=!g_app.invertPages;FreeAllBitmaps();ApplyTheme();InvalidateRect(g_app.hwndView,nullptr,FALSE);break;
        case ID_HELP:MessageBoxW(hwnd,L"Ctrl+O  Buka PDF\nCtrl+W  Tutup tab\nCtrl+F  Cari dalam dokumen\nCtrl+C / Ctrl+A  Salin / pilih semua di halaman\nCtrl+P  Cetak\nCtrl+0 / Ctrl+1  Sesuaikan halaman / 100%\nCtrl++ / Ctrl+-  Perbesar / perkecil\nCtrl+roda  Zoom pada kursor\nSpace+seret  Geser sementara\nShift+seret  Perbesar area\nCtrl+D  Tema terang / gelap\nF11  Layar penuh\nEscape  Batalkan interaksi terdekat",L"Pintasan keyboard",MB_OK);break;
        case ID_BTN_DARK_MODE:
            ToggleDarkMode();
            break;
        case ID_BTN_ROTATE:
            g_app.rotation = (g_app.rotation + 1) % 4;
            FreeAllBitmaps();
            RecalcLayout();
            UpdatePageIndicator();
            InvalidateRect(g_app.hwndView, nullptr, FALSE);
            break;
        case ID_BTN_OUTLINE:
            if(g_app.searchVisible)ShowSearchBar(false);
            g_app.outlineVisible=!g_app.outlineVisible;LayoutShell(hwnd);break;
        case ID_BTN_FULLSCREEN:
            ToggleFullscreen();
            break;
        case ID_BTN_PRINT:
            PrintDocument();
            break;
        case ID_BTN_SNAPSHOT:
            CopyViewportSnapshot();
            break;
        case ID_BTN_COPY_TEXT:CopyCurrentPageText();break;
        case ID_SELECT_ALL:{
          if(!g_app.doc||g_app.pages.empty())break;
          int pageIndex=GetCurrentPageIndex(),count=0;
          {std::lock_guard<std::mutex> lock(g_app.pdfMutex);auto page=g_app.pdf.LoadPage(g_app.doc,pageIndex);auto tp=page&&g_app.pdf.TextLoadPage?g_app.pdf.TextLoadPage(page):nullptr;if(tp){count=g_app.pdf.TextCountChars(tp);g_app.pdf.TextClosePage(tp);}if(page)g_app.pdf.ClosePage(page);}
          if(count){g_app.selPage=pageIndex;g_app.selAnchorChar=0;g_app.selEndChar=count-1;UpdateTextSelection(pageIndex,0,count-1);InvalidateRect(g_app.hwndView,nullptr,FALSE);}else ShowNotice(L"Tidak ada teks yang dapat disalin pada halaman ini.");break;
        }
        case ID_BTN_DEFAULT_APP:
            ShellExecuteW(nullptr, L"open", L"ms-settings:defaultapps", nullptr, nullptr, SW_SHOW);
            break;
        case ID_EMPTY_RECENT:
        case ID_BTN_RECENT: {
            HMENU hMenu = CreatePopupMenu();
            for (size_t i = 0; i < g_app.recentFiles.size(); ++i) {
                AppendMenuW(hMenu, MF_STRING, 5000 + i, g_app.recentFiles[i].c_str());
            }
            if (g_app.recentFiles.empty()) AppendMenuW(hMenu, MF_STRING | MF_GRAYED, 0, L"(Kosong)");
            POINT pt{}; GetCursorPos(&pt);
            int cmd = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_LEFTALIGN, pt.x, pt.y, 0, hwnd, nullptr);
            DestroyMenu(hMenu);
            if (cmd >= 5000 && cmd < 5000 + (int)g_app.recentFiles.size()) {
                OpenPdfFile(g_app.recentFiles[cmd - 5000]);
            }
            break;
        }
        case ID_BTN_SEARCH_NEXT:
            if (!g_app.searchResults.empty()) {
                ScrollToMatch((g_app.activeMatch + 1) % (int)g_app.searchResults.size());
            }
            break;
        case ID_BTN_SEARCH_PREV:
            if (!g_app.searchResults.empty()) {
                int n = (int)g_app.searchResults.size();
                ScrollToMatch((g_app.activeMatch - 1 + n) % n);
            }
            break;
        case ID_CHK_MATCH_CASE:
        case ID_CHK_WHOLE_WORD: {
            HWND chip=GetDlgItem(hwnd,id);
            if(chip){
                bool now=SendMessageW(chip,BM_GETCHECK,0,0)==BST_CHECKED;
                SendMessageW(chip,BM_SETCHECK,now?BST_UNCHECKED:BST_CHECKED,0);
                InvalidateRect(chip,nullptr,FALSE);
            }
            StartBackgroundSearch();
            break;
        }
        case ID_BTN_SEARCH_CLOSE:
            ShowSearchBar(false);
            break;
        }
        return 0;
    }

    case WM_DESTROY:
        CancelDocumentJobs();SaveCurrentTabState();
        g_app.renderWorker.Shutdown();g_app.searchWorker.Shutdown();
        for(auto& t:g_app.tabs){SaveFileState(t.filePath,t.scrollY,t.zoom);for(auto& p:t.pages)FreePageBitmap(p);if(t.doc)g_app.pdf.CloseDocument(t.doc);}
        g_app.doc=nullptr;g_app.pdf.Unload();
        if(g_app.hFont)DeleteObject(g_app.hFont);if(g_app.hBold)DeleteObject(g_app.hBold);if(g_app.hIcons)DeleteObject(g_app.hIcons);if(g_app.hTitle)DeleteObject(g_app.hTitle);if(g_hSmall)DeleteObject(g_hSmall);
        if(g_app.surfaceBrush)DeleteObject(g_app.surfaceBrush);if(g_app.fieldBrush)DeleteObject(g_app.fieldBrush);
        PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR lpCmdLine, int nCmdShow) {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    INITCOMMONCONTROLSEX ic{sizeof(ic),ICC_TAB_CLASSES|ICC_TREEVIEW_CLASSES|ICC_STANDARD_CLASSES};InitCommonControlsEx(&ic);
    g_app.dpi=GetDpiForSystem();
    wchar_t exePath[32768]{};GetModuleFileNameW(nullptr,exePath,32768);g_pdfiumPath=exePath;g_pdfiumPath=g_pdfiumPath.substr(0,g_pdfiumPath.find_last_of(L"\\")+1)+L"pdfium.dll";

    WNDCLASSW wc{};
    wc.lpfnWndProc = MainWndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = L"FpdfMainClass";
    RegisterClassW(&wc);

    RECT rcWork{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &rcWork, 0);
    int workW = rcWork.right - rcWork.left;
    int workH = rcWork.bottom - rcWork.top;
    int initW = std::min(Dip(1380), std::max(Dip(640), workW - 40));
    int initH = std::min(Dip(900), std::max(Dip(420), workH - 40));
    int initX = rcWork.left + std::max(0, (workW - initW) / 2);
    int initY = rcWork.top + std::max(0, (workH - initH) / 2);

    g_app.hwndMain = CreateWindowExW(0, L"FpdfMainClass", L"Fpdf",
        WS_POPUP | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU,
        initX, initY, initW, initH,
        nullptr, nullptr, hInst, nullptr);

    ShowWindow(g_app.hwndMain, nCmdShow);
    UpdateWindow(g_app.hwndMain);

    if (lpCmdLine && lpCmdLine[0]) {
        std::wstring arg = lpCmdLine;
        if (arg.size() >= 2 && arg.front() == L'"' && arg.back() == L'"') {
            arg = arg.substr(1, arg.size() - 2);
        }
        OpenPdfFile(arg);
    }

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        // Handle Enter in page jump box, search box & keyboard shortcuts
        if (msg.message == WM_KEYDOWN) {
            if (msg.hwnd == g_app.hwndEditPage && msg.wParam == VK_RETURN) {
                wchar_t buf[32]{};
                GetWindowTextW(g_app.hwndEditPage, buf, 32);
                int p = _wtoi(buf);
                if(p>=1&&p<=int(g_app.pages.size()))JumpToPage(p-1);else{MessageBeep(MB_ICONWARNING);ShowNotice(L"Nomor halaman di luar rentang dokumen.");SetFocus(g_app.hwndView);UpdatePageIndicator();}
                SetFocus(g_app.hwndView);
                continue;
            }
            if (msg.hwnd == g_app.hwndEditSearch && msg.wParam == VK_RETURN) {
                if (!g_app.searchResults.empty()) {
                    int n = (int)g_app.searchResults.size();
                    if (GetKeyState(VK_SHIFT) & 0x8000) {
                        ScrollToMatch((g_app.activeMatch - 1 + n) % n);
                    } else {
                        ScrollToMatch((g_app.activeMatch + 1) % n);
                    }
                }
                continue;
            }
            if (msg.wParam == VK_F11) {
                ToggleFullscreen();
                continue;
            }
            if(msg.wParam==VK_ESCAPE){
                if(g_app.isPanning||g_app.isSelectingArea||g_app.isSelectingText){g_app.isPanning=g_app.isSelectingArea=g_app.isSelectingText=false;ReleaseCapture();InvalidateRect(g_app.hwndView,nullptr,FALSE);continue;}
                if(g_app.searchVisible){ShowSearchBar(false);continue;}
                if(g_app.fullscreen){ToggleFullscreen();continue;}
            }
            if (GetKeyState(VK_CONTROL) & 0x8000) {
                bool inEdit = (msg.hwnd == g_app.hwndEditSearch || msg.hwnd == g_app.hwndEditPage);
                if (msg.wParam == 'W') { CloseCurrentTab(); continue; }
                if (msg.wParam == VK_TAB && g_app.tabs.size() > 1) {
                    int n = (int)g_app.tabs.size();
                    int step = (GetKeyState(VK_SHIFT) & 0x8000) ? -1 : 1;
                    int next = ((g_app.activeTab + step) % n + n) % n;
                    SelectDocTab(next);
                    continue;
                }
                if (msg.wParam == 'C' && !inEdit) { CopyCurrentPageText(); continue; }
                if (msg.wParam == 'A' && !inEdit && g_app.doc && !g_app.pages.empty()) {
                    int pgIdx = GetCurrentPageIndex();
                    int n = 0;
                    {
                        std::lock_guard<std::mutex> lock(g_app.pdfMutex);
                        FPDF_PAGE pg = g_app.pdf.LoadPage(g_app.doc, pgIdx);
                        if (pg) {
                            FPDF_TEXTPAGE tp = g_app.pdf.TextLoadPage ? g_app.pdf.TextLoadPage(pg) : nullptr;
                            if (tp && g_app.pdf.TextCountChars) n = g_app.pdf.TextCountChars(tp);
                            if (tp) g_app.pdf.TextClosePage(tp);
                            g_app.pdf.ClosePage(pg);
                        }
                    }
                    if (n > 0) {
                        g_app.selPage = pgIdx;
                        g_app.selAnchorChar = 0;
                        g_app.selEndChar = n - 1;
                        UpdateTextSelection(pgIdx, 0, n - 1);
                        InvalidateRect(g_app.hwndView, nullptr, FALSE);
                    }
                    continue;
                }
                if (msg.wParam == 'F') { ShowSearchBar(true); continue; }
                if (msg.wParam == 'P') { PrintDocument(); continue; }
                if (msg.wParam == 'O') { ShowOpenDialog(); continue; }
                if (msg.wParam == 'D') { ToggleDarkMode(); continue; }
                if (msg.wParam == VK_OEM_PLUS || msg.wParam == VK_ADD) { SetZoom(g_app.zoom * 1.2); continue; }
                if (msg.wParam == VK_OEM_MINUS || msg.wParam == VK_SUBTRACT) { SetZoom(g_app.zoom / 1.2); continue; }
                if (msg.wParam == '0') {
                    g_app.fitMode = FIT_PAGE; RecalcLayout(); InvalidateRect(g_app.hwndView, nullptr, FALSE); continue;
                }
                if (msg.wParam == '1') { SetZoom(1.0); continue; }
            }
        }
        if(IsDialogMessageW(g_app.hwndMain,&msg))continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
