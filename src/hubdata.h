#pragma once
#include <string>
#include <vector>
#include <atomic>
#include <algorithm>
namespace Hub {
struct Row {
 std::wstring name,detail,path;
 bool dir=false;
 unsigned long long bytes=0;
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
inline std::wstring join(std::wstring base,const std::wstring& name){
 if(!base.empty()&&base.back()!=L'\\')base+=L'\\';
 return base+name;
}
inline std::wstring parent(std::wstring dir){
 while(dir.size()>3&&dir.back()==L'\\')dir.pop_back();
 auto p=dir.find_last_of(L'\\');
 if(dir.size()<=3||p==std::wstring::npos)return {};
 return dir.substr(0,p==2?3:p);
}
extern "C" int zori_list(const wchar_t*,size_t,void*,bool(*)(void*,const wchar_t*,size_t,bool,unsigned long long));
inline void list(Result& out,const std::wstring& path){
 using namespace std;
 struct Context{Result& out;const wstring& path;bool failed=false;} ctx{out,path};
 out.status=zori_list(path.data(),path.size(),&ctx,[](void* p,const wchar_t* name,size_t len,bool dir,ULONGLONG n)->bool{
  auto& c=*static_cast<Context*>(p);
  if(c.out.cancel)return false;
  try{
   wstring file(name,len);
   wstring size=dir?L"":n>=1048576?to_wstring(n/1048576)+L" MB":n>=1024?to_wstring(n/1024)+L" KB":to_wstring(n)+L" B";
   c.out.rows.push_back({file,size,join(c.path,file),dir,n});
   return true;
  }catch(...){c.failed=true;return false;}
 });
 if(ctx.failed)out.status=1;
 if(!out.cancel)sort(out.rows.begin(),out.rows.end(),[](auto& a,auto& b){
  return a.dir!=b.dir?a.dir:_wcsicmp(a.name.c_str(),b.name.c_str())<0;
 });
}
}
