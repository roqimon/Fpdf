#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cwctype>
#include <cwchar>
#include <string>
#include <vector>
namespace reader {
enum class Tool { Text, Hand, Area };
inline Tool ResolveTool(Tool active,bool shift,bool space) {return shift?Tool::Area:space?Tool::Hand:active;}
struct Layout {int top=100,status=28,side=260,canvasX=0,canvasW=0;bool overlay=false;};
inline Layout ShellLayout(int w,int /*h*/,bool panel) {Layout l;l.overlay=w<900;l.side=std::min(300,std::max(220,w/5));l.canvasX=panel&&!l.overlay?l.side:0;l.canvasW=w-l.canvasX;return l;}
struct Rect {int x,y,w,h;};
inline Rect FitRect(double w,double h,int targetW,int targetH) {if(w<=0||h<=0)return{};double s=std::min(targetW/w,targetH/h);int rw=int(w*s),rh=int(h*s);return{(targetW-rw)/2,(targetH-rh)/2,rw,rh};}
struct Point {double x,y;};
inline Point Rotate(double x,double y,int r) {switch(r%4){case 1:return{1-y,x};case 2:return{1-x,1-y};case 3:return{y,1-x};default:return{x,y};}}
inline Point Unrotate(double x,double y,int r) {return Rotate(x,y,(4-r)%4);}
struct Bitmap {int w=0,h=0;uint64_t bytes=0;};
inline Bitmap BitmapSize(int w,int h) {if(w<=0||h<=0)return{};double s=std::min(1.,std::sqrt(double(32*1024*1024)/(double(w)*h*4)));int rw=std::max(1,int(w*s)),rh=std::max(1,int(h*s));return{rw,rh,uint64_t(rw)*rh*4};}
inline std::vector<int> FindMatches(std::wstring text,std::wstring query,bool matchCase,bool wholeWord) {
  std::vector<int> out;if(query.empty())return out;
  if(!matchCase){for(auto& c:text)c=towlower(c);for(auto& c:query)c=towlower(c);}
  auto word=[](wchar_t c){return iswalnum(c)||c==L'_';};
  size_t pos=0;while((pos=text.find(query,pos))!=std::wstring::npos){if(!wholeWord||((!pos||!word(text[pos-1]))&&(pos+query.size()==text.size()||!word(text[pos+query.size()]))))out.push_back(int(pos));pos+=std::max<size_t>(1,query.size());}return out;
}
inline int NextTabAfterClose(int count,int active,int closed) {if(count<=1)return -1;if(closed<active)return active-1;if(closed==active)return std::min(active,count-2);return active;}
struct Position {bool valid=false,legacy=false;int offset=0,page=0,fit=0,rotation=0,tool=0;double anchor=0,zoom=1;};
inline Position ParsePosition(const std::wstring& value){
  Position p;
  if(value.rfind(L"v2,",0)==0){
    p.valid=std::swscanf(value.c_str(),L"v2,%d,%lf,%lf,%d,%d,%d",&p.page,&p.anchor,&p.zoom,&p.fit,&p.rotation,&p.tool)==6&&p.page>=0&&std::isfinite(p.anchor)&&p.anchor>=0&&p.anchor<=1&&std::isfinite(p.zoom)&&p.zoom>=.25&&p.zoom<=8&&p.fit>=0&&p.fit<=3&&p.rotation>=0&&p.rotation<=3&&p.tool>=0&&p.tool<=2;
  }else{p.legacy=true;p.valid=std::swscanf(value.c_str(),L"%d,%lf",&p.offset,&p.zoom)==2&&p.offset>=0&&std::isfinite(p.zoom)&&p.zoom>0;p.zoom=std::clamp(p.zoom,.25,8.);}
  return p;
}
}
