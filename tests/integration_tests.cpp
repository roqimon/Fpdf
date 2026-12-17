#define wWinMain FpdfUnusedEntry
#include "../src/main.cpp"
#include <iostream>
#include <fstream>
#include <chrono>
#include <stdexcept>
static int checks=0;
#define VERIFY(x) do {if(!(x))throw std::runtime_error(#x);++checks;}while(0)
static void Pump(){MSG msg;while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}}
static void WaitSearch(){for(int i=0;i<10000&&g_app.searching;i++){Pump();Sleep(1);}Pump();VERIFY(!g_app.searching);}
static void Search(const wchar_t* q){g_app.searchVisible=true;g_app.suppressSearch=true;SetWindowTextW(g_app.hwndEditSearch,q);g_app.suppressSearch=false;StartBackgroundSearch();WaitSearch();}
static int passwordStep=0;
static void CALLBACK PasswordTimer(HWND,UINT,UINT_PTR,DWORD){auto dialog=FindWindowW(L"FpdfPasswordDialog",nullptr);if(!dialog)return;if(passwordStep<0){SendMessageW(dialog,WM_COMMAND,IDCANCEL,0);return;}SetWindowTextW(GetDlgItem(dialog,1001),passwordStep++?L"fpdf-test":L"wrong");SendMessageW(dialog,WM_COMMAND,IDOK,0);}
int main(){
  try {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    SetEnvironmentVariableW(L"FPDF_STATE_PATH",L"integration-state.ini");
    DeleteFileW(L"integration-state.ini");
    INITCOMMONCONTROLSEX ic{sizeof(ic),ICC_TAB_CLASSES|ICC_TREEVIEW_CLASSES|ICC_STANDARD_CLASSES};InitCommonControlsEx(&ic);
    VERIFY(g_app.pdf.Load(L"pdfium.dll"));
    VERIFY(g_app.pdf.RenderStart && g_app.pdf.RenderContinue && g_app.pdf.RenderClose);
    WNDCLASSW wc{};wc.lpfnWndProc=MainWndProc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"FpdfMainClass";RegisterClassW(&wc);
    auto hwnd=CreateWindowW(wc.lpszClassName,L"Fpdf tests",WS_POPUP|WS_THICKFRAME,0,0,1380,900,nullptr,nullptr,wc.hInstance,nullptr);VERIFY(hwnd!=nullptr);
    VERIFY(OpenPdfFile(L"../tests/fixtures/panduan-desain.pdf"));VERIFY(g_app.pages.size()==24);VERIFY(g_app.outlineItems.size()==8);
    auto original=g_app.doc;VERIFY(OpenPdfFile(L"../tests/fixtures/./panduan-desain.pdf"));VERIFY(g_app.tabs.size()==1);VERIFY(g_app.doc==original);
    Search(L"Ruang");VERIFY(g_app.searchResults.size()==144);VERIFY(g_app.activeMatch==0);
    auto occurrence=g_app.searchResults[1];ScrollToMatch(1);VERIFY(g_app.activeMatch==1);VERIFY(SendMessageW(g_app.hwndListSearch,LB_GETCURSEL,0,0)==1);
    SetReaderTool(reader::Tool::Hand);JumpToPage(3);SetZoom(1.25);
    VERIFY(OpenPdfFile(L"../tests/fixtures/mixed.pdf"));VERIFY(g_app.pages.size()==4);VERIFY(g_app.tool==reader::Tool::Text);
    Search(L"campuran");VERIFY(g_app.searchResults.size()==4);
    SaveCurrentTabState();LoadTabState(0);VERIFY(g_app.doc==original);VERIFY(g_app.tool==reader::Tool::Hand);VERIFY(g_app.searchResults.size()==144);VERIFY(std::abs(g_app.zoom-1.25)<.01);
    VERIFY(OpenPdfFile(L"../tests/fixtures/no-outline.pdf"));VERIFY(g_app.outlineItems.empty());int active=g_app.activeTab;CloseTab(1);VERIFY(g_app.activeTab==active-1);VERIFY(g_app.currentFile.find(L"no-outline")!=std::wstring::npos);
    Search(L"ruang");auto querygen=g_app.searchGen.load();CloseCurrentTab();VERIFY(g_app.searchGen.load()>querygen);VERIFY(g_app.pages.size()==24);
    RenderPageToCache(0);g_app.renderWorker.Drain();Pump();VERIFY(g_app.pages[0].hBitmap!=nullptr);
    SetZoom(1);SetReaderTool(reader::Tool::Area);double beforeArea=g_app.zoom;
    SendMessageW(g_app.hwndView,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(100,100));
    SendMessageW(g_app.hwndView,WM_MOUSEMOVE,MK_LBUTTON,MAKELPARAM(350,350));
    SendMessageW(g_app.hwndView,WM_LBUTTONUP,0,MAKELPARAM(350,350));VERIFY(g_app.zoom>beforeArea);VERIFY(!g_app.isSelectingArea);
    for(int rotation=0;rotation<4;rotation++){g_app.rotation=rotation;FreeAllBitmaps();RecalcLayout();RenderPageToCache(0);g_app.renderWorker.Drain();Pump();VERIFY(g_app.pages[0].hBitmap!=nullptr);}
    SetZoom(8);RenderPageToCache(0);g_app.renderWorker.Drain();Pump();BITMAP bm{};GetObjectW(g_app.pages[0].hBitmap,sizeof(bm),&bm);VERIFY(uint64_t(bm.bmWidthBytes)*bm.bmHeight<=32*1024*1024);
    FreeAllBitmaps();auto realStart=g_app.pdf.RenderStart;g_app.pdf.RenderStart=[](FPDF_BITMAP,FPDF_PAGE,int,int,int,int,int,int,IFSDK_PAUSE*){return 3;};
    RenderPageToCache(0);g_app.renderWorker.Drain();Pump();VERIFY(g_app.pages[0].renderToken==0);VERIFY(g_app.pages[0].renderFailed);g_app.pdf.RenderStart=realStart;FreeAllBitmaps();
    for(int dpi:{96,120,144,192})for(int width:{640,900,1200,1600}){g_app.dpi=dpi;SetWindowPos(hwnd,nullptr,0,0,Dip(width),Dip(720),SWP_NOZORDER);LayoutShell(hwnd);RECT view{};GetWindowRect(g_app.hwndView,&view);VERIFY(view.right>view.left);VERIFY(IsWindowVisible(GetDlgItem(hwnd,ID_BTN_MORE))==false); // parent hidden; geometry remains testable
      RECT left{},right{};GetWindowRect(g_app.hwndLblZoom,&left);GetWindowRect(GetDlgItem(hwnd,ID_BTN_SEARCH),&right);VERIFY(left.right<=right.left);
    }
    for(int dpi:{96,120,144,192}){
      g_app.dpi=dpi;LayoutShell(hwnd);SetZoom(1.0);
      VERIFY(std::abs(g_app.zoom-1.0)<0.001);
      double z=g_app.zoom;
      SendMessageW(hwnd,WM_COMMAND,ID_BTN_ZOOM_OUT,0);
      VERIFY(g_app.zoom<z-0.05);
      z=g_app.zoom;
      SendMessageW(hwnd,WM_COMMAND,ID_BTN_ZOOM_IN,0);
      VERIFY(g_app.zoom>z+0.05);
      UpdatePageIndicator();UpdatePageIndicator();
      VERIFY(std::abs(g_app.zoom-z)>0.05);
      const auto& p=g_app.pages[0];
      int expected=(int)std::round(EffectiveWidthPt(p)*g_app.zoom*(dpi/72.0));
      VERIFY(std::abs(p.widthPx-expected)<=1);
    }
    g_app.dpi=96;CloseCurrentTab();VERIFY(g_app.tabs.empty());
    VERIFY(OpenPdfFile(L"../tests/fixtures/mixed.pdf"));auto previous=g_app.doc;passwordStep=-1;SetTimer(hwnd,88,20,PasswordTimer);VERIFY(!OpenPdfFile(L"../tests/fixtures/password.pdf"));KillTimer(hwnd,88);VERIFY(g_app.doc==previous);
    passwordStep=0;SetTimer(hwnd,88,20,PasswordTimer);VERIFY(OpenPdfFile(L"../tests/fixtures/password.pdf"));KillTimer(hwnd,88);VERIFY(passwordStep==2);VERIFY(g_app.pages.size()==24);CloseCurrentTab();CloseCurrentTab();
    VERIFY(OpenPdfFile(L"../tests/fixtures/mixed.pdf"));g_app.rotation=1;SetReaderTool(reader::Tool::Hand);g_app.fitMode=FIT_PAGE;RecalcLayout();JumpToPage(2);CloseCurrentTab();
    VERIFY(OpenPdfFile(L"../tests/fixtures/mixed.pdf"));VERIFY(g_app.rotation==1);VERIFY(g_app.tool==reader::Tool::Hand);VERIFY(g_app.fitMode==FIT_PAGE);VERIFY(GetCurrentPageIndex()==2);CloseCurrentTab();
    for(int i=0;i<50;i++){
      VERIFY(OpenPdfFile(i%2?L"../tests/fixtures/mixed.pdf":L"../tests/fixtures/panduan-desain.pdf"));
      g_app.searchVisible=true;g_app.suppressSearch=true;SetWindowTextW(g_app.hwndEditSearch,L"ruang");g_app.suppressSearch=false;StartBackgroundSearch();RenderPageToCache(0);CloseCurrentTab();Pump();VERIFY(g_app.tabs.empty());VERIFY(!g_app.doc);
    }
    VERIFY(OpenPdfFile(L"../tests/fixtures/scan.pdf"));Search(L"ruang");VERIFY(g_app.searchResults.empty());
    CopyCurrentPageText();VERIFY(g_app.notice.find(L"Tidak ada teks")!=std::wstring::npos);CloseCurrentTab();
    VERIFY(OpenPdfFile(L"../tests/fixtures/panduan-desain.pdf"));g_app.invertPages=true;g_app.rotation=0;
    HDC printer=CreateDCW(L"WINSPOOL",L"Microsoft Print to PDF",nullptr,nullptr);VERIFY(printer!=nullptr);VERIFY(!PrintPagesToDC(printer,-1,2));VERIFY(PrintPagesToDC(printer,1,2,L"integration-print.pdf"));DeleteDC(printer);
    g_app.rotation=1;printer=CreateDCW(L"WINSPOOL",L"Microsoft Print to PDF",nullptr,nullptr);VERIFY(PrintPagesToDC(printer,0,0,L"integration-print-rotated.pdf"));DeleteDC(printer);
    DestroyWindow(hwnd);std::cout<<checks<<" integration checks passed\n";
  }catch(const std::exception& e){std::cerr<<"FAIL after "<<checks<<": "<<e.what()<<"\n";if(g_app.hwndMain)DestroyWindow(g_app.hwndMain);return 1;}
}
