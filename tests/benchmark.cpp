#define wWinMain FpdfUnusedEntry
#include "../src/main.cpp"
#include <chrono>
#include <iostream>
#include <psapi.h>
int main(int argc,char** argv){
    using Clock=std::chrono::steady_clock;auto start=Clock::now();
    SetEnvironmentVariableW(L"FPDF_STATE_PATH",L"benchmark-state.ini");DeleteFileW(GetIniPath().c_str());
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    INITCOMMONCONTROLSEX ic{sizeof(ic),ICC_TAB_CLASSES|ICC_TREEVIEW_CLASSES|ICC_STANDARD_CLASSES};InitCommonControlsEx(&ic);
    if(!g_app.pdf.Load(L"pdfium.dll"))return 1;
    WNDCLASSW wc{};wc.lpfnWndProc=MainWndProc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"FpdfMainClass";RegisterClassW(&wc);
    auto hwnd=CreateWindowW(wc.lpszClassName,L"Benchmark",WS_POPUP|WS_THICKFRAME,0,0,1280,800,nullptr,nullptr,wc.hInstance,nullptr);
    bool ok=hwnd!=nullptr;
    if(ok&&argc>1){std::string arg=argv[1];std::wstring path(arg.begin(),arg.end());ok=OpenPdfFile(path);if(ok){RenderPageToCache(0);g_app.renderWorker.Drain();MSG msg;while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){TranslateMessage(&msg);DispatchMessageW(&msg);}ok=!g_app.pages.empty()&&g_app.pages[0].hBitmap;}}
    auto ms=std::chrono::duration<double,std::milli>(Clock::now()-start).count();PROCESS_MEMORY_COUNTERS memory{};GetProcessMemoryInfo(GetCurrentProcess(),&memory,sizeof(memory));
    std::cout<<"{\"ok\":"<<(ok?"true":"false")<<",\"milliseconds\":"<<ms<<",\"workingSetBytes\":"<<memory.WorkingSetSize<<"}\n";
    if(hwnd)DestroyWindow(hwnd);return ok?0:1;
}
