#pragma once
// Identical materials are used on the desktop, in overview and in the picker.
namespace DockLook {
inline constexpr LabelSet<7> titles={{L"Классика",L"Стекло",L"Сияние",L"Плитки",L"Контур",L"Матовый",L"Острова"},{L"Classic",L"Glass",L"Glow",L"Tiles",L"Outline",L"Matte",L"Islands"}};
inline unsigned mix(unsigned a,unsigned b,unsigned pct){
 auto part=[&](int shift){return ((((a>>shift)&255)*(100-pct)+((b>>shift)&255)*pct+50)/100)<<shift;};
 return part(16)|part(8)|part(0);
}
inline void surface(Canvas& c,Box b,float radius,int finish){
 auto t=palette();auto base=prefs.tintedDock?stripColor():t.dash;
 auto shape=D2D1::RoundedRect(b,radius,radius);
 if(finish==0){c.fill(b,radius,base);c.surface(b,radius,t.accent,.075f);return;}
 auto rim=[&](unsigned col,float a,float stroke){
  auto bb=pad(b,stroke*.5f);float rr=max(radius-stroke*.5f,0.f);
  c.rt->DrawRoundedRectangle(D2D1::RoundedRect(bb,rr,rr),c.color(col,a),stroke);
 };
 if(finish==3){
  c.fill(b,radius,base,.54f);
  rim(t.ink,.14f,1);return;
 }
 if(finish==4){
  c.fill(b,radius,base,.95f);
  rim(t.accent,.88f,1.6f);return;
 }
 if(finish==5){
  c.fill(b,radius,mix(base,t.accent,11));
  rim(t.ink,.12f,1);return;
 }
 if(finish==6){
  // Faint backing keeps gaps clickable on a layered window.
  c.fill(b,radius,base,.04f);return;
 }
 bool glass=finish==1;
 int slot=finish-1;
 int key=prefs.theme*8+(prefs.tintedDock?1+prefs.surface:0);
 if(prefs.customTheme)key+=128;
 auto& brush=c.dockBrush[slot];
 if(!brush||c.dockKey[slot]!=key||c.dockRevision[slot]!=CustomTheme::revision){
  c.dockRevision[slot]=CustomTheme::revision;
  brush.Reset();
  unsigned edge=t.light?0xe8f2ff:0xffffff;
  unsigned hue=t.light?0x42baca:0x8264eb;
  D2D1_GRADIENT_STOP stops[]={
    {0,D2D1::ColorF(glass?mix(base,edge,21):mix(base,t.accent,48),glass?.89f:.97f)},
    {glass?.42f:.52f,D2D1::ColorF(glass?base:mix(base,t.sky,15),glass?.68f:.98f)},
    {1,D2D1::ColorF(glass?mix(base,t.ink,9):mix(base,hue,42),glass?.82f:.96f)}
  };
  ComPtr<ID2D1GradientStopCollection> colors;
  if(SUCCEEDED(c.rt->CreateGradientStopCollection(stops,3,&colors))){
   auto props=D2D1::LinearGradientBrushProperties({0,0},{1,1});
   if(SUCCEEDED(c.rt->CreateLinearGradientBrush(props,colors.Get(),&brush)))c.dockKey[slot]=key;
  }
 }
 if(brush){
  brush->SetStartPoint({b.left,b.top});
  brush->SetEndPoint({glass?b.left:b.right,b.bottom});
  c.rt->FillRoundedRectangle(shape,brush.Get());
 }else c.fill(b,radius,base);
 rim(glass?0xffffff:t.accent,glass?.48f:.55f,1);
}
inline void cell(Canvas& c,Box b,float r,int finish){
 if((finish!=3&&finish!=6)||width(b)<3)return;
 if(finish==6)r=min(width(b),b.bottom-b.top)*.42f;
 auto t=palette();
 c.fill(b,r,prefs.tintedDock?stripColor():t.dash);
 c.rt->DrawRoundedRectangle(D2D1::RoundedRect(b,r,r),c.color(t.ink,.12f),1);
}
inline void highlight(Canvas& c,Box b,float r,float strength){
 if(strength<=0)return;
 auto t=palette();
 if(prefs.dockFinish==6)r=min(width(b),b.bottom-b.top)*.42f;
 if(prefs.dockHover==2)c.fill(b,r,t.accent,.32f*strength);
 else if(prefs.dockHover==3)
  c.rt->DrawRoundedRectangle(D2D1::RoundedRect(b,r,r),c.color(t.accent,.92f*strength),1.6f);
 else c.fill(b,r,t.ink,.14f*strength);
}
inline void mark(Canvas& c,float x,float y,float pitch,int finish,int choice,float k=1.f,unsigned custom=0xffffffffu){
 auto t=palette();
 static constexpr int defaults[]={1,2,4,1,3,2,1};
 int shape=choice?choice:defaults[finish];
 unsigned col=finish==0||finish==1?t.ink:mix(t.accent,t.ink,35);
 if(custom!=0xffffffffu)col=custom;
 k=min(k,pitch/17);
 if(k<=0)return;
 if(shape==2)c.fill(rect(x-7*k,y-1.6f*k,14*k,3.2f*k),1.6f*k,col);
 else if(shape==3)c.rt->DrawEllipse(D2D1::Ellipse({x,y},2.9f*k,2.9f*k),c.color(col),1.6f*k);
 else if(shape==4){
  auto old=D2D1::Matrix3x2F::Identity();c.rt->GetTransform(&old);
  c.rt->SetTransform(D2D1::Matrix3x2F::Rotation(45,{x,y})*old);
  c.fill(rect(x-2.55f*k,y-2.55f*k,5.1f*k,5.1f*k),1.f*k,col);
  c.rt->SetTransform(old);
 }else c.rt->FillEllipse(D2D1::Ellipse({x,y},2.4f*k,2.4f*k),c.color(col,.96f));
}
inline void status(Canvas& c,int index,int active,float x,float mid,float baseline,float side,float pitch){
 auto t=palette();
 if(index==active){
  float w=min(22.f,pitch*.58f);
  c.fill(rect(x-w/2,baseline-2,w,4),2,t.accent);
 }else mark(c,x,baseline,pitch,prefs.dockFinish,prefs.dockMark);
 if(!prefs.windowCounts||side<25||index>=int(dockCounts.size())||dockCounts[index]<2)return;
 int n=dockCounts[index];
 float w=n<10?17.f:n<100?22.f:27.f;
 float right=x+min(side*.5f+3,pitch*.5f-2);
 float top=max(1.f,mid-side*.5f-5);
 auto badge=rect(right-w,top,w,17);
 c.fill(rect(right-w-1,top-1,w+2,19),9.5f,t.dash);
 c.fill(badge,8.5f,t.accent);
 c.text(n>99?L"99+":to_wstring(n),badge,11,accentInk(t.accent),true);
}
}
