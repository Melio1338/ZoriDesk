#include "../../src/match.h"
#include <cassert>
#include <cstdio>
using namespace std;
int main(){
 vector<wstring> names={L"Telegram Desktop",L"Telegram",L"Блокнот",L"Visual Studio Code",
 L"Studio",L"Code Visual",L"Pin Studio",L"Проводник",L"Steam",L"Steam Beta"};
 for(auto& name:names)name=AppMatch::fold(name);
 vector<int> out;
 auto check=[&](const wchar_t* text,vector<int> expected,const wchar_t* hint=L""){
  auto alt=AppMatch::search(names,text,[](int i){return i==0||i==9;},out);
  assert(out==expected&&alt==hint);
 };
 check(L"ЕУДУПКФЬ",{1,0},L"telegram");
 check(L"  TELEGRAM ",{1,0});
 check(L",kjryjn",{2},L"блокнот");
 check(L"ghjdjlybr",{7},L"проводник");
 check(L"пров",{7});
 check(L" Code   VIS ",{5,3});
 check(L"studio",{4,3,6});
 check(L"eam",{9,8});
 check(L"аBC",{});
 check(L"   ",{});
 check(L"zzzzz",{});
 names.push_back(L"еудупкфь");check(L"еудупкфь",{10});
 assert(AppMatch::alternate(L"ёйцукенгшщзхъфывапролджэячсмитьбю.")==L"`qwertyuiop[]asdfghjkl;'zxcvbnm,./");
 puts("PASS: RU/EN including punctuation, stable ranking, pins, multiple terms, whitespace, direct match precedence");
}
