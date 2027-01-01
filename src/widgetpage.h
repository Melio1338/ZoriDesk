#pragma once
inline void editWidget(int choice){
 if(choice==-1){editingBars=!editingBars;syncPanels();redraw();return;}
 int id=choice/10,op=choice%10;
 if(id<=0||id>=WCount||!listed(id))return;
 auto& g=prefs.placement[id];
 if(op==7){detail=id;keyboard=false;pressed=hover=-1;beginSection();redraw();return;}
 if(op==6)g=g?0:Preferences{}.placement[id]?Preferences{}.placement[id]:3;
 else if(op>=1&&op<=3)prefs.mode[id]=op-1;
 else return;
 if(op==6&&enabledOnly)filterWidgets(true);
 applyPreferences();redraw();
}
inline PCWSTR modeLabel(int id,int variant){
  const PCWSTR modes[][3]={
   {ZL(L"Простой",L"Simple"),ZL(L"Контур",L"Outline"),ZL(L"Заливка",L"Fill")},
   {ZL(L"Проценты",L"Percentages"),ZL(L"Шкалы",L"Meters"),ZL(L"Мини",L"Mini")},
   {ZL(L"Авто",L"Auto"),ZL(L"Время",L"Time"),ZL(L"ДД.ММ",L"DD.MM")},
   {ZL(L"Трек",L"Track"),ZL(L"Артист",L"Artist"),ZL(L"Значок",L"Icon")},
   {ZL(L"Авто",L"Auto"),ZL(L"Точки",L"Dots"),ZL(L"Номера",L"Numbers")},
   {ZL(L"Оба",L"Both"),ZL(L"Приём",L"Download"),ZL(L"Отдача",L"Upload")},
   {ZL(L"Полный",L"Full"),ZL(L"Число",L"Number"),ZL(L"Значок",L"Icon")},
   {ZL(L"Полный",L"Full"),ZL(L"Значок",L"Icon"),ZL(L"Заливка",L"Fill")},
   {ZL(L"Полный",L"Full"),ZL(L"Число",L"Number"),ZL(L"Точки",L"Dots")},
   {ZL(L"Шкала",L"Meter"),ZL(L"Процент",L"Percent"),ZL(L"Точки",L"Dots")},
   {ZL(L"Дни",L"Days"),ZL(L"Часы",L"Hours"),ZL(L"Значок",L"Icon")},
   {ZL(L"Оба",L"Both"),L"Caps",L"Num"}
  };
  int group=id==WStats?1:id==WClock?2:id==WMusic?3:id==WDesks?4:id==WNetwork?5:
   id==WUptime?10:id==WLocks?11:id==WBattery?8:id==WDisk||id==WDay?9:
   id==WCalendar||id==WTodos||id==WFocus||id==WStopwatch||id==WVolume||id==WCountdown?6:id==WFind?7:0;
 return modes[group][variant];
}
inline void widgets(Palette p){
 cv.text(ZL(L"Фильтр",L"Filter"),rect(26,63,98,28),14,p.sub,true,true);
 auto search=rect(123,62,276,31);
 cv.fill(search,11,p.card);if(filtering)cv.line(search,11,p.accent,1.5f);
 cv.glyph(L"\uE721",rect(128,62,27,31),14,filtering?p.accent:p.sub);
 cv.text(filtering?widgetQuery+L"│":widgetQuery.empty()?(editingBars?ZL(L"Переносите на панелях",L"Drag items on the panels"):ZL(L"Найти виджет    Ctrl+F",L"Find widget    Ctrl+F")):widgetQuery,rect(158,62,209,31),13,filtering||!widgetQuery.empty()?p.fg:p.sub,false,true);
 if(!widgetQuery.empty())cv.glyph(L"\uE711",rect(366,62,30,31),12,p.sub);
 auto lock=rect(407,62,184,31);
 cv.fill(lock,12,editingBars?p.accent:p.card);
 if(add(lock,Widget,-1,0))cv.fill(lock,12,p.fg,.1f);
 auto ink=editingBars?accentInk(p.accent):p.fg;
 cv.glyph(editingBars?L"\uE785":L"\uE72E",rect(413,62,30,31),14,ink);
 cv.text(editingBars?ZL(L"Закрепить панели",L"Lock panels"):ZL(L"Разблокировать",L"Unlock"),rect(442,62,142,31),13,ink,true);
 cv.fill(rect(24,99,572,424),15,p.card);
 if(!matchCount){
  auto message=enabledOnly?ZL(L"Нет подходящих включённых виджетов",L"No matching enabled widgets"):ZL(L"Виджеты не найдены",L"No widgets found");
  cv.text(message,rect(40,enabledOnly?268.f:290.f,540,32),16,p.sub,true);
  if(enabledOnly){
   auto all=rect(206,312,208,34);
   cv.fill(all,11,p.chips);if(add(all,EnabledOnly,0,12))cv.fill(all,11,p.fg,.09f);
   cv.text(ZL(L"Снять фильтр",L"Clear filter"),all,14,p.fg,true);
  }
 }
 for(int row=1;row<=11&&row+widgetOffset<=matchCount;row++){
  int id=widgetRow(row),place=prefs.placement[id];float y=99+(row-1)*38.5f;
  if(row>1)cv.fill(rect(42,y,534,1),0,p.fg,.08f);
  if(keyboard&&focus==row)cv.line(rect(28,y+2,554,34),10,p.accent,2);
  auto button=[&](int op,Box b){if(add(b,Widget,id*10+op,row))cv.fill(b,8,p.fg,.095f);};
  button(7,rect(31,y+1,221,36));
  auto activeInk=accentInk(p.accent)!=accentInk(p.card)?p.accent:p.fg;
  cv.glyph(widgetGlyphs[id],rect(36,y,30,38),17,place?activeInk:p.sub);
  if(editingBars&&place){
   // A miniature panel mirrors the widget's live drop group.
   cv.fill(rect(39,y+30,24,4),2,p.fg,.16f);
   cv.fill(rect(39+8.f*(place-1),y+30,8,4),2,activeInk);
  }
  cv.text(widgetNames[id],rect(71,y,151,38),14,place?p.fg:p.sub,place!=0,true);
  cv.glyph(L"\uE713",rect(222,y,29,38),14,p.sub);
  for(int j=0;j<3;j++){

   Box b=rect(256+j*85.f,y+5,82,29);bool on=prefs.mode[id]==j;
   if(on){
    cv.fill(b,10,place?p.accent:p.chips,place?.15f:1.f);
    if(place)cv.fill(rect(b.left+30,b.bottom-3,22,2),1,activeInk);
   }
   button(j+1,b);
   cv.text(modeLabel(id,j),b,12,on?p.fg:p.sub,on);
  }
  button(6,rect(522,y+1,54,36));
  cv.fill(rect(529,y+8,41,23),12,place?p.accent:0x67666a);
  cv.fill(rect(place?550.f:532.f,y+11,17,17),9,place?accentInk(p.accent):0xffffff);
 }
 if(lastOffset())cv.fill(rect(586,thumbY(),6,thumbSize()),3,p.accent,scrolling?1.f:.64f);
}
