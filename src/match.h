#pragma once
#include <string>
#include <vector>
#include <algorithm>
#include <windows.h>
namespace AppMatch{
using std::wstring;
inline wstring fold(wstring s){
 if(!s.empty())CharLowerBuffW(s.data(),DWORD(s.size()));
 return s;
}
inline wstring alternate(wstring s){
 static const wstring en=L"`qwertyuiop[]asdfghjkl;'zxcvbnm,./";
 static const wstring ru=L"ёйцукенгшщзхъфывапролджэячсмитьбю.";
 bool english=false,russian=false;
 for(auto c:s){
  english|=c>=L'a'&&c<=L'z';
  russian|=(c>=L'а'&&c<=L'я')||c==L'ё';
 }
 if(english==russian)return {};
 auto& src=english?en:ru;auto& dst=english?ru:en;
 for(auto& c:s){auto i=src.find(c);if(i!=wstring::npos)c=dst[i];}
 return s;
}
struct Plan{
 wstring phrase;
 std::vector<wstring> words;
 explicit Plan(const wstring& input){
  auto s=fold(input);
  for(size_t i=0;i<s.size();){
   i=s.find_first_not_of(L" \t",i);if(i==wstring::npos)break;
   auto j=s.find_first_of(L" \t",i);
   if(!phrase.empty())phrase+=L' ';
   words.push_back(s.substr(i,j-i));phrase+=words.back();
   if(j==wstring::npos)break;
   i=j;
  }
 }
 int rank(const wstring& name)const{
  if(phrase.empty())return -1;
  auto pos=name.find(phrase);
  if(pos==0)return phrase.size()==name.size()?0:1;
  if(pos!=wstring::npos)return wcschr(L" -._(",name[pos-1])?2:3;
  if(words.size()<2)return -1;
  for(auto& token:words)if(name.find(token)==wstring::npos)return -1;
  return 4;
 }
};
struct Result {int score,index;};
template<class Pin>
inline wstring search(const std::vector<wstring>& names,const wstring& query,Pin pinned,std::vector<int>& out){
 Plan direct(query);out.clear();
 if(direct.phrase.empty())return {};
 std::vector<Result> matches;
 auto collect=[&](const Plan& plan){
  for(int i=0;i<int(names.size());++i){
   int r=plan.rank(names[i]);
   if(r>=0)matches.push_back({r*2+(pinned(i)?0:1),i});
  }
 };
 collect(direct);
 // Initials are a fallback, so existing exact matches keep their ranking.
 auto initials=[&](const Plan& plan){
  if(!matches.empty()||plan.words.size()!=1||plan.phrase.size()<2||plan.phrase.size()>8)return;
  for(int i=0;i<int(names.size());i++){
   size_t j=0;bool first=true;
   for(auto ch:names[i]){
    if(wcschr(L" -._(",ch)){first=true;continue;}
    if(first){
     if(ch!=plan.phrase[j])break;
     if(++j==plan.phrase.size()){matches.push_back({pinned(i)?10:11,i});break;}
    }
    first=false;
   }
  }
 };
 wstring hint;
 if(matches.empty()){
  auto alt=alternate(direct.phrase);
  if(!alt.empty()){collect(Plan(alt));if(!matches.empty())hint=alt;}
 }
 initials(direct);
 if(matches.empty()){
  auto alt=alternate(direct.phrase);
  if(!alt.empty()){initials(Plan(alt));if(!matches.empty())hint=alt;}
 }
 std::stable_sort(matches.begin(),matches.end(),[](auto a,auto b){return a.score<b.score;});
 for(auto v:matches)out.push_back(v.index);
 return hint;
}
}
