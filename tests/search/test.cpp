#include "../../src/match.h"
#include <cassert>
#include "../../src/instant.h"
#include <cstdio>
using namespace std;
int main(){
 using namespace Instant;
 assert(solve(L"42").kind==Kind::None);
 assert(solve(L"=12 + 3*4").value==L"24");
 assert(solve(L"= (120 + 30) × 15%").value==L"22.5");
 assert(solve(L"=-(2,5 - .25) ÷ 3").value==L"-0.75");
 assert(solve(L"= 1 / (2-2)").kind==Kind::Zero);
 assert(solve(L"=-0.0").value==L"0");
 assert(solve(L"=0.1+0.2").value==L"0.3");
 for(auto s:{L"=",L"=2..5",L"=1 2",L"=(1+",L"=2/",L"=() ",L"=)",L"=abc"})assert(solve(s).kind==Kind::Incomplete);
 assert(solve(L"="+wstring(101,L'(')).kind==Kind::Incomplete);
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
 check(L"vsc",{3});check(L"мыс",{3},L"vsc");
 check(L"eam",{9,8});
 check(L"аBC",{});
 check(L"   ",{});
 check(L"zzzzz",{});
 names.push_back(L"еудупкфь");check(L"еудупкфь",{10});
 assert(AppMatch::alternate(L"ёйцукенгшщзхъфывапролджэячсмитьбю.")==L"`qwertyuiop[]asdfghjkl;'zxcvbnm,./");
 puts("PASS: RU/EN including punctuation, stable ranking, pins, multiple terms, whitespace, direct match precedence");
}
