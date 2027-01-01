#include <random>
#include <cstdio>
#include <cassert>
#include "../../src/paint.h"
struct Panel {int shape[2+WCount*2]; HWND hwnd; Canvas c;};
struct {bool available=true;wstring title=L"Track title for sizing the widget",artist=L"Artist";} nowPlaying;
int desksCount=9;
int visibleDots(){return desksCount;}
#include "../../src/layout.h"
int main(){
 std::mt19937 rng(1234);
 int failures=0,n=0,overlaps=0,hits=0;
 float qmin=1000,minOther=1000,minClock=1000;
 for(int pad=0;pad<=12;pad+=3)for(int style=0;style<4;++style)for(int mode=0;mode<3;++mode)for(int gap=0;gap<=12;gap+=3)
 for(int group=0;group<=4;group++) {
  prefs.style=style;prefs.inset=pad;prefs.spacing=gap;prefs.margin=12;
  desksCount=group==0?9:group*2;
  for(int j=1;j<WCount;++j){
   prefs.mode[j]=mode;prefs.widgetSpace[j]=rng()%4;
   prefs.placement[j]=!listed(j)?0:(group>0&&group<4)?group:1+rng()%3;
  }
  shuffle(prefs.order+1,prefs.order+WCount,rng);
  for(int w=640;w<=3840;w+=3){
   Slots s(float(w)+0.0f);n++;
      for(int j=0;j<s.count;j++){
    if(s.islands[j].left<-.01f||s.islands[j].right>w+.01f)++failures;
    for(int k=0;k<j;k++)if(min(s.islands[k].right,s.islands[j].right)-max(s.islands[k].left,s.islands[j].left)>.01f)++failures;
   }
   float q=width(s.b[WQuick]);qmin=min(qmin,q);minClock=min(minClock,width(s.b[WClock]));
   if(q<=70||s.count>WCount||s.fallback)++failures;
   for(int j=1;j<WCount;j++)if(listed(j)){
    auto r=s.b[j];
    if(j!=WQuick)minOther=min(minOther,width(r));
    if(r.left<0||r.right>w||s.at((r.left+r.right)/2)!=j)++hits;
    for(int k=1;k<j;k++)if(listed(k)){
     auto b=s.b[k];if(min(r.right,b.right)-max(r.left,b.left)>0.001f)++overlaps;
    }
   }
  }
 }
 printf("%d layouts, min widths quick=%.2f other=%.2f clock=%.2f. quick<=70: %d, overlaps: %d, hit-errors: %d\n",n,qmin,minOther,minClock,failures,overlaps,hits);
 for(int style=0;style<4;++style)for(int p=0;p<=12;p+=3){
  prefs=Preferences{};prefs.style=style;prefs.inset=p;desksCount=1;Slots layout(1080);
  assert(abs(layout.b[WDesks].left-layout.islands[0].left-p)<.01f);
  int right=style==2?2:style==3?layout.count-1:0;
  assert(abs(layout.islands[right].right-layout.b[WQuick].right-p)<.01f);
 }
 return failures||overlaps||hits;
}
