#pragma once
inline void editWidget(int choice){
 if(choice==-1){editingBars=!editingBars;syncPanels();redraw();return;}
 int id=choice/10,op=choice%10;
 if(id<=0||id>=WCount||!listed(id))return;
 auto& g=prefs.placement[id];
 if(op==6)g=g?0:Preferences{}.placement[id]?Preferences{}.placement[id]:3;
 else if(op>=1&&op<=3)prefs.mode[id]=op-1;
 else return;
 applyPreferences();redraw();
}
inline void widgets(Palette p){
 cv.text(L"Виджеты",rect(26,63,107,28),16,p.fg,true,true);
 auto search=rect(123,62,276,31);
 cv.fill(search,11,p.card);if(filtering)cv.line(search,11,p.accent,1.5f);
 cv.glyph(L"\uE721",rect(128,62,27,31),14,filtering?p.accent:p.sub);
 cv.text(filtering?widgetQuery+L"│":widgetQuery.empty()?(editingBars?L"Переносите на панелях":L"Найти виджет    Ctrl+F"):widgetQuery,rect(158,62,209,31),13,filtering||!widgetQuery.empty()?p.fg:p.sub,false,true);
 if(!widgetQuery.empty())cv.glyph(L"\uE711",rect(366,62,30,31),12,p.sub);
 auto lock=rect(407,62,184,31);
 cv.fill(lock,12,editingBars?p.accent:p.card);
 if(add(lock,Widget,-1,0))cv.fill(lock,12,p.fg,.1f);
 auto ink=editingBars?accentInk(p.accent):p.fg;
 cv.glyph(editingBars?L"\uE785":L"\uE72E",rect(413,62,30,31),14,ink);
 cv.text(editingBars?L"Закрепить панели":L"Разблокировать",rect(442,62,142,31),13,ink,true);
 cv.fill(rect(24,99,572,424),15,p.card);
 if(!matchCount)cv.text(L"Виджеты не найдены",rect(40,290,540,32),16,p.sub,true);
 for(int row=1;row<=11&&row+widgetOffset<=matchCount;row++){
  int id=widgetRow(row),place=prefs.placement[id];float y=99+(row-1)*38.5f;
  if(row>1)cv.fill(rect(42,y,534,1),0,p.fg,.08f);
  if(keyboard&&focus==row)cv.line(rect(28,y+2,554,34),10,p.accent,2);
  auto button=[&](int op,Box b){if(add(b,Widget,id*10+op,row))cv.fill(b,8,p.fg,.095f);};
  button(6,rect(31,y+1,221,36));
  cv.glyph(widgetGlyphs[id],rect(36,y,30,38),17,place?p.fg:p.sub);
  cv.text(widgetNames[id],rect(71,y,183,38),14,place?p.fg:p.sub,place!=0,true);
  static constexpr PCWSTR modes[][3]={
   {L"Простой",L"Контур",L"Заливка"},
   {L"Проценты",L"Шкалы",L"Мини"},
   {L"Авто",L"Время",L"ДД.ММ"},
   {L"Трек",L"Артист",L"Значок"},
   {L"Авто",L"Точки",L"Номера"},
   {L"Оба",L"Приём",L"Отдача"},
   {L"Полный",L"Число",L"Значок"},
   {L"Полный",L"Значок",L"Заливка"},
   {L"Полный",L"Число",L"Точки"},
   {L"Шкала",L"Процент",L"Точки"}
  };
  int group=id==WStats?1:id==WClock?2:id==WMusic?3:id==WDesks?4:id==WNetwork?5:
   id==WBattery?8:id==WDisk||id==WDay?9:
   id==WCalendar||id==WTodos||id==WFocus||id==WStopwatch||id==WVolume||id==WCountdown?6:id==WFind?7:0;
  for(int j=0;j<3;j++){
   Box b=rect(256+j*85.f,y+5,82,29);bool on=prefs.mode[id]==j;
   if(on)cv.fill(b,10,p.chips);
   button(j+1,b);
   cv.text(modes[group][j],b,12,on?p.fg:p.sub,on);
  }
  button(6,rect(522,y+1,54,36));
  cv.fill(rect(529,y+8,41,23),12,place?p.accent:0x67666a);
  cv.fill(rect(place?550.f:532.f,y+11,17,17),9,0xffffff);
 }
 if(lastOffset())cv.fill(rect(586,thumbY(),6,thumbSize()),3,p.accent,scrolling?1.f:.64f);
}
