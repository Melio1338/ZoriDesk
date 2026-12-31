#pragma once
#include <string>
#include <cmath>
#include <charconv>

namespace Instant {
struct Parser {
 const std::wstring& input;
 size_t pos=1;
 bool ok=true,zero=false;
 bool take(wchar_t x){
  while(pos<input.size()&&input[pos]==' ')++pos;
  if(pos==input.size()||input[pos]!=x)return false;
  ++pos;return true;
 }
 double atom(){
  int sign=1;
  while(take('+')||take('-')||take(L'−'))if(input[pos-1]!='+')sign=-sign;
  double value=0;
  if(take('(')){value=sum();if(!take(')'))ok=false;}
  else{
   bool digits=false;
   double scale=1;
   while(pos<input.size()){
    auto ch=input[pos];
    if(ch>='0'&&ch<='9'){
     value=value*10+int(ch-'0');if(scale!=1)scale*=10;
     digits=true;
    }else if((ch=='.'||ch==',')&&scale==1)scale=10;
    else break;
    ++pos;
   }
   if(!digits)ok=false;
   if(scale!=1)value/=scale/10;
  }
  if(take('%'))value/=100;
  return sign*value;
 }
 double product(){
  auto v=atom();
  while(ok){
   if(take('*')||take(L'×'))v*=atom();
   else if(take('/')||take(L'÷')){
    auto b=atom();if(!ok)break;
    if(b==0){ok=false;zero=true;break;}
    v/=b;
   }else break;
  }
  return v;
 }
 double sum(){
  auto v=product();
  while(ok){
   if(take('+'))v+=product();
   else if(take('-')||take(L'−'))v-=product();
   else break;
  }
  return v;
 }
};
enum class Kind { None,Incomplete,Zero,Result };
struct Answer {Kind kind=Kind::None;std::wstring value;};
inline Answer solve(const std::wstring& input){
 if(input.empty()||input[0]!='=')return {};
 if(input.size()>100)return {Kind::Incomplete,{}};
 Parser p{input};
 double v=p.sum();
 if(p.zero)return {Kind::Zero,{}};
 if(!p.ok||p.pos!=input.size()||!std::isfinite(v))return {Kind::Incomplete,{}};
 char text[64];
 auto end=std::to_chars(text,text+64,v==0?0:v,std::chars_format::general,13);
 if(end.ec!=std::errc())return {Kind::Incomplete,{}};
 return {Kind::Result,std::wstring(text,end.ptr)};
}
}
