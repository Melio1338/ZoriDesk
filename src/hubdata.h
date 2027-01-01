#pragma once
#include <string>
#include <vector>
#include <atomic>
#include <algorithm>
namespace Hub {
struct Row {
 std::wstring name,detail;
};
struct Result {
 std::vector<Row> rows;
 std::atomic<bool> ready{false},cancel{false};
 int status=0;
};
void windowsFeed(Result& out,bool clipboard);
inline bool match(const Row& r,const std::wstring& q){
 auto has=[&](const std::wstring& s){return !s.empty()&&FindNLSStringEx(LOCALE_NAME_INVARIANT,FIND_FROMSTART|NORM_IGNORECASE,s.c_str(),-1,q.c_str(),-1,nullptr,nullptr,nullptr,0)>=0;};
 return q.empty()||has(r.name)||has(r.detail);
}
}
