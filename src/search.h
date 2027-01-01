#pragma once
// DirectWrite layout is shared by hit testing and drawing. No native edit
// control floating over the animation or the window thumbnails.
namespace Finder{
constexpr UINT_PTR blink=92;
bool focused=false,lit=true,selectAll=false;
size_t cursor=0;
float scroll=0;
wchar_t pending=0;
wstring measured;
ComPtr<IDWriteTextLayout> layout;
inline size_t prev(const wstring& s,size_t i){
 if(!i)return 0;
 return i>1&&IS_LOW_SURROGATE(s[i-1])&&IS_HIGH_SURROGATE(s[i-2])?i-2:i-1;
}
size_t next(const wstring& s,size_t i){
 if(i>=s.size())return s.size();
 return i+1<s.size()&&IS_HIGH_SURROGATE(s[i])&&IS_LOW_SURROGATE(s[i+1])?i+2:i+1;
}
void stop(){
 focused=selectAll=false;lit=true;pending=0;scroll=0;cursor=query.size();
 KillTimer(ov,blink);RemovePropW(ov,L"ZoriDeskSearch");layout.Reset();measured.clear();
}
void wake(){
 lit=true;
 if(!focused){focused=true;SetPropW(ov,L"ZoriDeskSearch",HANDLE(1));}
 UINT delay=GetCaretBlinkTime();
 if(delay&&delay!=INFINITE)SetTimer(ov,blink,max(260u,delay),nullptr);
 InvalidateRect(ov,nullptr,FALSE);
}
void measure(){
 if(measured==query&&layout)return;
 measured=query;layout.Reset();
 ComPtr<IDWriteTextFormat> fmt;
 if(FAILED(fonts->CreateTextFormat(L"Segoe UI",nullptr,DWRITE_FONT_WEIGHT_NORMAL,DWRITE_FONT_STYLE_NORMAL,
  DWRITE_FONT_STRETCH_NORMAL,15,ZL(L"ru-RU",L"en-US"),&fmt)))return;
 fmt->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);fmt->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
 fonts->CreateTextLayout(query.c_str(),UINT32(query.size()),fmt.Get(),6000,40,&layout);
}
void focus(float offset=-1){
 measure();cursor=query.size();selectAll=false;
 if(layout&&offset>=0&&!query.empty()){
  BOOL trailing{},inside{};DWRITE_HIT_TEST_METRICS m{};
  if(SUCCEEDED(layout->HitTestPoint(offset+scroll,20,&trailing,&inside,&m)))
   cursor=min(query.size(),size_t(m.textPosition+(trailing?m.length:0)));
 }else if(offset<0)selectAll=!query.empty();
 wake();
}
void changed(){
 selectAll=false;pending=0;
 bool enter=!grid;grid=true;
 filter();wake();
 if(enter)motion.begin(1,1,200);
}
void insert(wstring part){
 if(part.empty())return;
 if(selectAll){query.clear();cursor=0;}
 cursor=min(cursor,query.size());
 part.resize(min(part.size(),size_t(100)-query.size()));
 if(!part.empty()&&IS_HIGH_SURROGATE(part.back()))part.pop_back();
 query.insert(cursor,part);cursor+=part.size();changed();
}
void input(wchar_t c){
 cursor=min(cursor,query.size());
 if(c==8){
  if(GetKeyState(VK_CONTROL)&0x8000)return;
  if(selectAll){query.clear();cursor=0;}
  else if(cursor){auto pos=prev(query,cursor);query.erase(pos,cursor-pos);cursor=pos;}
  else return;
  changed();return;
 }
 if(c<32||c==127)return;
 if(IS_HIGH_SURROGATE(c)){pending=c;return;}
 if(IS_LOW_SURROGATE(c)){if(pending)insert(wstring{pending,c});pending=0;return;}
 insert(wstring(1,c));
}
bool copyText(const wstring& s){
 if(s.empty())return false;
 auto bytes=(s.size()+1)*sizeof(wchar_t);
 auto memory=GlobalAlloc(GMEM_MOVEABLE,bytes);if(!memory)return false;
 auto buffer=GlobalLock(memory);
 if(!buffer){GlobalFree(memory);return false;}
 memcpy(buffer,s.c_str(),bytes);GlobalUnlock(memory);
 bool copied=false;
 if(OpenClipboard(ov)){
  copied=EmptyClipboard()&&SetClipboardData(CF_UNICODETEXT,memory);
  CloseClipboard();
 }
 if(!copied)GlobalFree(memory);
 return copied;
}
bool key(WPARAM key,bool ctrl){
 if(grid&&answer.kind==Instant::Kind::Result&&(key==VK_RETURN||(ctrl&&key=='C'&&!selectAll))){
  tip(copyText(answer.value)?ZL(L"Результат скопирован",L"Result copied"):ZL(L"Буфер обмена занят",L"Clipboard unavailable"));
  return true;
 }
 if(focused&&ctrl&&selectAll&&(key=='C'||key=='X')){
  if(copyText(query)&&key=='X'){query.clear();cursor=0;changed();}
  return true;
 }
 if(ctrl&&(key=='F'||key=='L')){if(!grid){grid=true;filter();motion.begin(1,1,210);}focus();return true;}
 if(ctrl&&key=='V'){
  if(OpenClipboard(ov)){
   auto h=GetClipboardData(CF_UNICODETEXT);wstring snippet;
   if(h)if(auto data=static_cast<const wchar_t*>(GlobalLock(h))){
    size_t n=min<size_t>(100,GlobalSize(h)/sizeof(wchar_t));
    for(size_t i=0;i<n&&data[i]>=32;i++)snippet+=data[i];
    GlobalUnlock(h);
   }
   CloseClipboard();insert(snippet);
  }
  return true;
 }
 if(!focused)return false;
 cursor=min(cursor,query.size());
 if(ctrl&&key=='A'){selectAll=!query.empty();wake();return true;}
 if(key==VK_ESCAPE){
  if(!query.empty()){query.clear();cursor=0;changed();}
  else stop();
  return true;
 }
 if(ctrl&&key==VK_BACK){
  size_t start=cursor;
  while(start&&query[start-1]==' ')start=prev(query,start);
  while(start&&query[start-1]!=' ')start=prev(query,start);
  if(selectAll){query.clear();cursor=0;}
  else {query.erase(start,cursor-start);cursor=start;}
  changed();return true;
 }
 if(key==VK_DELETE){
  if(selectAll){query.clear();cursor=0;}
  else{
   size_t end=cursor;
   if(ctrl){
    while(end<query.size()&&query[end]!=' ')end=next(query,end);
    while(end<query.size()&&query[end]==' ')end=next(query,end);
   }else end=next(query,cursor);
   query.erase(cursor,end-cursor);
  }
  changed();return true;
 }
 if(key==VK_HOME)cursor=0;
 else if(key==VK_END)cursor=query.size();
 else if(key==VK_LEFT&&!ctrl)cursor=selectAll?0:prev(query,cursor);
 else if(key==VK_RIGHT&&!ctrl)cursor=selectAll?query.size():next(query,cursor);
 else{
  if(key==VK_UP||key==VK_DOWN||key==VK_NEXT||key==VK_PRIOR)stop();
  return false;
 }
 selectAll=false;wake();return true;
}
void draw(Canvas& c,Box b){
 auto t=palette();float x=b.left+44,sy=b.top,space=max(20.f,width(b)-88);
 float r=skinRadius(20);
 c.fill(b,r,t.field);c.surface(b,r,t.accent,focused?.21f:.095f);
 if(focused){c.fill(pad(b,-5),r+5,t.accent,.17f);c.line(pad(b,-1),r+1,t.accent,2);}
 else if(!query.empty())c.line(b,r,t.accent,1.5f);

 c.glyph(L"\uE721",rect(b.left+8,sy,32,40),16,t.ink);
 hit(Search,0,b);
 if(query.empty()){
  scroll=0;
  c.text(focused?ZL(L"Приложение или = 12 × 5",L"App name or = 12 × 5"):ZL(L"Поиск приложений",L"Search apps"),rect(x+5,sy,space,40),15,t.sub,false,true);
  if(!focused&&space>175)c.text(L"Ctrl F",rect(b.right-61,sy,51,40),12,t.sub,true);
 }else{
  Box clear=rect(b.right-38,sy,35,40);hit(Clear,0,clear);
  c.glyph(L"\uE711",clear,12,t.ink);
 }
 float caret=0;
 if(!query.empty()){
  measure();if(!layout)return;
  cursor=min(cursor,query.size());
  FLOAT y{};DWRITE_HIT_TEST_METRICS m{};
  layout->HitTestTextPosition(UINT32(cursor),FALSE,&caret,&y,&m);
  scroll=clamp(scroll,max(0.f,caret-space+3),max(0.f,caret));
  c.rt->PushAxisAlignedClip(rect(x,sy,space,40),D2D1_ANTIALIAS_MODE_ALIASED);
  if(selectAll){DWRITE_TEXT_METRICS metrics{};layout->GetMetrics(&metrics);c.fill(rect(x-scroll,sy+9,metrics.widthIncludingTrailingWhitespace,22),3,t.accent,.5f);}
  c.rt->DrawTextLayout({x-scroll,sy},layout.Get(),c.color(t.ink));
  c.rt->PopAxisAlignedClip();
 }
 if(focused&&lit&&!selectAll)c.fill(rect(roundf((x+caret-scroll)*c.s)/c.s,sy+10,2,20),1,t.ink);
}
}
