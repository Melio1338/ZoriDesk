// Rendered in preference-space coordinates, alongside all settings pages.
cv.fill(rect(-rail-ox/scale,-oy/scale,rail+ox/scale,cv.h/scale),0,p.card);
cv.surface(rect(-rail,0,rail,H),0,p.accent,.06f);
cv.fill(rect(-1,-oy/scale,1,cv.h/scale),0,p.fg,.08f);
PCWSTR names[]={ZL(L"Основные",L"General"),ZL(L"Окна и панели",L"Windows & bars"),ZL(L"Виджеты",L"Widgets"),ZL(L"Цвета и темы",L"Colors & themes"),ZL(L"Верхняя панель",L"Top bar"),ZL(L"Нижний док",L"Bottom dock"),ZL(L"Оболочка",L"Shell layout")};
PCWSTR icons[]={L"\uE713",L"\uE7F4",L"\uECA5",L"\uE790",L"\uE771",L"\uE8A9",L"\uE770"};
cv.fill(rect(-212,17,32,32),10,p.accent);
cv.text(L"Z",rect(-212,16,32,32),21,accentInk(p.accent),true);
cv.text(L"ZoriDesk",rect(-170,12,120,40),19,p.fg,true,true);
cv.fill(rect(-65,22,51,22),8,p.fg,.065f);
cv.text(L"β 22.2",rect(-65,22,51,22),11,p.sub,true);
Box searchBox=rect(-214,62,200,35);
cv.fill(searchBox,11,p.bg);
bool searchHot=add(searchBox,SearchSettings,0,0);
if(searchHot||searching)cv.line(searchBox,11,p.accent,1.3f);
cv.glyph(L"\uE721",rect(-211,62,30,35),14,searching?p.fg:p.sub);
cv.text(searchTerm.empty()?wstring(searching?L"│":ZL(L"Поиск",L"Search")):searchTerm.substr(searchTerm.size()>13?searchTerm.size()-13:0)+L"│",rect(-178,62,searching?120.f:108.f,35),14,searching?p.fg:p.sub,false,true);
auto keyCap=searching?rect(-53,69,32,21):rect(-65,69,44,21);
cv.fill(keyCap,6,p.fg,.075f);
cv.text(searching?L"Esc":L"Ctrl K",keyCap,11,p.sub);
cv.text(ZL(L"РАБОЧИЙ СТОЛ",L"DESKTOP"),rect(-204,102,182,24),11,p.sub,true,true);
cv.text(ZL(L"ОФОРМЛЕНИЕ",L"APPEARANCE"),rect(-204,246,182,24),11,p.sub,true,true);
// Include the gap between groups in the interpolated selection position.
auto railTop=[](float pos){return 128.f+40.f*pos+24.f*clamp(pos-2.f,0.f,1.f);};
float railY=railTop(railStart?railPos:float(tab));
if(!searching&&detail!=-1){
 cv.fill(rect(-214,railY,200,36),12,p.accent,.15f);
}
for(int j=0;j<7;++j){
 float y=railTop(float(j));Box item=rect(-214,y,200,36);
 bool active=j==tab&&!searching&&detail!=-1,hot=add(item,Pages,j,0);
 if(hot&&!active)cv.fill(item,12,p.fg,.075f);
 if(active){ring(item,0);cv.fill(rect(-209,y+5,26,26),8,p.accent);}
 cv.glyph(icons[j],rect(-209,y+5,26,26),15,active?accentInk(p.accent):hot?p.fg:p.sub);
 cv.text(names[j],rect(-174,y,128,36),14,p.fg,active,true);
 if(hot||keyboard){
  auto key=rect(-42,y+8,20,20);
  cv.fill(key,6,p.fg,.08f);
  cv.text(to_wstring(j+1),key,11,p.fg,true);
 }else if(active)cv.glyph(L"\uE76C",rect(-42,y,20,36),11,p.fg);
}
Box tileSwitch=rect(-214,445,200,60);
cv.fill(tileSwitch,12,prefs.autoTile?p.accent:p.bg,prefs.autoTile?.18f:.85f);
if(tileJump&&keyboard)cv.line(tileSwitch,12,p.accent,2);
if(add(rect(-214,445,139,60),Detail,-1,0)||detail==-1)cv.fill(tileSwitch,12,p.fg,.08f);
add(rect(-75,445,61,60),TileMode,0,0);
cv.text(ZL(L"Мозаика   ›",L"Auto tile   ›"),rect(-201,450,125,24),14,p.fg,true,true);
cv.fill(rect(-66,456,38,20),10,prefs.autoTile?p.accent:p.sub);
cv.fill(rect(prefs.autoTile?-46.f:-64.f,458,16,16),8,prefs.autoTile?accentInk(p.accent):0xffffff);
cv.text(ZL(L"Раскладка окон",L"Window layout"),rect(-201,475,165,21),12,p.sub,false,true);
cv.text(ZL(L"Разделы",L"Sections"),rect(-202,521,94,30),12,p.sub,false,true);
cv.fill(rect(-102,525,78,22),7,p.fg,.065f);
cv.text(L"Ctrl + 1 … 7",rect(-102,525,78,22),11,p.sub,true);
if(detail){
 auto back=rect(21,12,35,34);if(add(back,Detail,0,0))cv.fill(back,10,p.card);
 cv.glyph(L"\uE72B",back,17,p.fg);
 cv.text(detail<0?ZL(L"Мозаика окон",L"Window tiling"):widgetNames[detail],rect(66,9,328,47),21,p.fg,true,true);
}else cv.text(searching?ZL(L"Поиск настроек",L"Search settings"):names[tab],rect(25,9,340,47),23,p.fg,true,true);
if(!searching){
 auto link=rect(400,14,195,34);
 if(add(link,Pages,3,0))cv.fill(link,10,p.fg,.06f);
 cv.fill(rect(412,26,10,10),5,p.accent);
 cv.text(prefs.customTheme?L"theme.css":palette().name,rect(430,14,138,34),13,p.sub,true,true);
 cv.glyph(L"\uE76C",rect(564,14,26,34),11,p.sub);
}
cv.fill(rect(24,57,572,1),0,p.sub,.16f);
if(searching){
 int total=int(matches.size()),first=clamp(cursor-4,0,max(0,total-8));
 cv.text(to_wstring(total),rect(500,10,96,44),16,p.sub,true);
 if(!total)cv.text(ZL(L"Ничего не найдено. Попробуй другое слово.",L"No matches. Try another word."),rect(34,190,550,44),16,p.sub);
 for(int j=first;j<min(first+8,total);++j){
  auto& v=indexItems[matches[j]];float y=70+56.f*(j-first);
  auto b=rect(24,y,572,50);bool hot=add(b,SearchResult,j,0);
  cv.fill(b,11,j==cursor?p.accent:p.card,j==cursor?.18f:1.f);
  if(hot)cv.fill(b,11,p.fg,.08f);
  cv.glyph(icons[v.page],rect(32,y,38,50),18,p.fg);
  cv.text(ZL(v.ru,v.en),rect(79,y,305,50),15,p.fg,true,true);
  cv.text(names[v.page],rect(396,y,153,50),13,p.sub);
  cv.glyph(L"\uE76C",rect(552,y,30,50),12,p.sub);
 }
 cv.text(ZL(L"↑ ↓   Выбрать        Enter   Открыть        Esc   Назад",L"↑ ↓   Select        Enter   Open        Esc   Back"),rect(24,525,572,36),13,p.sub,false,true);
 cv.rt->SetTransform(D2D1::Matrix3x2F::Identity());cv.end();return;
}
