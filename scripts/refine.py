from pathlib import Path
p=Path('src/main.cpp');s=p.read_text(encoding='utf-8')
def rep(a,b):
 global s
 if a not in s:raise ValueError(a[:80])
 s=s.replace(a,b)
def block(a,b,new):
 global s
 start=s.index(a);end=s.index(b,start);s=s[:start]+new+'\n\n'+s[end:]
rep('    bool invertPages=false,previousOutline=false,suppressSearch=false,searching=false;','    bool invertPages=false,previousOutline=false,suppressSearch=false,searching=false;\n    reader::Position restoredPosition;')
block('static void SaveFileState(', 'static void AddRecentFile(',r'''static void SaveFileState(const std::wstring& path,int scrollY,double zoom) {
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
}''')
rep('    if (foundState) g_app.fitMode = FIT_NONE;','    if(foundState&&g_app.restoredPosition.legacy)g_app.fitMode=FIT_NONE;')
# Apply anchor only at the new document open stage.
rep('    RefreshOutline();\n\n    RecalcLayout();\n    UpdatePageIndicator();','''    RefreshOutline();
    LayoutShell(g_app.hwndMain);
    RecalcLayout();
    if(foundState&&!g_app.restoredPosition.legacy&&!g_app.pages.empty()){
      auto pos=g_app.restoredPosition;auto& page=g_app.pages[std::min(pos.page,int(g_app.pages.size())-1)];g_app.scrollY=int(page.topPx+pos.anchor*page.heightPx);RecalcLayout();
    }
    UpdatePageIndicator();''')
# Prevent stale/new gestures and canceled search state during tab loads.
rep('    g_app.doc = t.doc;','    g_app.isPanning=g_app.isSelectingText=g_app.isSelectingArea=false;if(GetCapture())ReleaseCapture();\n    g_app.doc = t.doc;')
rep('    InvalidateRect(g_app.hwndView, nullptr, FALSE);\n}\n\nstatic void UpdateNewTabButtonPos', '    InvalidateRect(g_app.hwndView, nullptr, FALSE);\n    if(g_app.searchVisible&&!t.query.empty()&&g_app.searchResults.empty())SetTimer(g_app.hwndMain,1,200,nullptr);\n}\n\nstatic void UpdateNewTabButtonPos')
rep('else{g_app.currentFile.clear();g_app.outlineItems.clear();','else{g_app.searchVisible=false;g_app.outlineVisible=false;g_app.currentFile.clear();g_app.outlineItems.clear();')
# Snapshot feedback is a transient status, only successful clipboard ownership transfer is success.
rep('    if (OpenClipboard(g_app.hwndMain)) {\n        EmptyClipboard();\n        SetClipboardData(CF_BITMAP, hBmp);\n        CloseClipboard();\n    } else {\n        DeleteObject(hBmp);\n    }', '''    bool copied=false;
    if(hBmp&&OpenClipboard(g_app.hwndMain)){EmptyClipboard();copied=SetClipboardData(CF_BITMAP,hBmp)!=nullptr;CloseClipboard();}
    if(!copied&&hBmp)DeleteObject(hBmp);''')
rep('    MessageBoxW(g_app.hwndMain, L"Snapshot halaman disalin ke Clipboard.", L"Fpdf", MB_ICONINFORMATION);','    ShowNotice(copied?L"Tampilan disalin sebagai gambar.":L"Clipboard tidak tersedia. Coba lagi.");')
# Error messages based only on available PDFium code.
rep('static bool OpenPdfFile(const std::wstring& inputPath) {',r'''static const wchar_t* PdfOpenError(unsigned long code) {
    switch(code){case 2:return L"File tidak dapat dibuka. Periksa lokasi dan izin akses.";case 3:return L"Format PDF tidak valid atau file rusak.";case 5:return L"Skema keamanan PDF ini tidak didukung.";case 6:return L"Struktur halaman PDF tidak dapat dibaca.";default:return L"PDF gagal dibuka. Penyebab tidak tersedia dari engine.";}
}
static bool OpenPdfFile(const std::wstring& inputPath) {''')
rep('    FPDF_DOCUMENT newDoc;{std::lock_guard<std::mutex> l(g_app.pdfMutex);newDoc=g_app.pdf.LoadDocument(utf8.c_str(),nullptr);}', '    unsigned long openError=0;FPDF_DOCUMENT newDoc;{std::lock_guard<std::mutex> l(g_app.pdfMutex);newDoc=g_app.pdf.LoadDocument(utf8.c_str(),nullptr);if(!newDoc&&g_app.pdf.GetLastError)openError=g_app.pdf.GetLastError();}')
rep('if (g_app.pdf.GetLastError && g_app.pdf.GetLastError() == FPDF_ERR_PASSWORD_CODE)','if(openError==FPDF_ERR_PASSWORD_CODE)')
rep('                newDoc = g_app.pdf.LoadDocument(utf8.c_str(), utf8Pass.c_str());','                {std::lock_guard<std::mutex> l(g_app.pdfMutex);newDoc=g_app.pdf.LoadDocument(utf8.c_str(),utf8Pass.c_str());if(!newDoc&&g_app.pdf.GetLastError)openError=g_app.pdf.GetLastError();}\n                SecureZeroMemory(utf8Pass.data(),utf8Pass.size());SecureZeroMemory(pass.data(),pass.size()*sizeof(wchar_t));')
rep('if (g_app.pdf.GetLastError() == FPDF_ERR_PASSWORD_CODE)','if(openError==FPDF_ERR_PASSWORD_CODE)')
rep('MessageBoxW(g_app.hwndMain, L"Gagal membuka file PDF.", L"Fpdf", MB_ICONERROR);','MessageBoxW(g_app.hwndMain,PdfOpenError(openError),L"Fpdf",MB_ICONERROR);')
rep('    SaveCurrentTabState();\n    g_app.doc = newDoc;','    CancelDocumentJobs();\n    SaveCurrentTabState();\n    g_app.doc = newDoc;')
rep('    int count = g_app.pdf.GetPageCount(g_app.doc);','    int count;{std::lock_guard<std::mutex> l(g_app.pdfMutex);count=g_app.pdf.GetPageCount(g_app.doc);}')
rep('        g_app.pdf.GetPageSizeByIndex(g_app.doc, i, &w, &h);','        {std::lock_guard<std::mutex> l(g_app.pdfMutex);g_app.pdf.GetPageSizeByIndex(g_app.doc,i,&w,&h);}\n        if(!std::isfinite(w)||w<=0)w=612;if(!std::isfinite(h)||h<=0)h=792;')
rep('        CollectOutline(g_app.pdf.BookmarkGetFirstChild(g_app.doc, nullptr), 0);','        std::lock_guard<std::mutex> l(g_app.pdfMutex);CollectOutline(g_app.pdf.BookmarkGetFirstChild(g_app.doc,nullptr),0);')
# Menu recent commands must route directly (native submenu returns command to WM_COMMAND).
rep('        switch (id) {\n        case ID_EMPTY_OPEN:', '        if(id>=5000&&id<5000+(int)g_app.recentFiles.size()){OpenPdfFile(g_app.recentFiles[id-5000]);return 0;}\n        switch (id) {\n        case ID_EMPTY_OPEN:')
rep('        case ID_BTN_COPY_TEXT:\n            CopyCurrentPageText();\n            break;', '''        case ID_BTN_COPY_TEXT:CopyCurrentPageText();break;
        case ID_SELECT_ALL:{
          if(!g_app.doc||g_app.pages.empty())break;
          int pageIndex=GetCurrentPageIndex(),count=0;
          {std::lock_guard<std::mutex> lock(g_app.pdfMutex);auto page=g_app.pdf.LoadPage(g_app.doc,pageIndex);auto tp=page&&g_app.pdf.TextLoadPage?g_app.pdf.TextLoadPage(page):nullptr;if(tp){count=g_app.pdf.TextCountChars(tp);g_app.pdf.TextClosePage(tp);}if(page)g_app.pdf.ClosePage(page);}
          if(count){g_app.selPage=pageIndex;g_app.selAnchorChar=0;g_app.selEndChar=count-1;UpdateTextSelection(pageIndex,0,count-1);InvalidateRect(g_app.hwndView,nullptr,FALSE);}else ShowNotice(L"Tidak ada teks yang dapat disalin pada halaman ini.");break;
        }''')
# Escape should not lose a drag before the button-up path consumes it.
rep('    case WM_LBUTTONUP: {\n        if (GetCapture() == hwnd) ReleaseCapture();','    case WM_LBUTTONUP: {')
rep('        return 0;\n    }\n    }\n    return DefWindowProcW(hwnd, msg, wParam, lParam);\n}\n\n#include "ui_shell.h"', '        if(GetCapture()==hwnd)ReleaseCapture();\n        return 0;\n    }\n    }\n    return DefWindowProcW(hwnd, msg, wParam, lParam);\n}\n\n#include "ui_shell.h"')
# Right-button release needs the panning flags before WM_CAPTURECHANGED clears them.
rep('    case WM_RBUTTONUP: {\n        if (GetCapture() == hwnd) ReleaseCapture();','    case WM_RBUTTONUP: {')
rep('        if (wasClick && g_app.doc) {','        if(GetCapture()==hwnd)ReleaseCapture();\n        if (wasClick && g_app.doc) {')
# Dark mode's menu/dialog support uses named public theme hooks where available.
# Keep IsDialogMessage restricted to the main loop, not the password modal's loop.
rep('            if(IsDialogMessageW(g_app.hwndMain,&msg))continue;\n        TranslateMessage(&msg);','            TranslateMessage(&msg);')
# UI hints are disabled without a doc; fullscreen gestures restore focus.
rep('                if (msg.wParam == \'C\' && !inEdit)', '                if (msg.wParam == \'C\' && !inEdit)')
p.write_text(s,encoding='utf-8')
print('Refinements applied')
