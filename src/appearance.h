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
PCWSTR powerLabels[]={ZL(L"По стилю",L"Auto"),ZL(L"Круги",L"Circles"),ZL(L"Плитки",L"Tiles"),ZL(L"Список",L"List"),ZL(L"Лента",L"Ribbon"),ZL(L"Фокус",L"Focus"),ZL(L"Экран",L"Full")};
// Use the settings canvas' uniform DPI scale for text and geometry alike.
constexpr float gap=6.f,cardWidth=(572.f-6*gap)/7;
for(int k=0;k<7;k++){
 Box tile=rect(24+k*(cardWidth+gap),407,cardWidth,90);
 bool selected=prefs.powerLook==k;
 selectedCard(tile,PowerLook,k,2,selected);
 float cx=(tile.left+tile.right)*.5f,cy=tile.top+32;
 auto dot=[&](float x,float y,float radius,unsigned color){
  cv.rt->FillEllipse(D2D1::Ellipse({cx+x,cy+y},radius,radius),cv.color(color));
 };
 auto block=[&](float x,float y,float w,float h,float r,unsigned color){
  cv.fill(rect(cx+x,cy+y,w,h),r,color);
 };
 if(k==0){
  cv.glyph(L"\uE790",rect(cx-20,cy-20,40,40),24,p.accent);
 }else if(k==5){
  block(-29,-18,24,36,6,p.chips);
  dot(-17,-5,7,p.accent);
  dot(-17,-5,3,accentInk(p.accent));
  block(-24,8,14,2,1,p.sub);
 }else if(k==6){
  block(-30,-19,60,38,5,p.sky);
  block(-7,-15,14,3,1,p.bg);
 }
 for(int i=0;i<4;i++){
  float y=-18+i*10.f;
  unsigned tone=i==3?p.accent:p.sub;
  switch(k){
   case 1:dot((i-1.5f)*15,0,6,i==3?p.accent:p.sub);break;
   case 2:block(-28+30.f*(i%2),-17+19.f*(i/2),26,15,4,tone);break;
   case 3:
    block(-28,y,56,7,3,p.chips);
    dot(-22,y+3.5f,1.8f,i==3?p.accent:p.sub);
    block(-16,y+2.5f,32,2,1,p.sub);break;
   case 4:{
    float x=(i-1.5f)*15;
    auto ink=i==1?accentInk(p.accent):p.sub;
    block(x-6,-17,12,34,5,i==1?p.accent:p.chips);
    dot(x,-7,3.5f,ink);
    block(x-3,2,6,2,1,ink);
    block(x-2,10,4,2,1,ink);break;
   }
   case 5:{
    auto ink=i==1?accentInk(p.accent):p.sub;
    block(-2,y,31,7,3,i==1?p.accent:p.chips);
    dot(3,y+3.5f,1.7f,ink);
    block(8,y+2.5f,15,2,1,ink);break;
   }
   case 6:block(-25+i*13.f,-6,11,17,3,i==3?p.fg:p.card);break;
  }
 }
 cv.text(powerLabels[k],rect(tile.left+2,tile.top+56,cardWidth-4,24),13,p.fg,selected);
}
