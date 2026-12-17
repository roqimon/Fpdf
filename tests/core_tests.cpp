#include "reader_core.h"
#include "pdf_worker.h"
#include <iostream>
#include <atomic>
#include <stdexcept>
#define CHECK(x) do { if(!(x)) throw std::runtime_error(#x); ++checks; } while(0)
int main() {
  int checks=0;
  try {
    CHECK(reader::ResolveTool(reader::Tool::Text,true,true)==reader::Tool::Area);
    CHECK(reader::ResolveTool(reader::Tool::Area,false,true)==reader::Tool::Hand);
    CHECK(reader::ResolveTool(reader::Tool::Text,false,false)==reader::Tool::Text);
    for(int width: {640,899,900,1199,1200,1600}) {
      auto l=reader::ShellLayout(width,720,true);
      CHECK(l.top==100 && l.status==28);
      CHECK(l.canvasX + l.canvasW <= width);
      CHECK(l.canvasW >= 300);
      CHECK(l.overlay == (width<900));
    }
    auto fit=reader::FitRect(612,792,2400,1800);
    CHECK(fit.w==1390 && fit.h==1800 && fit.x==505 && fit.y==0);
    for(int r=0;r<4;r++) {
      auto p=reader::Rotate(.2,.7,r);
      auto back=reader::Unrotate(p.x,p.y,r);
      CHECK(std::abs(back.x-.2)<1e-8 && std::abs(back.y-.7)<1e-8);
    }
    CHECK(reader::BitmapSize(100000,100000).bytes <= 32*1024*1024);
    CHECK(reader::BitmapSize(0,20).bytes==0);
    CHECK(reader::FindMatches(L"Ruang ruang ruangan",L"ruang",false,true).size()==2);
    CHECK(reader::FindMatches(L"Ruang ruang ruangan",L"ruang",true,true).size()==1);
    CHECK(reader::FindMatches(L"abc",L"",false,false).empty());
    CHECK(reader::NextTabAfterClose(4,2,0)==1);
    CHECK(reader::NextTabAfterClose(4,2,2)==2);
    CHECK(reader::NextTabAfterClose(1,0,0)==-1);
    auto legacy=reader::ParsePosition(L"1234,1.2500");CHECK(legacy.valid&&legacy.legacy&&legacy.offset==1234&&legacy.zoom==1.25);
    auto modern=reader::ParsePosition(L"v2,4,0.45,1.5,2,3,1");CHECK(modern.valid&&!modern.legacy&&modern.page==4&&modern.rotation==3&&modern.tool==1);
    CHECK(!reader::ParsePosition(L"v2,-3,NaN,9,5,8,2").valid);
    std::atomic<int> total{0};
    { PdfWorker worker; for(int i=0;i<40;i++) worker.Submit([&]{++total;}); worker.Drain(); CHECK(total==40); worker.Shutdown(); worker.Submit([&]{++total;}); }
    CHECK(total==40);
    { PdfWorker worker; std::atomic<bool> gate{false},started{false}; worker.Submit([&]{started=true;while(!gate) std::this_thread::yield();}); while(!started) std::this_thread::yield(); for(int i=0;i<20;i++)worker.Submit([&]{++total;}); worker.Cancel(); gate=true; worker.Drain(); CHECK(total==40); }
    std::cout<<checks<<" checks passed\n";
  } catch(const std::exception& e) { std::cerr<<"FAIL: "<<e.what()<<"\n";return 1; }
}
