inline int detail=0,detailFocus=-1;
inline float drift=0;
inline ULONGLONG driftStart=0;
inline void beginSection(){
 drift=0;detailFocus=-1;
 BOOL allow=TRUE;SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&allow,0);
 if(prefWindow&&IsWindowVisible(prefWindow)&&prefs.animations&&allow&&SetTimer(prefWindow,10,15,nullptr)){
  driftStart=GetTickCount64();drift=12;
 }
}
// Internal style sample only. Never read or overwrite the Windows clipboard.
struct WidgetSample {
 int source=0,style=0,color=0,rounding=0,effect=0;
 void capture(int i){
  source=i;style=prefs.widgetStyle[i];color=prefs.widgetColor[i];
  rounding=prefs.widgetRound[i];effect=prefs.widgetHover[i];
 }
 bool matches(int i)const{
  return source&&style==prefs.widgetStyle[i]&&color==prefs.widgetColor[i]&&
   rounding==prefs.widgetRound[i]&&effect==prefs.widgetHover[i];
 }
 void paste(int i)const{
  if(!source)return;
  prefs.widgetStyle[i]=style;prefs.widgetColor[i]=color;
  prefs.widgetRound[i]=rounding;prefs.widgetHover[i]=effect;
 }
};
inline WidgetSample widgetSample;
inline void option(int id){
 int key=id/10,v=id%10;
 if(detail==-1){
  if(key==1)prefs.mosaicMode=v;
  if(key==2)prefs.mosaicGap=v*4;
  if(key==3)prefs.mosaicShare=40+v*5;
  if(key==4)prefs.freeDrag=!prefs.freeDrag;
  if(key==5)Mosaic::reflow();
  if(key==6)prefs.autoTile=!prefs.autoTile;
  if(key==7){prefs.mosaicMode=0;prefs.mosaicGap=12;prefs.mosaicShare=55;prefs.freeDrag=true;}
 }else if(detail>0&&detail<WCount){
  int i=detail;
  if(key==1)prefs.mode[i]=v;
  if(key==2)prefs.widgetStyle[i]=v;
  if(key==3)prefs.widgetColor[i]=v;
  if(key==4)prefs.widgetSpace[i]=v;
  if(key==5)prefs.widgetRound[i]=v;
  if(key==6){prefs.placement[i]=v;filterWidgets(true);}
  if(key==8)prefs.widgetHover[i]=v;
  if(key==9){
   if(v==0){widgetSample.capture(i);redraw();return;}
   if(!widgetSample.source||widgetSample.matches(i))return;
   widgetSample.paste(i);
  }
  if(key==7)prefs.widgetHover[i]=prefs.mode[i]=prefs.widgetStyle[i]=prefs.widgetColor[i]=prefs.widgetSpace[i]=prefs.widgetRound[i]=0;
 }else return;
 applyPreferences();redraw();
}
