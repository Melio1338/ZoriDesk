#pragma once
namespace Library{
struct Placement{bool favorite=false;wstring folder;};
map<wstring,Placement> index;
vector<wstring> folders;
wstring current,editing,original,source;
bool naming=false;
wstring file(){return settingsPath+L".grid";}
void load(){
 ifstream f(file(),ios::binary);
 auto read=[&](wstring& s){
  unsigned short n=0;if(!f.read((char*)&n,2)||n>16384)return false;
  s.resize(n);return !n||bool(f.read((char*)s.data(),n*2));
 };
 wstring id,name;char flag;
 while(read(id)&&read(name)&&f.get(flag))if(!id.empty())index[id]={flag!=0,name};
}
bool save(){
 auto path=file(),tmp=path+L".tmp";
 ofstream f(tmp,ios::binary|ios::trunc);
 auto write=[&](const wstring& s){unsigned short n=(unsigned short)s.size();f.write((char*)&n,2).write((char*)s.data(),n*2);};
 for(auto& [id,v]:index)if(v.favorite||!v.folder.empty()){
  write(id);write(v.folder);f.put(v.favorite?1:0);
 }
 f.close();return f.good()&&MoveFileExW(tmp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
}
void reset(){current.clear();naming=false;editing.clear();original.clear();source.clear();}
void begin(wstring id,wstring name){source=id;original=editing=name;naming=true;}
}
#include "match.h"
#include "instant.h"
Instant::Answer answer;
vector<int> filtered;
wstring alternateQuery;
vector<wstring> searchNames;
void filter(){
 using namespace Library;
 alternateQuery.clear();
 answer=Instant::solve(query);
 if(answer.kind!=Instant::Kind::None){filtered.clear();page=chosen=0;return;}
 if(!query.empty()){
  if(searchNames.size()!=apps.size()){
   searchNames.clear();searchNames.reserve(apps.size());
   for(auto& a:apps)searchNames.push_back(AppMatch::fold(a.name));
  }
  alternateQuery=AppMatch::search(searchNames,query,[](int i){
   auto it=Library::index.find(apps[i].id);
   return it!=Library::index.end()&&it->second.favorite;
  },filtered);
  page=chosen=0;return;
 }
 filtered.clear();folders.clear();vector<int> rest;
 for(int i=0;i<int(apps.size());++i){
  auto& a=apps[i];auto it=Library::index.find(a.id);
  bool pin=it!=Library::index.end()&&it->second.favorite;
  auto folder=it==Library::index.end()?wstring():it->second.folder;
  if(!folder.empty()&&find(folders.begin(),folders.end(),folder)==folders.end())folders.push_back(folder);
  if(folder!=current&&!(pin&&current.empty()))continue;
  (pin?filtered:rest).push_back(i);
 }
 if(query.empty()&&current.empty())for(int i=0;i<int(folders.size());i++)filtered.push_back(-1-i);
 filtered.insert(filtered.end(),rest.begin(),rest.end());page=chosen=0;
}
namespace Library{
void update(){
 if(!save())tip(ZL(L"Не удалось сохранить сетку",L"Could not save app grid"));
 query.clear();filter();if(filtered.empty()&&!current.empty()){current.clear();filter();}
 InvalidateRect(ov,nullptr,FALSE);
}
void toggleSelectedFavorite(){
 if(chosen<0||chosen>=int(filtered.size()))return;
 int i=filtered[chosen];
 if(i<0||i>=int(apps.size())||apps[i].id.empty())return;
 auto& entry=index[apps[i].id];entry.favorite=!entry.favorite;
 if(!save()){entry.favorite=!entry.favorite;tip(ZL(L"Не удалось сохранить сетку",L"Could not save app grid"));return;}
 bool on=entry.favorite;
 filter();
 auto found=find(filtered.begin(),filtered.end(),i);
 if(found!=filtered.end()){chosen=int(found-filtered.begin());page=chosen/max(1,capacity);}
 tip(on?ZL(L"Закреплено в меню приложений",L"Pinned in applications"):ZL(L"Откреплено в меню приложений",L"Unpinned in applications"));
}
void finish(){
 while(!editing.empty()&&editing.back()==' ')editing.pop_back();
 if(editing.empty())return;
 if(original.empty())index[source].folder=editing;
 else{
  for(auto& [id,v]:index)if(v.folder==original)v.folder=editing;
  if(current==original)current=editing;
 }
 naming=false;update();
}
void open(int i){current=i<0?folders[-1-i]:L"";query.clear();filter();InvalidateRect(ov,nullptr,FALSE);}
void draw(int idx,Box b,float cx,float cy,float sz){
 auto t=palette();auto& c=screen;
 bool folder=idx<0;
 auto label=folder?folders[-1-idx]:apps[idx].name;
 if(folder){
  c.fill(rect(cx-sz/2,cy-sz/2,sz,sz),skinRadius(sz*.27f),t.card);
  c.surface(rect(cx-sz/2,cy-sz/2,sz,sz),skinRadius(sz*.27f),t.accent,.22f);
  int j=0;
  for(int id=0;id<int(apps.size())&&j<4;id++){
   auto f=index.find(apps[id].id);if(f==index.end()||f->second.folder!=label)continue;
   float r=sz*.35f;
   drawIcon(apps[id],rect(cx+((j%2)*.43f-.39f)*sz,cy+((j/2)*.43f-.39f)*sz,r,r));j++;
  }
 }else{
  drawIcon(apps[idx],rect(cx-sz/2,cy-sz/2,sz,sz));
  auto it=index.find(apps[idx].id);
  if(it!=index.end()&&it->second.favorite){
   auto badge=rect(cx+sz*.27f,cy-sz*.58f,22,22);
   c.fill(badge,11,t.accent);c.glyph(L"\uE718",badge,12,accentInk(t.accent));
  }
 }
 if(prefs.skin==2){c.text(label,rect(b.left+sz+28,b.top,width(b)-sz-38,height(b)),14,palette().ink,true,true);hit(folder?Folder:Program,idx,b);return;}
 Box text=rect(b.left+4,cy+sz/2+3,width(b)-8,22);
 bool blur=prefs.skin<2&&prefs.blur&&!c.frame.pixels.empty();
 if(blur)c.text(label,rect(text.left,text.top+1,width(text),22),13,0x141414);
 c.text(label,text,13,blur?0xffffff:t.ink,folder);hit(folder?Folder:Program,idx,b);
}
}
