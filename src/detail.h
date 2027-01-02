auto button=[&](Box b,int choice,const wstring& text,bool active){
 bool hot=add(b,DetailOption,choice,0);
 cv.fill(b,9,active?p.accent:p.chips,active?1.f:.65f);
 auto ink=active?accentInk(p.accent):p.fg;
 if(hot)cv.fill(b,9,ink,.1f);
 cv.text(text,pad(b,2),13,ink,active);
};
auto options=[&](float y,PCWSTR name,int key,int selected,initializer_list<PCWSTR> items){
 cv.text(name,rect(42,y,157,48),14,p.fg,true,true);
 int j=0;float dx=378.f/items.size();
 for(auto item:items){button(rect(200+dx*j,y+7,dx-4,34),key*10+j,item,j==selected);++j;}
};
auto line=[&](float y){cv.fill(rect(43,y,532,1),0,p.fg,.08f);};
if(detail<0){
 cv.text(ZL(L"Автоматическая раскладка",L"Automatic tiling"),rect(26,66,300,42),16,p.fg,true,true);
 button(rect(450,69,144,36),60,prefs.autoTile?ZL(L"Включена",L"Enabled"):ZL(L"Выключена",L"Disabled"),prefs.autoTile);
 PCWSTR titles[]={ZL(L"Главное слева",L"Main left"),ZL(L"Сетка",L"Grid"),ZL(L"Главное справа",L"Main right")};
 for(int j=0;j<3;j++){
  float x=24+193.f*j;auto tile=rect(x,120,186,141);
  bool hot=add(tile,DetailOption,10+j,0);cv.fill(tile,14,p.card);
  if(hot)cv.fill(tile,14,p.fg,.08f);
  if(j==prefs.mosaicMode)cv.line(pad(tile,1),13,p.accent,2);
  cv.fill(rect(x+12,132,162,91),9,p.bg);
  auto boxes=Mosaic::cells({0,0,1440,810},4,prefs.mosaicGap,j,prefs.mosaicShare);
  for(size_t k=0;k<boxes.size();k++){
   auto r=boxes[k];float gap=1+prefs.mosaicGap*.08f;
   auto b=pad(rect(x+16+r.left*.107f,136+r.top*.101f,(r.right-r.left)*.107f,(r.bottom-r.top)*.101f),gap);
   cv.fill(b,4,p.accent,k==0?.93f:.32f);
   cv.fill(rect(b.left+4,b.top+4,min(15.f,width(b)-8),2),1,k==0?accentInk(p.accent):p.fg,.65f);
  }
  cv.text(titles[j],rect(x,225,186,30),14,p.fg,j==prefs.mosaicMode);
 }
 cv.fill(rect(24,275,572,157),14,p.card);
 options(278,ZL(L"Зазор, пикс.",L"Gap, px"),2,prefs.mosaicGap/4,{L"0",L"4",L"8",L"12",L"16",L"20",L"24"});line(328);
 if(prefs.mosaicMode==1)cv.text(ZL(L"Сетка делит экран поровну",L"The grid uses equal columns"),rect(43,330,524,48),14,p.sub,false,true);
 else options(330,ZL(L"Главное окно",L"Main window"),3,(prefs.mosaicShare-40)/5,{L"40%",L"45%",L"50%",L"55%",L"60%",L"65%",L"70%"});
 line(380);
 cv.text(ZL(L"После перемещения мышью",L"After dragging a window"),rect(43,383,260,44),14,p.fg,true,true);
 button(rect(311,388,265,34),40,prefs.freeDrag?ZL(L"Оставить окно свободным",L"Keep the window floating"):ZL(L"Вернуть в сетку",L"Snap back into layout"),prefs.freeDrag);
 cv.text(ZL(L"На вертикальном экране главное окно будет сверху или снизу.",L"On portrait displays the main window sits above or below the others."),rect(28,443,560,26),13,p.sub,false,true);
 cv.text(ZL(L"Для пяти и более окон используется сетка.",L"Five or more windows use the grid."),rect(28,469,560,24),13,p.sub,false,true);
 if(prefs.autoTile)button(rect(24,515,248,39),50,ZL(L"Собрать окна заново",L"Retile all windows"),true);
}else{
 int i=detail;
 cv.fill(rect(24,69,572,91),16,p.card);
 cv.surface(rect(24,69,572,91),16,p.accent,.13f);
 cv.text(ZL(L"ПРЕДПРОСМОТР",L"LIVE PREVIEW"),rect(45,75,250,23),11,p.sub,true,true);
 bool sampled=widgetSample.source==i&&widgetSample.matches(i);
 button(rect(316,75,136,28),90,sampled?ZL(L"Скопировано",L"Copied"):ZL(L"Копировать стиль",L"Copy style"),sampled);
 if(widgetSample.source)button(rect(459,75,122,28),91,ZL(L"Вставить стиль",L"Paste style"),false);
 D2D1_MATRIX_3X2_F saved{};cv.rt->GetTransform(&saved);
 float oldWidth=cv.w;cv.w=520;
 cv.rt->SetTransform(D2D1::Matrix3x2F::Translation(50,130-top*.5f)*saved);
 topBar(cv,previewHover>=0?i:0,nullptr,i,previewHover);cv.w=oldWidth;cv.rt->SetTransform(saved);
 cv.fill(rect(24,170,572,337),14,p.card);
 options(170,ZL(L"На панели",L"Position"),6,prefs.placement[i],{ZL(L"Скрыть",L"Hide"),ZL(L"Слева",L"Left"),ZL(L"Центр",L"Center"),ZL(L"Справа",L"Right")});
 line(218);options(218,ZL(L"Отображение",L"Display"),1,prefs.mode[i],{modeLabel(i,0),modeLabel(i,1),modeLabel(i,2)});
 line(266);options(266,ZL(L"Подложка",L"Surface"),2,prefs.widgetStyle[i],{ZL(L"Авто",L"Auto"),ZL(L"Нет",L"None"),ZL(L"Рамка",L"Line"),ZL(L"Мягкая",L"Soft"),ZL(L"Яркая",L"Solid")});
 line(314);cv.text(ZL(L"Акцент",L"Accent"),rect(42,314,155,48),14,p.fg,true,true);
 for(int j=0;j<7;j++){
  auto b=rect(209+j*53.f,324,28,28);unsigned tone=widgetTone(j,p.accent);
  if(add(pad(b,-6),DetailOption,30+j,0)||prefs.widgetColor[i]==j)cv.line(pad(b,-3),17,p.fg,1.5f);
  cv.fill(b,14,tone);if(!j)cv.glyph(L"\uE790",b,15,accentInk(tone));
  else if(prefs.widgetColor[i]==j)cv.glyph(L"\uE73E",b,13,accentInk(tone));
 }
 line(362);options(362,ZL(L"Расширить на",L"Extra width"),4,prefs.widgetSpace[i],{L"0 px",L"6 px",L"12 px",L"18 px"});
 line(410);options(410,ZL(L"Скругление",L"Corners"),5,prefs.widgetRound[i],{ZL(L"По теме",L"Theme"),ZL(L"Углы",L"Square"),ZL(L"Капсула",L"Pill")});
 line(458);options(458,ZL(L"При наведении",L"On hover"),8,prefs.widgetHover[i],{ZL(L"Мягко",L"Soft"),ZL(L"Цвет",L"Tint"),ZL(L"Линия",L"Line"),ZL(L"Рамка",L"Frame"),ZL(L"Выкл.",L"Off")});
 cv.text(ZL(L"Наведи на эффект для просмотра",L"Hover over an effect to preview it"),rect(26,515,320,39),13,p.sub,false,true);
}
button(rect(365,515,230,39),70,ZL(L"Сбросить оформление",L"Reset appearance"),false);
if(keyboard&&detailFocus>=0&&detailFocus<int(targets.size()))cv.line(pad(targets[detailFocus].r,-2),10,p.fg,1.5f);
