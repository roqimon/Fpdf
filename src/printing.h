#pragma once
// Native print pipeline shared by the dialog command and virtual-printer tests.
static bool PrintPagesToDC(HDC dc,int first,int last,const wchar_t* output=nullptr){
    if(!dc||!g_app.doc||first<0||last<first||last>=int(g_app.pages.size()))return false;
    DOCINFOW di{};di.cbSize=sizeof(di);di.lpszDocName=g_app.currentFile.c_str();di.lpszOutput=output;
    if(StartDocW(dc,&di)<=0)return false;
    bool ok=true;
    for(int i=first;ok&&i<=last;i++){
      ok=StartPage(dc)>0;if(!ok)break;
      auto fitted=reader::FitRect(EffectiveWidthPt(g_app.pages[i]),EffectiveHeightPt(g_app.pages[i]),GetDeviceCaps(dc,HORZRES),GetDeviceCaps(dc,VERTRES));
      auto size=reader::BitmapSize(std::max(1,int(EffectiveWidthPt(g_app.pages[i])*2)),std::max(1,int(EffectiveHeightPt(g_app.pages[i])*2)));
      {std::lock_guard<std::mutex> l(g_app.pdfMutex);auto page=g_app.pdf.LoadPage(g_app.doc,i);auto bmp=page?g_app.pdf.BitmapCreate(size.w,size.h,0):nullptr;
       ok=bmp!=nullptr;
       if(bmp){g_app.pdf.BitmapFillRect(bmp,0,0,size.w,size.h,0xFFFFFFFF);g_app.pdf.RenderPageBitmap(bmp,page,0,0,size.w,size.h,g_app.rotation,FPDF_ANNOT);
         auto buffer=g_app.pdf.BitmapGetBuffer(bmp);BITMAPINFO bmi{};bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bmi.bmiHeader.biWidth=size.w;bmi.bmiHeader.biHeight=-size.h;bmi.bmiHeader.biPlanes=1;bmi.bmiHeader.biBitCount=32;
         SetStretchBltMode(dc,HALFTONE);int lines=buffer?StretchDIBits(dc,fitted.x,fitted.y,fitted.w,fitted.h,0,0,size.w,size.h,buffer,&bmi,DIB_RGB_COLORS,SRCCOPY):GDI_ERROR;ok=lines!=GDI_ERROR&&lines!=0;g_app.pdf.BitmapDestroy(bmp);
       }if(page)g_app.pdf.ClosePage(page);}
      if(ok)ok=EndPage(dc)>0;
    }
    if(ok){if(EndDoc(dc)<=0){AbortDoc(dc);ok=false;}}else AbortDoc(dc);
    return ok;
}
