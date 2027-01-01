// Miniatures show layout independently of the selected colour palette.
cv.text(ZL(L"Стиль оболочки",L"Shell style"),rect(26,66,230,30),18,p.fg,true,true);
cv.text(ZL(L"Цвета и виджеты сохранятся",L"Colors and widgets will be preserved"),rect(304,66,290,30),13,p.sub);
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
 PCWSTR desc[]={L"",ZL(L"Классическая сетка",L"Classic grid"),ZL(L"Плотный список",L"Dense list"),ZL(L"Карточки и группы",L"Cards and groups"),ZL(L"Линии и углы",L"Lines and corners")};
 cv.text(shellNames[i],rect(x+148,y+18,122,28),16,p.fg,true,true);
 cv.text(desc[i],rect(x+148,y+46,122,24),12,p.sub,false,true);
}
Box orbit=rect(315,306,281,44);selectedCard(orbit,Skin,5,1,prefs.skin==5);
cv.fill(rect(329,315,124,26),8,p.sky);
for(float x:{334.f,378.f,422.f})cv.fill(rect(x,319,26,8),4,p.bg);
cv.fill(rect(334,330,49,7),2,p.card);cv.fill(rect(387,330,60,7),2,p.accent);
cv.text(L"Orbit",rect(463,306,122,44),16,p.fg,true,true);
Box custom=rect(24,306,281,44);selectedCard(custom,Skin,0,1,!prefs.skin);
cv.glyph(L"\uE713",rect(35,307,31,42),16,p.fg);
cv.text(ZL(L"Свой стиль",L"Custom"),rect(76,306,160,44),14,p.fg,true,true);

cv.text(ZL(L"Меню питания",L"Power menu"),rect(26,360,260,34),17,p.fg,true,true);
Box preview=rect(406,361,188,32);
if(add(preview,PreviewPower,0,3))cv.fill(preview,10,p.fg,.09f);
cv.text(ZL(L"Открыть меню  ›",L"Open menu  ›"),preview,14,p.fg,true);ring(preview,3);
PCWSTR powerLabels[]={ZL(L"По стилю",L"Match style"),ZL(L"Круги",L"Circles"),ZL(L"Плитки",L"Tiles"),ZL(L"Список",L"List"),ZL(L"Лента",L"Ribbon"),ZL(L"Фокус",L"Focus"),ZL(L"Экран",L"Full")};
D2D1_MATRIX_3X2_F baseTransform{};cv.rt->GetTransform(&baseTransform);
for(int k=0;k<7;k++){
 float x=24+k*96.f;Box tile=rect(x,405,92,106);
 cv.rt->SetTransform(baseTransform);
 tile.left=24+k*82.f;tile.right=tile.left+78;
 selectedCard(tile,PowerLook,k,2,prefs.powerLook==k);
 cv.rt->SetTransform(D2D1::Matrix3x2F::Scale(.85f,1.f,D2D1::Point2F(24,0))*baseTransform);
 int mode=k?k-1:prefs.skin==5?5:prefs.skin==2||prefs.skin==4?2:prefs.skin==3?1:0;
 if(mode==5){
  cv.fill(rect(x+9,421,74,47),6,p.sky);
  for(int j=0;j<4;j++)cv.fill(rect(x+13+j*17,437,14,19),4,j==3?p.fg:p.card);
  cv.fill(rect(x+37,426,18,5),2,p.bg);
 }
 if(mode==4){
  cv.fill(rect(x+10,425,31,42),7,p.accent,.15f);
  cv.fill(rect(x+16,432,19,19),10,p.accent,.4f);
  cv.fill(rect(x+21,437,9,9),5,p.accent);
  cv.fill(rect(x+17,457,17,3),2,p.sub);
 }
 for(int i=0;i<4;i++){
  if(mode==0)cv.fill(rect(x+11+18.f*i,438,15,15),8,i==3?p.accent:p.sub);
  if(mode==1)cv.fill(rect(x+11+(i%2)*37.f,425+(i/2)*23.f,33,19),5,i==3?p.accent:p.chips);
  if(mode==2){float y=425+i*11.f;cv.fill(rect(x+11,y,70,9),3,p.chips);cv.fill(rect(x+15,y+2,5,5),2,i==3?p.accent:p.sub);cv.fill(rect(x+25,y+3,37,2),1,p.sub);}
  if(mode==3){
   float xx=x+10+19.f*i;
   cv.fill(rect(xx,426,15,40),6,i==1?p.accent:p.chips);
   auto ink=i==1?accentInk(p.accent):p.sub;
   cv.fill(rect(xx+3,433,9,9),5,ink);
   cv.fill(rect(xx+3,448,9,2),1,ink);
   cv.fill(rect(xx+5,459,5,2),1,ink);
  }
  if(mode==4){
   float y=425+i*11.f;
   cv.fill(rect(x+44,y,38,9),3,i==1?p.accent:p.chips);
   auto ink=i==1?accentInk(p.accent):p.sub;
   cv.fill(rect(x+47,y+2,5,5),3,ink);
   cv.fill(rect(x+55,y+3,20,2),1,ink);
  }
 }
 cv.text(powerLabels[k],rect(x+2,475,88,26),13,p.fg,prefs.powerLook==k);
 cv.rt->SetTransform(baseTransform);
}
