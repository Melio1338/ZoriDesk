// Miniatures show layout independently of the selected colour palette.
cv.text(L"Стиль оболочки",rect(26,66,230,30),18,p.fg,true,true);
cv.text(L"Цвета и виджеты сохранятся",rect(304,66,290,30),13,p.sub);
auto selectedCard=[&](Box box,Field f,int id,int n,bool chosen){
 bool hot=add(box,f,id,n);
 cv.fill(box,14,p.card);
 if(hot)cv.fill(box,14,p.fg,.07f);
 if(chosen){cv.line(pad(box,1),13,p.accent,2);ring(box,n);}
};
for(int i=1;i<=4;i++){
 float x=24+float((i-1)%2)*291,y=104+float((i-1)/2)*100;
 Box box=rect(x,y,281,92);auto g=profiles[i];
 selectedCard(box,Skin,i,1,prefs.skin==i);
 float a=x+10,b=y+11;bool outline=i==4;
 cv.fill(rect(a,b,125,70),8,p.sky);
 auto part=[&](float start,float w){
  cv.fill(rect(a+start,b+5,w,9),i==3?5.f:1.f,p.bg);
 };
 if(i<=2)part(3,119);
 else{part(4,26);part(46,33);part(96,25);}
 cv.fill(rect(a+9,b+8,11,3),1,p.fg);cv.fill(rect(a+54,b+8,17,3),1,p.fg);cv.fill(rect(a+104,b+8,10,3),1,p.fg);
 if(i==2){
  for(int k=0;k<6;k++){
   float xx=a+10+53.f*(k%2),yy=b+19+10.f*(k/2);
   cv.fill(rect(xx,yy,50,9),2,p.card);cv.fill(rect(xx+2,yy+2,5,5),1,p.accent);cv.fill(rect(xx+10,yy+3,24,2),1,p.fg);
  }
 }else{
  for(int k=0;k<10;k++){
   float xx=a+18+19.f*(k%5),yy=b+20+15.f*(k/5);
   if(i==3)cv.fill(rect(xx-2,yy-2,15,14),5,p.card);
   if(outline)cv.line(rect(xx-2,yy-2,15,14),1,p.fg,.9f);
   cv.fill(rect(xx+2,yy+1,7,7),outline?0.f:2.f,k%3?p.fg:p.bg);
  }
 }
 float length=i==2?103.f:i==3?78.f:68.f,dx=a+62.5f-length*.5f;
 cv.fill(rect(dx,b+53,length,13),g.corner>10?6.f:1.f,p.bg);
 for(int j=0;j<5;j++)cv.fill(rect(dx+length*(j+.5f)/5-3,b+56,7,7),outline?0.f:2.f,j==2?p.accent:p.fg);
 PCWSTR desc[]={L"",L"Классическая сетка",L"Плотный список",L"Карточки и группы",L"Линии и углы"};
 cv.text(shellNames[i],rect(x+148,y+18,122,28),16,p.fg,true,true);
 cv.text(desc[i],rect(x+148,y+46,122,24),12,p.sub,false,true);
}
Box custom=rect(24,306,572,44);selectedCard(custom,Skin,0,1,!prefs.skin);
cv.glyph(L"\uE713",rect(35,307,31,42),16,p.fg);
cv.text(L"Свой стиль",rect(76,306,160,44),14,p.fg,true,true);
cv.text(L"Мои параметры панели и дока",rect(322,306,260,44),13,p.sub);
cv.text(L"Меню питания",rect(26,360,260,34),17,p.fg,true,true);
Box preview=rect(406,361,188,32);
if(add(preview,PreviewPower,0,3))cv.fill(preview,10,p.fg,.09f);
cv.text(L"Открыть меню  ›",preview,14,p.fg,true);ring(preview,3);
PCWSTR powerLabels[]={L"По стилю",L"Круги",L"Плитки",L"Список"};
for(int k=0;k<4;k++){
 float x=24+k*144.f;Box tile=rect(x,405,140,106);
 selectedCard(tile,PowerLook,k,2,prefs.powerLook==k);
 int mode=k?k-1:prefs.skin==2||prefs.skin==4?2:prefs.skin==3?1:0;
 for(int i=0;i<4;i++){
  if(mode==0)cv.fill(rect(x+19+27.f*i,435,21,21),11,i==3?p.accent:p.sub);
  if(mode==1)cv.fill(rect(x+25+(i%2)*47.f,424+(i/2)*24.f,43,20),6,i==3?p.accent:p.chips);
  if(mode==2){float y=422+i*12.f;cv.fill(rect(x+26,y,88,10),2,p.chips);cv.fill(rect(x+31,y+2,6,6),2,i==3?p.accent:p.sub);cv.fill(rect(x+42,y+4,44,2),1,p.sub);}
 }
 cv.text(powerLabels[k],rect(x,475,140,26),14,p.fg,prefs.powerLook==k);
}
