from pathlib import Path
p=Path('src/main.cpp')
s=p.read_text(encoding='utf-8-sig')
def rep(a,b):
 global s
 if a not in s: raise RuntimeError('Missing anchor '+a[:100])
 s=s.replace(a,b)
def block(start,end,new):
 global s
 a=s.index(start);b=s.index(end,a)
 s=s[:a]+new+'\n\n'+s[b:]
rep('#include "pdfium_api.h"','#include "pdfium_api.h"\n#include "reader_core.h"\n#include "pdf_worker.h"\n#include <uxtheme.h>\n#include <memory>\n#include <deque>\n#include <windowsx.h>')
rep('#define WM_APP_SEARCH_DONE (WM_APP + 1)','#define WM_APP_SEARCH_DONE (WM_APP + 1)\n#define WM_APP_RENDER_DONE (WM_APP + 2)')
rep('    ID_BTN_DEFAULT_APP,','    ID_BTN_DEFAULT_APP,\n    ID_BTN_TEXT, ID_BTN_SEARCH, ID_BTN_FIT_MENU, ID_BTN_MORE,\n    ID_THEME_SYSTEM, ID_THEME_LIGHT, ID_THEME_DARK, ID_INVERT, ID_HELP, ID_SELECT_ALL,\n    ID_PANEL_CLOSE, ID_EMPTY_OPEN, ID_EMPTY_RECENT,')
rep('    bool cachedDark = false;','    bool cachedDark = false;\n    uint64_t renderToken = 0;\n    int pendingW=0,pendingH=0,pendingRotation=0;\n    bool pendingInvert=false;')
# Move PDF rectangle/search types ahead of per-document tab state.
a=s.index('struct PdfRect {');b=s.index('struct AppState {')
types=s[a:b];s=s[:a]+s[b:];at=s.index('struct DocTab {');s=s[:at]+types+s[at:]
rep('    int pageIndex = 0;\n};\n\nstruct PdfRect', '    int pageIndex = 0;\n    int depth = 0;\n};\n\nstruct PdfRect')
rep('    std::vector<OutlineItem> outline;','    std::vector<OutlineItem> outline;\n    reader::Tool tool=reader::Tool::Text;\n    std::wstring query;\n    bool matchCase=false,wholeWord=false;\n    std::vector<SearchMatch> results;\n    int activeMatch=-1;')
rep('    PdfiumAPI pdf;','    PdfiumAPI pdf;\n    PdfWorker renderWorker, searchWorker;\n    std::atomic<uint64_t> docEpoch{1};\n    uint64_t nextRenderToken=0;\n    std::mutex renderMutex;\n    struct RenderResult {\n        uint64_t epoch=0,token=0;int page=0,w=0,h=0,virtualW=0,virtualH=0,rotation=0;bool invert=false;HBITMAP bitmap=nullptr;\n        ~RenderResult(){if(bitmap)DeleteObject(bitmap);}\n    };\n    std::deque<std::unique_ptr<RenderResult>> renderResults;\n    UINT dpi=96;\n    HFONT hBold=nullptr,hIcons=nullptr,hTitle=nullptr;\n    HWND hwndTooltip=nullptr,hwndPanelClose=nullptr,hwndEmptyOpen=nullptr,hwndEmptyRecent=nullptr;\n    HBRUSH surfaceBrush=nullptr,fieldBrush=nullptr;\n    int sidebarWidth=260,hoverId=0,themePreference=0;\n    bool invertPages=false,previousOutline=false,suppressSearch=false,searching=false;\n    reader::Tool tool=reader::Tool::Text;\n    std::wstring notice;\n    ULONGLONG noticeUntil=0;')
rep('    bool areaZoomMode = false;\n    bool handMode = false;','')
# Preserve references through exclusive enum, replacing boolean readers and assigning handlers separately below.
s=s.replace('g_app.areaZoomMode','(g_app.tool == reader::Tool::Area)').replace('g_app.handMode','(g_app.tool == reader::Tool::Hand)')
rep('static AppState g_app;','static AppState g_app;\nstatic void LayoutShell(HWND hwnd);\nstatic void ApplyTheme();\nstatic void RefreshOutline();\nstatic void RefreshSearchList();\nstatic void ShowNotice(const std::wstring& text);\nstatic void SetReaderTool(reader::Tool tool);\nstatic void CancelDocumentJobs();\nstatic void CloseTab(int index);\nstatic int Dip(int value){return MulDiv(value,g_app.dpi,96);}')
rep('        p.cachedH = 0;','        p.cachedH = 0;\n        p.renderToken = 0;')
# Better active page at document end and actual per-page zoom in mixed-size fit.
rep('    return 0;\n}\n\nstatic void UpdatePageIndicator()', '    return midY >= g_app.pages.back().topPx ? (int)g_app.pages.size()-1 : 0;\n}\n\nstatic void UpdatePageIndicator()')
rep('    int cur = GetCurrentPageIndex() + 1;','    int cur = GetCurrentPageIndex() + 1;\n    const auto& pg=g_app.pages[cur-1];\n    g_app.zoom=pg.widthPx/(EffectiveWidthPt(pg)*(96.0/72.0));\n    wchar_t zb[32];swprintf_s(zb,L"%d%%",int(std::round(g_app.zoom*100)));SetWindowTextW(g_app.hwndLblZoom,zb);\n    EnableWindow(GetDlgItem(g_app.hwndMain,ID_BTN_PREV),cur>1);\n    EnableWindow(GetDlgItem(g_app.hwndMain,ID_BTN_NEXT),cur<(int)g_app.pages.size());\n    InvalidateRect(g_app.hwndMain,nullptr,FALSE);')
rep('        p.widthPx = std::max(1, (int)std::round(effW * pScale));','        pScale=std::clamp(pScale,g_app.minZoom*(96./72.),g_app.maxZoom*(96./72.));\n        p.widthPx = std::max(1, (int)std::round(effW * pScale));')
# Async render caches. Worker snapshots never touch live page vector.
block('static void RenderPageToCache(int idx) {','static std::wstring GetIniPath()',r'''static void RenderPageToCache(int idx) {
    auto& p=g_app.pages[idx];
    if(p.hBitmap && p.cachedW==p.widthPx && p.cachedH==p.heightPx && p.cachedDark==g_app.invertPages)return;
    if(p.renderToken && p.pendingW==p.widthPx && p.pendingH==p.heightPx && p.pendingRotation==g_app.rotation && p.pendingInvert==g_app.invertPages)return;
    const uint64_t token=++g_app.nextRenderToken,epoch=g_app.docEpoch.load();
    p.renderToken=token;p.pendingW=p.widthPx;p.pendingH=p.heightPx;p.pendingRotation=g_app.rotation;p.pendingInvert=g_app.invertPages;
    int vw=p.widthPx,vh=p.heightPx,rotation=g_app.rotation;bool invert=g_app.invertPages;
    auto doc=g_app.doc;
    g_app.renderWorker.Submit([idx,token,epoch,vw,vh,rotation,invert,doc]{
        if(epoch!=g_app.docEpoch.load())return;
        auto result=std::make_unique<AppState::RenderResult>();
        result->epoch=epoch;result->token=token;result->page=idx;result->virtualW=vw;result->virtualH=vh;result->rotation=rotation;result->invert=invert;
        auto size=reader::BitmapSize(vw,vh);result->w=size.w;result->h=size.h;
        { std::lock_guard<std::mutex> lock(g_app.pdfMutex);
          if(epoch!=g_app.docEpoch.load())return;
          FPDF_PAGE page=g_app.pdf.LoadPage(doc,idx);
          FPDF_BITMAP bmp=page?g_app.pdf.BitmapCreate(size.w,size.h,0):nullptr;
          if(bmp){
            g_app.pdf.BitmapFillRect(bmp,0,0,size.w,size.h,0xFFFFFFFF);
            g_app.pdf.RenderPageBitmap(bmp,page,0,0,size.w,size.h,rotation,FPDF_ANNOT|FPDF_LCD_TEXT);
            auto* buffer=static_cast<unsigned char*>(g_app.pdf.BitmapGetBuffer(bmp));int stride=g_app.pdf.BitmapGetStride(bmp);
            BITMAPINFO bmi{};bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bmi.bmiHeader.biWidth=size.w;bmi.bmiHeader.biHeight=-size.h;bmi.bmiHeader.biPlanes=1;bmi.bmiHeader.biBitCount=32;
            void* pixels=nullptr;result->bitmap=CreateDIBSection(nullptr,&bmi,DIB_RGB_COLORS,&pixels,nullptr,0);
            if(buffer&&pixels){for(int y=0;y<size.h;y++){auto* dest=static_cast<unsigned char*>(pixels)+size_t(y)*size.w*4;memcpy(dest,buffer+size_t(y)*stride,size_t(size.w)*4);if(invert)for(int x=0;x<size.w*4;x++)if(x%4!=3)dest[x]=(255-dest[x])*210/255+28;}}
            else if(result->bitmap){DeleteObject(result->bitmap);result->bitmap=nullptr;}
            g_app.pdf.BitmapDestroy(bmp);
          }
          if(page)g_app.pdf.ClosePage(page);
        }
        if(epoch!=g_app.docEpoch.load())return;
        {std::lock_guard<std::mutex> lock(g_app.renderMutex);g_app.renderResults.push_back(std::move(result));}
        PostMessageW(g_app.hwndMain,WM_APP_RENDER_DONE,0,0);
    });
}''')
rep('g_app.outlineItems.push_back({ indent + titleBuf, pageIdx });','g_app.outlineItems.push_back({ titleBuf, pageIdx, depth });')
rep('static void CollectOutline(FPDF_BOOKMARK bm, int depth) {','static void CollectOutline(FPDF_BOOKMARK bm, int depth) {\n    if(depth>64)return;')
# Safe print layout and abort handling, retaining native dialog.
block('static void PrintDocument() {','static void CopyViewportSnapshot()',r'''static void PrintDocument() {
    if(!g_app.doc || g_app.pages.empty())return;
    PRINTDLGW pd{};pd.lStructSize=sizeof(pd);pd.hwndOwner=g_app.hwndMain;pd.Flags=PD_RETURNDC|PD_USEDEVMODECOPIESANDCOLLATE;
    pd.nFromPage=pd.nMinPage=1;pd.nToPage=pd.nMaxPage=(WORD)std::min<size_t>(65535,g_app.pages.size());
    if(!PrintDlgW(&pd)||!pd.hDC){if(pd.hDevMode)GlobalFree(pd.hDevMode);if(pd.hDevNames)GlobalFree(pd.hDevNames);return;}
    int first=(pd.Flags&PD_PAGENUMS)?pd.nFromPage-1:0,last=(pd.Flags&PD_PAGENUMS)?pd.nToPage-1:int(g_app.pages.size())-1;
    bool ok=first>=0&&last>=first&&last<int(g_app.pages.size());
    DOCINFOW di{};di.cbSize=sizeof(di);di.lpszDocName=g_app.currentFile.c_str();
    bool started=ok&&StartDocW(pd.hDC,&di)>0;ok=started;
    for(int i=first;ok&&i<=last;i++){
      ok=StartPage(pd.hDC)>0;if(!ok)break;
      auto fitted=reader::FitRect(EffectiveWidthPt(g_app.pages[i]),EffectiveHeightPt(g_app.pages[i]),GetDeviceCaps(pd.hDC,HORZRES),GetDeviceCaps(pd.hDC,VERTRES));
      auto size=reader::BitmapSize(std::max(1,int(EffectiveWidthPt(g_app.pages[i])*2)),std::max(1,int(EffectiveHeightPt(g_app.pages[i])*2)));
      {std::lock_guard<std::mutex> l(g_app.pdfMutex);auto page=g_app.pdf.LoadPage(g_app.doc,i);auto bmp=page?g_app.pdf.BitmapCreate(size.w,size.h,0):nullptr;
       ok=bmp!=nullptr;
       if(bmp){g_app.pdf.BitmapFillRect(bmp,0,0,size.w,size.h,0xFFFFFFFF);g_app.pdf.RenderPageBitmap(bmp,page,0,0,size.w,size.h,g_app.rotation,FPDF_ANNOT);
         auto buffer=g_app.pdf.BitmapGetBuffer(bmp);BITMAPINFO bmi{};bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bmi.bmiHeader.biWidth=size.w;bmi.bmiHeader.biHeight=-size.h;bmi.bmiHeader.biPlanes=1;bmi.bmiHeader.biBitCount=32;
         SetStretchBltMode(pd.hDC,HALFTONE);int lines=buffer?StretchDIBits(pd.hDC,fitted.x,fitted.y,fitted.w,fitted.h,0,0,size.w,size.h,buffer,&bmi,DIB_RGB_COLORS,SRCCOPY):GDI_ERROR;ok=lines!=GDI_ERROR&&lines!=0;g_app.pdf.BitmapDestroy(bmp);
       }if(page)g_app.pdf.ClosePage(page);}
      if(ok)ok=EndPage(pd.hDC)>0;
    }
    if(started){if(ok)ok=EndDoc(pd.hDC)>0;else AbortDoc(pd.hDC);}
    DeleteDC(pd.hDC);if(pd.hDevMode)GlobalFree(pd.hDevMode);if(pd.hDevNames)GlobalFree(pd.hDevNames);
    ShowNotice(ok?L"Dokumen dikirim ke printer.":L"Cetak gagal. Periksa printer dan coba lagi.");
}''')
# Save/restore per-tab tool and search state.
rep('    t.rotation = g_app.rotation;','    t.rotation = g_app.rotation;\n    t.tool=g_app.tool;\n    wchar_t query[512]{};GetWindowTextW(g_app.hwndEditSearch,query,512);t.query=query;\n    t.matchCase=SendMessageW(g_app.hwndChkMatchCase,BM_GETCHECK,0,0)==BST_CHECKED;\n    t.wholeWord=SendMessageW(g_app.hwndChkWholeWord,BM_GETCHECK,0,0)==BST_CHECKED;\n    t.results=g_app.searchResults;t.activeMatch=g_app.activeMatch;')
rep('static void LoadTabState(int idx) {\n    if','static void LoadTabState(int idx) {\n    CancelDocumentJobs();\n    if')
rep('    g_app.rotation = t.rotation;','    g_app.rotation = t.rotation;\n    g_app.tool=t.tool;\n    g_app.suppressSearch=true;SetWindowTextW(g_app.hwndEditSearch,t.query.c_str());g_app.suppressSearch=false;\n    SendMessageW(g_app.hwndChkMatchCase,BM_SETCHECK,t.matchCase?BST_CHECKED:BST_UNCHECKED,0);\n    SendMessageW(g_app.hwndChkWholeWord,BM_SETCHECK,t.wholeWord?BST_CHECKED:BST_UNCHECKED,0);')
# replace both outline populate loops with centralized tree refresh.
old='''    if (g_app.hwndListOutline) {
        SendMessageW(g_app.hwndListOutline, LB_RESETCONTENT, 0, 0);
        for (const auto& item : g_app.outlineItems) {
            SendMessageW(g_app.hwndListOutline, LB_ADDSTRING, 0, (LPARAM)item.title.c_str());
        }
    }'''
rep(old,'    RefreshOutline();')
rep('    RecalcLayout();\n    UpdatePageIndicator();\n    const wchar_t* fname', '    g_app.searchResults=t.results;g_app.activeMatch=t.activeMatch;RefreshSearchList();\n    LayoutShell(g_app.hwndMain);\n    RecalcLayout();\n    UpdatePageIndicator();\n    const wchar_t* fname')
block('static void CloseCurrentTab() {','struct PasswordDialogState {',r'''static void CancelDocumentJobs() {
    ++g_app.searchGen;++g_app.docEpoch;KillTimer(g_app.hwndMain,1);
    g_app.renderWorker.Cancel();g_app.searchWorker.Cancel();
    g_app.renderWorker.Drain();g_app.searchWorker.Drain();
    {std::lock_guard<std::mutex> l(g_app.renderMutex);g_app.renderResults.clear();}
    g_app.searching=false;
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
    else{g_app.currentFile.clear();g_app.outlineItems.clear();g_app.textCache.clear();g_app.textCacheBuilt=false;g_app.scrollX=g_app.scrollY=0;SetWindowTextW(g_app.hwndMain,L"Fpdf");RefreshOutline();RefreshSearchList();UpdatePageIndicator();}
    LayoutShell(g_app.hwndMain);UpdateNewTabButtonPos(g_app.hwndMain);InvalidateRect(g_app.hwndView,nullptr,FALSE);
}
static void CloseCurrentTab(){CloseTab(g_app.activeTab);}''')
rep('static bool OpenPdfFile(const std::wstring& path) {','static bool OpenPdfFile(const std::wstring& inputPath) {\n    wchar_t absolute[32768]{};DWORD n=GetFullPathNameW(inputPath.c_str(),32768,absolute,nullptr);\n    std::wstring path=n&&n<32768?absolute:inputPath;\n    CancelDocumentJobs();')
# Lock opens, metadata and outline against render worker; Cancel drains before any pointer changes.
rep('    FPDF_DOCUMENT newDoc = g_app.pdf.LoadDocument(utf8.c_str(), nullptr);','    FPDF_DOCUMENT newDoc;{std::lock_guard<std::mutex> l(g_app.pdfMutex);newDoc=g_app.pdf.LoadDocument(utf8.c_str(),nullptr);}')
rep('    g_app.rotation = 0;\n    g_app.selPage', '    g_app.rotation = 0;\n    g_app.tool=reader::Tool::Text;\n    g_app.suppressSearch=true;SetWindowTextW(g_app.hwndEditSearch,L"");g_app.suppressSearch=false;\n    g_app.selPage')
rep('    g_app.activeTab = newIdx;','    g_app.activeTab = newIdx;\n    g_app.tabs[newIdx].filePath=path;g_app.tabs[newIdx].doc=newDoc;')
rep('    UpdateNewTabButtonPos(g_app.hwndMain);\n\n    InvalidateRect(g_app.hwndView, nullptr, FALSE);\n    return true;', '    UpdateNewTabButtonPos(g_app.hwndMain);\n    LayoutShell(g_app.hwndMain);\n    ApplyTheme();\n    InvalidateRect(g_app.hwndView, nullptr, FALSE);\n    return true;')
# Safe managed search with immutable document/page snapshots and generation-checked completion.
block('static void StartBackgroundSearch() {','static void ShowSearchBar(bool show)',r'''static void StartBackgroundSearch() {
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
}''')
block('static void ShowSearchBar(bool show) {','static void ToggleDarkMode()',r'''static void ShowSearchBar(bool show) {
    if(show&&!g_app.doc)return;
    if(show&&!g_app.searchVisible)g_app.previousOutline=g_app.outlineVisible;
    g_app.searchVisible=show;
    if(show){g_app.outlineVisible=false;LayoutShell(g_app.hwndMain);SetFocus(g_app.hwndEditSearch);SendMessageW(g_app.hwndEditSearch,EM_SETSEL,0,-1);StartBackgroundSearch();}
    else{++g_app.searchGen;KillTimer(g_app.hwndMain,1);g_app.searchWorker.Cancel();g_app.searching=false;g_app.searchResults.clear();g_app.activeMatch=-1;g_app.outlineVisible=g_app.previousOutline;LayoutShell(g_app.hwndMain);InvalidateRect(g_app.hwndView,nullptr,FALSE);SetFocus(g_app.hwndView);}
}''')
block('static void ToggleDarkMode() {','static LRESULT CALLBACK ViewWndProc',r'''static void ToggleDarkMode() {
    g_app.themePreference=g_app.darkMode?1:2;ApplyTheme();
}''')
# Render canvas colors, bounded scaled blit and page shadow/placeholder.
rep('RGB(24, 24, 24) : RGB(82, 86, 89)','RGB(21,23,27) : RGB(232,236,241)')
rep('        HDC memDC = CreateCompatibleDC(hdc);','        if(viewW<=0||viewH<=0){EndPaint(hwnd,&ps);return 0;}\n        HDC memDC = CreateCompatibleDC(hdc);')
rep('                if (p.hBitmap) {\n                    HDC pageDC', '''                RECT shadow{drawX+2,drawY+3,drawX+p.widthPx+2,drawY+p.heightPx+3};
                HBRUSH shade=CreateSolidBrush(g_app.darkMode?RGB(10,12,15):RGB(204,211,220));FillRect(memDC,&shadow,shade);DeleteObject(shade);
                RECT paper{drawX,drawY,drawX+p.widthPx,drawY+p.heightPx};FillRect(memDC,&paper,(HBRUSH)GetStockObject(WHITE_BRUSH));
                if (p.hBitmap) {
                    HDC pageDC''')
rep('                    BitBlt(memDC, drawX, drawY, p.widthPx, p.heightPx, pageDC, 0, 0, SRCCOPY);','                    BITMAP bm{};GetObjectW(p.hBitmap,sizeof(bm),&bm);SetStretchBltMode(memDC,HALFTONE);\n                    StretchBlt(memDC,drawX,drawY,p.widthPx,p.heightPx,pageDC,0,0,bm.bmWidth,bm.bmHeight,SRCCOPY);')
rep('g_app.darkMode ? RGB(180, 180, 180) : RGB(230, 230, 230)','g_app.darkMode ? RGB(180,185,195) : RGB(95,106,124)')
rep('            DrawTextW(memDC, L"Buka file PDF (Ctrl+O) atau seret file ke jendela ini", -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);','''            RECT title=rc;title.top=std::max(Dip(20),(viewH-Dip(190))/2);title.bottom=title.top+Dip(48);
            SelectObject(memDC,g_app.hTitle);SetTextColor(memDC,g_app.darkMode?RGB(236,239,244):RGB(32,36,44));
            DrawTextW(memDC,L"Ruang untuk membaca.",-1,&title,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
            SelectObject(memDC,g_app.hFont);SetTextColor(memDC,g_app.darkMode?RGB(170,178,192):RGB(101,112,130));
            title.top+=Dip(56);title.bottom=title.top+Dip(28);
            DrawTextW(memDC,L"Buka PDF Anda dan lanjutkan dari halaman terakhir.",-1,&title,DT_CENTER|DT_SINGLELINE);
            title.top+=Dip(112);title.bottom=title.top+Dip(24);
            DrawTextW(memDC,L"Ctrl+O untuk membuka · atau seret PDF ke sini",-1,&title,DT_CENTER|DT_SINGLELINE);''')
rep('        if (g_app.areaZoomMode', '        if (g_app.areaZoomMode') if '        if (g_app.areaZoomMode' in s else None
rep('        if ((g_app.tool == reader::Tool::Area) || (GetKeyState(VK_SHIFT) & 0x8000)) {','        auto gesture=reader::ResolveTool(g_app.tool,(GetKeyState(VK_SHIFT)&0x8000)!=0,(GetKeyState(VK_SPACE)&0x8000)!=0);\n        if(gesture==reader::Tool::Area) {')
rep('        } else if ((g_app.tool == reader::Tool::Hand) || (GetKeyState(VK_SPACE) & 0x8000)) {','        } else if(gesture==reader::Tool::Hand) {')
rep('if (wasClick && !g_app.selText.empty())','if (wasClick && g_app.doc)')
rep('            } else if (cmd == 7002 && g_app.selPage >= 0) {','            } else if (cmd == 7002) {\n                if(g_app.selPage<0)g_app.selPage=GetCurrentPageIndex();')
# Area zoom use anchor preserving SetZoom rather than multiplying global document offsets.
a=s.index('                double docCenterX =');b=s.index('                UpdatePageIndicator();',a)
s=s[:a]+'''                POINT anchor{centerX,centerY};SetZoom(g_app.zoom*scaleFactor,&anchor);
                g_app.scrollX+=centerX-viewW/2;g_app.scrollY+=centerY-viewH/2;RecalcLayout();
'''+s[b:]
rep('    case WM_SETCURSOR: {','    case WM_CAPTURECHANGED:\n        g_app.isPanning=g_app.isSelectingArea=g_app.isSelectingText=false;InvalidateRect(hwnd,nullptr,FALSE);return 0;\n    case WM_SETCURSOR: {')
# Forward helper implementations live after view proc, before main proc.
at=s.index('static void UpdateNewTabButtonPos(HWND hwnd) {')
s=s[:at]+'#include "ui_shell.h"\n\n'+s[at:]
block('static void UpdateNewTabButtonPos(HWND hwnd) {','static LRESULT CALLBACK MainWndProc',r'''static void UpdateNewTabButtonPos(HWND hwnd) {
    if(!hwnd||!g_app.hwndTab)return;
    RECT rc{};GetClientRect(hwnd,&rc);int count=TabCtrl_GetItemCount(g_app.hwndTab);
    RECT item{};int x=Dip(110);if(count&&TabCtrl_GetItemRect(g_app.hwndTab,count-1,&item))x=Dip(110)+item.right+Dip(5);
    x=std::min(x,int(rc.right)-Dip(184));MoveWindow(GetDlgItem(hwnd,ID_BTN_NEW_TAB),x,Dip(5),Dip(32),Dip(32),TRUE);
}''')
# Rewrite WM_CREATE controls creation.
a=s.index('    case WM_CREATE: {',s.index('static LRESULT CALLBACK MainWndProc'));b=s.index('    case WM_DRAWITEM:',a)
s=s[:a]+'''    case WM_CREATE: {
        g_app.hwndMain=hwnd;CreateShellControls(hwnd);LoadRecentFiles();
        WNDCLASSW vc{};vc.lpfnWndProc=ViewWndProc;vc.hInstance=GetModuleHandleW(nullptr);vc.hCursor=LoadCursor(nullptr,IDC_ARROW);vc.lpszClassName=L"FpdfViewClass";RegisterClassW(&vc);
        g_app.hwndView=CreateWindowExW(0,L"FpdfViewClass",nullptr,WS_CHILD|WS_VISIBLE|WS_VSCROLL|WS_HSCROLL,0,100,800,500,hwnd,nullptr,GetModuleHandleW(nullptr),nullptr);
        g_app.hwndEmptyOpen=CreateWindowW(L"BUTTON",L"Buka PDF",WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,0,0,140,40,hwnd,(HMENU)ID_EMPTY_OPEN,nullptr,nullptr);
        g_app.hwndEmptyRecent=CreateWindowW(L"BUTTON",L"File terbaru",WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,0,0,140,40,hwnd,(HMENU)ID_EMPTY_RECENT,nullptr,nullptr);
        ApplyTheme();LayoutShell(hwnd);DragAcceptFiles(hwnd,TRUE);return 0;
    }

'''+s[b:]
a=s.index('    case WM_DRAWITEM:',s.index('static LRESULT CALLBACK MainWndProc'));b=s.index('    case WM_NOTIFY:',a)
s=s[:a]+'''    case WM_DRAWITEM: return DrawShellItem((DRAWITEMSTRUCT*)lParam);
    case WM_PAINT: PaintShell(hwnd);return 0;
    case WM_ERASEBKGND:return 1;
    case WM_CTLCOLOREDIT:case WM_CTLCOLORSTATIC:case WM_CTLCOLORLISTBOX:case WM_CTLCOLORBTN:{
        HDC dc=(HDC)wParam;SetTextColor(dc,TextColor());SetBkColor(dc,SurfaceColor());return (LRESULT)g_app.surfaceBrush;
    }
    case WM_SETTINGCHANGE:if(!g_app.themePreference)ApplyTheme();return 0;
    case WM_DPICHANGED:{g_app.dpi=HIWORD(wParam);auto* rect=(RECT*)lParam;SetWindowPos(hwnd,nullptr,rect->left,rect->top,rect->right-rect->left,rect->bottom-rect->top,SWP_NOZORDER|SWP_NOACTIVATE);RecreateFonts();ApplyTheme();LayoutShell(hwnd);return 0;}
    case WM_TIMER:
        if(wParam==1){KillTimer(hwnd,1);StartBackgroundSearch();}
        if(wParam==2){KillTimer(hwnd,2);g_app.notice.clear();InvalidateRect(hwnd,nullptr,FALSE);}
        return 0;
    case WM_APP_RENDER_DONE:{
      std::deque<std::unique_ptr<AppState::RenderResult>> ready;{std::lock_guard<std::mutex> l(g_app.renderMutex);ready.swap(g_app.renderResults);}
      for(auto& r:ready){if(r->epoch!=g_app.docEpoch.load()||r->page>=int(g_app.pages.size()))continue;auto& p=g_app.pages[r->page];
        if(p.renderToken!=r->token)continue;p.renderToken=0;
        if(r->virtualW!=p.widthPx||r->virtualH!=p.heightPx||r->rotation!=g_app.rotation||r->invert!=g_app.invertPages)continue;
        if(r->bitmap){FreePageBitmap(p);p.hBitmap=r->bitmap;r->bitmap=nullptr;p.cachedW=p.widthPx;p.cachedH=p.heightPx;p.cachedDark=r->invert;EnforceCacheBudget(r->page);}
        else ShowNotice(L"Halaman gagal dirender. Coba perkecil zoom.");
      }InvalidateRect(g_app.hwndView,nullptr,FALSE);return 0;
    }

'''+s[b:]
# Main notifications outline and tooltips.
rep('        if (nm->idFrom == ID_TAB_DOCS && nm->code == TCN_SELCHANGE)', '''        if(nm->idFrom==ID_LIST_OUTLINE && nm->code==TVN_SELCHANGEDW){auto* tv=(NMTREEVIEWW*)lParam;if(tv->itemNew.lParam>=0 && tv->itemNew.lParam<(LPARAM)g_app.outlineItems.size())JumpToPage(g_app.outlineItems[tv->itemNew.lParam].pageIndex);return 0;}
        if (nm->idFrom == ID_TAB_DOCS && nm->code == TCN_SELCHANGE)''')
rep('        mmi->ptMinTrackSize.x = 520;\n        mmi->ptMinTrackSize.y = 360;','        mmi->ptMinTrackSize.x = Dip(640);\n        mmi->ptMinTrackSize.y = Dip(420);')
rep('pt.y < 34','pt.y < Dip(42)')
a=s.index('    case WM_SIZE: {',s.index('static LRESULT CALLBACK MainWndProc'));b=s.index('    case WM_APP_SEARCH_DONE:',a)
s=s[:a]+'''    case WM_SIZE:LayoutShell(hwnd);return 0;

'''+s[b:]
rep('        if (gen != g_app.searchGen.load()) return 0;','        if (gen != g_app.searchGen.load()) return 0;\n        g_app.searching=false;')
a=s.index('        SendMessageW(g_app.hwndListSearch, LB_RESETCONTENT',s.index('    case WM_APP_SEARCH_DONE:'));b=s.index('        if (g_app.searchResults.empty())',a)
s=s[:a]+'        RefreshSearchList();\n'+s[b:]
rep('            SetWindowTextW(g_app.hwndLblSearchCount, L"0 dari 0");\n            InvalidateRect(g_app.hwndView', '            SetWindowTextW(g_app.hwndLblSearchCount, lParam?L"Tidak ditemukan":L"Tidak ada teks yang dapat dicari.");\n            InvalidateRect(g_app.hwndView')
rep('        if (id == ID_EDIT_SEARCH && code == EN_CHANGE) {\n            StartBackgroundSearch();','        if (id == ID_EDIT_SEARCH && code == EN_CHANGE) {\n            if(g_app.suppressSearch)return 0;\n            ++g_app.searchGen;g_app.searchWorker.Cancel();g_app.searchResults.clear();g_app.activeMatch=-1;RefreshSearchList();\n            SetWindowTextW(g_app.hwndLblSearchCount,L"Mencari…");SetTimer(hwnd,1,200,nullptr);InvalidateRect(g_app.hwndView,nullptr,FALSE);')
rep('        case ID_BTN_NEW_TAB:\n        case ID_BTN_OPEN:', '''        case ID_EMPTY_OPEN:
        case ID_BTN_NEW_TAB:
        case ID_BTN_OPEN:''')
rep('        case ID_BTN_HAND_CURSOR:\n            (g_app.tool == reader::Tool::Hand) = !(g_app.tool == reader::Tool::Hand);\n            InvalidateRect(g_app.hwndBtnHand, nullptr, FALSE);\n            break;\n        case ID_BTN_AREA_ZOOM:\n            (g_app.tool == reader::Tool::Area) = !(g_app.tool == reader::Tool::Area);\n            SetWindowTextW(g_app.hwndBtnAreaZoom, (g_app.tool == reader::Tool::Area) ? L"[Area Zoom]" : L"Area Zoom");\n            break;', '''        case ID_BTN_TEXT:SetReaderTool(reader::Tool::Text);break;
        case ID_BTN_HAND_CURSOR:SetReaderTool(reader::Tool::Hand);break;
        case ID_BTN_AREA_ZOOM:SetReaderTool(reader::Tool::Area);break;
        case ID_BTN_SEARCH:ShowSearchBar(true);break;
        case ID_BTN_FIT_MENU:ShowFitMenu(hwnd);break;
        case ID_BTN_MORE:ShowMoreMenu(hwnd);break;
        case ID_PANEL_CLOSE:if(g_app.searchVisible)ShowSearchBar(false);else{g_app.outlineVisible=false;LayoutShell(hwnd);}break;
        case ID_THEME_SYSTEM:case ID_THEME_LIGHT:case ID_THEME_DARK:g_app.themePreference=id-ID_THEME_SYSTEM;ApplyTheme();break;
        case ID_INVERT:g_app.invertPages=!g_app.invertPages;FreeAllBitmaps();ApplyTheme();InvalidateRect(g_app.hwndView,nullptr,FALSE);break;
        case ID_HELP:MessageBoxW(hwnd,L"Ctrl+O  Buka PDF\\nCtrl+W  Tutup tab\\nCtrl+F  Cari dalam dokumen\\nCtrl+C / Ctrl+A  Salin / pilih semua di halaman\\nCtrl+P  Cetak\\nCtrl+0 / Ctrl+1  Sesuaikan halaman / 100%\\nCtrl++ / Ctrl+-  Perbesar / perkecil\\nCtrl+roda  Zoom pada kursor\\nSpace+seret  Geser sementara\\nShift+seret  Perbesar area\\nCtrl+D  Tema terang / gelap\\nF11  Layar penuh\\nEscape  Batalkan interaksi terdekat",L"Pintasan keyboard",MB_OK);break;''')
a=s.index('        case ID_BTN_OUTLINE:',s.index('static LRESULT CALLBACK MainWndProc'));b=s.index('        case ID_BTN_FULLSCREEN:',a)
s=s[:a]+'''        case ID_BTN_OUTLINE:
            if(g_app.searchVisible)ShowSearchBar(false);
            g_app.outlineVisible=!g_app.outlineVisible;LayoutShell(hwnd);break;
'''+s[b:]
rep('        case ID_BTN_RECENT: {','        case ID_EMPTY_RECENT:\n        case ID_BTN_RECENT: {')
# Remove obsolete outline listbox command handler.
a=s.index('        case ID_LIST_OUTLINE:',s.index('    case WM_COMMAND:',s.index('static LRESULT CALLBACK MainWndProc')));b=s.index('        case ID_BTN_SEARCH_NEXT:',a);s=s[:a]+s[b:]
a=s.index('    case WM_DESTROY:',s.index('static LRESULT CALLBACK MainWndProc'));b=s.index('    }\n    return DefWindowProcW',a)
s=s[:a]+'''    case WM_DESTROY:
        CancelDocumentJobs();SaveCurrentTabState();
        g_app.renderWorker.Shutdown();g_app.searchWorker.Shutdown();
        for(auto& t:g_app.tabs){SaveFileState(t.filePath,t.scrollY,t.zoom);for(auto& p:t.pages)FreePageBitmap(p);if(t.doc)g_app.pdf.CloseDocument(t.doc);}
        g_app.doc=nullptr;g_app.pdf.Unload();
        if(g_app.hFont)DeleteObject(g_app.hFont);if(g_app.hBold)DeleteObject(g_app.hBold);if(g_app.hIcons)DeleteObject(g_app.hIcons);if(g_app.hTitle)DeleteObject(g_app.hTitle);
        if(g_app.surfaceBrush)DeleteObject(g_app.surfaceBrush);if(g_app.fieldBrush)DeleteObject(g_app.fieldBrush);
        PostQuitMessage(0);return 0;
'''+s[b:]
rep('    SetProcessDPIAware();','    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);\n    INITCOMMONCONTROLSEX ic{sizeof(ic),ICC_TAB_CLASSES|ICC_TREEVIEW_CLASSES|ICC_STANDARD_CLASSES};InitCommonControlsEx(&ic);\n    g_app.dpi=GetDpiForSystem();')
rep('    if (!g_app.pdf.Load(L"pdfium.dll")) {','    wchar_t exePath[32768]{};GetModuleFileNameW(nullptr,exePath,32768);std::wstring dllPath=exePath;dllPath=dllPath.substr(0,dllPath.find_last_of(L"\\\\")+1)+L"pdfium.dll";\n    if (!g_app.pdf.Load(dllPath.c_str())) {')
rep('std::min(1180, std::max(520, workW - 40))','std::min(Dip(1380), std::max(Dip(640), workW - 40))')
rep('std::min(780, std::max(360, workH - 40))','std::min(Dip(900), std::max(Dip(420), workH - 40))')
rep('                if (p >= 1) JumpToPage(p - 1);','                if(p>=1&&p<=int(g_app.pages.size()))JumpToPage(p-1);else{MessageBeep(MB_ICONWARNING);ShowNotice(L"Nomor halaman di luar rentang dokumen.");SetFocus(g_app.hwndView);UpdatePageIndicator();}')
a=s.index('            if (msg.wParam == VK_ESCAPE && g_app.searchVisible)');b=s.index('            if (GetKeyState(VK_CONTROL)',a)
s=s[:a]+'''            if(msg.wParam==VK_ESCAPE){
                if(g_app.isPanning||g_app.isSelectingArea||g_app.isSelectingText){g_app.isPanning=g_app.isSelectingArea=g_app.isSelectingText=false;ReleaseCapture();InvalidateRect(g_app.hwndView,nullptr,FALSE);continue;}
                if(g_app.searchVisible){ShowSearchBar(false);continue;}
                if(g_app.fullscreen){ToggleFullscreen();continue;}
            }
'''+s[b:]
# Keep shortcut edits intact and allow standard Tab navigation via dialog manager.
rep('        TranslateMessage(&msg);','        if(IsDialogMessageW(g_app.hwndMain,&msg))continue;\n        TranslateMessage(&msg);')
p.write_text(s,encoding='utf-8')
print('main.cpp updated',len(s.splitlines()),'lines')
