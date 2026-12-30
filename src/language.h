#pragma once
#include <cstddef>
// Only program-owned labels use this selector. Application names, notes,
// window titles and other user content never pass through a dictionary.
inline bool englishUI=false;
inline const wchar_t* ZL(const wchar_t* ru,const wchar_t* en){return englishUI?en:ru;}
template<std::size_t N>struct LabelSet{
 const wchar_t* ru[N];
 const wchar_t* en[N];
 const wchar_t* operator[](std::size_t i)const{return ZL(ru[i],en[i]);}
};
