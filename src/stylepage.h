// Drawn in the same coordinate space as the rest of the preferences.
if(tab==4){
 PCWSTR labels[]={ZL(L"Сплошная",L"Solid"),ZL(L"Плавающая",L"Floating"),ZL(L"Группы",L"Groups"),ZL(L"Модули",L"Modules")};
 for(int j=0;j<4;j++){
  float x=24+144.f*j;
  Box b=rect(x,67,140,94);bool hot=add(b,Style,j,1);
  cv.fill(b,13,p.card);if(hot)cv.fill(b,13,p.fg,.06f);
  cv.fill(rect(x+7,74,126,51),8,p.sky);
  auto part=[&](float left,float w){cv.fill(rect(x+left,89,w,19),j?min(9.f,float(prefs.radius)*.56f):0.f,stripColor());};
  if(j<2)part(j?13.f:7.f,j?114.f:126.f);
  else{
   part(12,29);part(54,32);
   if(j==2)part(96,32);else{part(96,14);part(114,14);}
  }
  cv.fill(rect(x+18,97,11,3),2,p.fg);cv.fill(rect(x+32,97,3,3),2,p.sub);
  cv.fill(rect(x+61,97,18,3),2,prefs.accentClock?p.accent:p.fg);
  for(int z=0;z<2;z++)cv.fill(rect(x+101+18.f*z,96,4,4),2,p.fg);
  cv.text(labels[j],rect(x,125,140,32),14,p.fg,j==prefs.style);
  if(j==prefs.style){cv.line(pad(b,1),12,p.accent,2);ring(b,1);}
 }
 group(173,337);
 auto setting=[&](int idx,PCWSTR label){
  float y=173+(idx-2)*48.f;
  if(idx!=2)cv.fill(rect(42,y,532,1),0,p.fg,.1f);
  auto f=rows[4][idx];Box field=rect(28,y+3,564,42);
  ring(field,idx);
  if(auto sw=toggle(f)){
   if(add(field,f,-1,idx))cv.fill(field,9,p.fg,.05f);
   cv.fill(rect(531,y+11,47,26),13,*sw?p.accent:(lightTheme()?0xb4b4b4:0x66646a));
   cv.fill(rect(*sw?555.f:534.f,y+14,20,20),10,0xffffff);
  }
  cv.text(label,rect(43,y,246,48),14,p.fg,true,true);
  return y;
 };
 float y=setting(2,ZL(L"Цвет панели",L"Panel color"));
 PCWSTR tones[]={ZL(L"Базовый",L"Basic"),ZL(L"Мягкий",L"Soft"),ZL(L"Оттенок",L"Tint")};
 cv.fill(rect(286,y+4,292,40),11,p.chips);
 for(int j=0;j<3;j++)pill(rect(289+j*95.f,y+7,95,34),Surface,j,2,tones[j],prefs.surface==j);
 segments(3,setting(3,ZL(L"От края экрана",L"Screen edge margin"))-8,0,3,12,prefs.margin,false);
 segments(4,setting(4,ZL(L"Внутренний отступ, пикс.",L"Inner padding, px"))-8,0,3,12,prefs.inset,false);
 segments(5,setting(5,ZL(L"Между виджетами",L"Widget spacing"))-8,0,3,12,prefs.spacing,false);
 segments(6,setting(6,ZL(L"Скругление",L"Rounding"))-8,0,4,20,prefs.radius,false);
 setting(7,ZL(L"Выделять часы цветом",L"Highlight clock"));
 setting(8,ZL(L"Номера рабочих столов",L"Desktop numbers"));
 if(!prefs.style)cv.text(ZL(L"У сплошной панели нет внешних отступов и скругления",L"Solid panels have no outer margin or rounding"),rect(25,509,570,24),12,p.sub);
}else{
 for(int j=0;j<5;j++){
  float x=24+115.f*j;
  Box b=rect(x,68,112,88);
  bool hot=add(b,DockFinish,j,1),selected=j==prefs.dockFinish;
  cv.fill(b,13,p.card);if(hot)cv.fill(b,13,p.fg,.08f);
  cv.fill(rect(x+7,75,98,47),8,p.sky);
  cv.fill(rect(x+7,75,98,47),8,p.bg,.28f);
  float r=std::min(10.f,prefs.dockRadius*.48f);
  DockLook::surface(cv,rect(x+11,83,90,31),r,j);
  for(int n=0;n<4;n++){
   float cx=x+26+20.f*n;
   DockLook::cell(cv,rect(cx-9,86,18,23),std::min(6.f,r),j);
   cv.fill(rect(cx-6,91,12,12),3,n==0?0x62aae6:n==1?0xefae4e:n==2?0xb787df:0x5fc6ad);
   cv.fill(rect(cx-3,96,6,2),1,0xffffff,.8f);
   if(n==1&&prefs.indicators)DockLook::mark(cv,cx,108.5f,20,j,prefs.dockMark,.63f);
  }
  cv.text(DockLook::titles[j],rect(x,125,112,24),13,p.fg,selected);
  if(selected){cv.line(pad(b,1),12,p.accent,2);ring(b,1);}
 }
 auto dockRow=[&](int n,PCWSTR label){
  float y=166+float(n-2)*44;
  Box b=rect(28,y+2,564,40);
  ring(b,n);
  if(n>2)cv.fill(rect(42,y,536,1),0,p.fg,.09f);
  if(auto flag=toggle(rows[5][n])){
   if(add(b,rows[5][n],-1,n))cv.fill(b,9,p.fg,.06f);
   cv.fill(rect(531,y+9,47,26),13,*flag?p.accent:(lightTheme()?0xb4b4b4:0x66646a));
   cv.fill(rect(*flag?555.f:534.f,y+12,20,20),10,0xffffff);
  }
  cv.text(label,rect(43,y,272,44),14,p.fg,true,true);
  return y;
 };
 group(166,352);
 dockRow(2,ZL(L"Док на рабочем столе",L"Show dock on desktop"));
 segments(3,dockRow(3,ZL(L"Размер значков, пикс.",L"Icon size, px"))-10,32,8,64,prefs.icon,false);
 segments(4,dockRow(4,ZL(L"Отступ снизу, пикс.",L"Bottom margin, px"))-10,0,12,24,prefs.dockGap,false);
 segments(5,dockRow(5,ZL(L"Скругление углов, пикс.",L"Corner radius, px"))-10,2,12,26,prefs.dockRadius,false);
 segments(6,dockRow(6,ZL(L"Между значками, пикс.",L"Icon spacing, px"))-10,12,8,28,prefs.dockPadding,false);
 dockRow(7,ZL(L"Цвет верхней панели",L"Use top panel color"));
 dockRow(8,ZL(L"Индикаторы приложений",L"Running indicators"));
 float y=dockRow(9,ZL(L"Форма индикатора",L"Indicator style"));
 cv.fill(rect(320,y+2,258,40),11,p.chips);
 for(int n=0;n<5;n++){
  float x=323+n*50.4f;
  Box b=rect(x,y+5,50.4f,34);
  bool chosen=prefs.dockMark==n;
  if(add(b,DockMark,n,9))cv.fill(b,8,p.fg,.10f);
  if(chosen)cv.fill(b,8,p.accent);
  if(!n)cv.text(ZL(L"Авто",L"Auto"),b,13,chosen?accentInk(p.accent):p.fg,true);
  else DockLook::mark(cv,x+25.2f,y+22,48,0,n,1.16f,chosen?accentInk(p.accent):p.fg);
 }
}
