#pragma once
// The visible ID can change independently of these thumbnails.
void removeWorkspace(int i){
 if(i<0||i>=desks.count()||desks.count()<2)return;
 GUID id=desks.ids[i];
 if(!desks.refresh()||i>=desks.count()||desks.ids[i]!=id||desks.count()<2){
  tick();tip(ZL(L"Список рабочих столов изменился",L"The desktop list has changed"));return;
 }
 bool active=i==desks.active;
 if(!desks.remove(i)){tip(ZL(L"Не удалось закрыть рабочий стол",L"Could not close desktop"));return;}
 if(active){
  int view=grid?Grid:Show;
  hide(false);cancelResume();resumeOverview=view;resumeAfter=GetTickCount64()+330;
  if(!SetTimer(control,5,330,nullptr)){post(view);resumeOverview=0;}
 }else{
  tick();tip(ZL(L"Рабочий стол закрыт. Окна перенесены на соседний.",L"Desktop closed. Windows moved to the next desktop."));
 }
 SetTimer(control,4,450,nullptr);
}
void workspaceClose(int i,float x,float y){
 if(desks.count()<2||dragging||motion.duration)return;
 auto& c=screen;auto t=palette();
 Box b=rect(x-15,y-15,30,30);bool hot=inside(b,mx,my);
 c.fill(pad(b,-1),16,0x000000,.2f);
 c.fill(b,15,hot?0xc53746:t.card);
 unsigned ink=hot?0xffffff:t.ink;
 // Draw in device-independent units so the cross remains crisp at all scales.
 for(float d:{-4.f,4.f})c.rt->DrawLine({x-4,y-d},{x+4,y+d},c.color(ink),1.8f);
 hit(CloseDesk,i,b);
}
void deskBadge(int i,float x,float y){
 auto t=palette();bool selected=i==desks.active;
 Box b=rect(x,y,30,26);screen.fill(b,13,selected?t.accent:t.card);
 screen.text(to_wstring(i+1),b,13,selected?accentInk(t.accent):t.ink,true);
}
void plusButton(Box b){
 bool hot=inside(b,mx,my);auto t=palette();float x=(b.left+b.right)*.5f,y=(b.top+b.bottom)*.5f;
 screen.fill(b,width(b)*.5f,hot?t.accent:t.card);
 auto ink=hot?accentInk(t.accent):t.ink;
 screen.fill(rect(x-8,y-1,16,2),1,ink);
 screen.fill(rect(x-1,y-8,2,16),1,ink);
}
