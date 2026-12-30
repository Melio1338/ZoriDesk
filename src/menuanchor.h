#pragma once
#include <algorithm>
namespace MenuAnchor {
// All coordinates are physical pixels in the monitor's work area.
inline int left(int anchor,int width,int start,int end,int margin,bool center){
 int low=start+margin,high=std::max(low,end-width-margin);
 return std::clamp(anchor-(center?width/2:0),low,high);
}
inline int top(int anchor,int height,int start,int end,int gap,bool widget){
 int desired=widget?anchor+gap:anchor+height>end?anchor-height:anchor;
 return std::clamp(desired,start+4,std::max(start+4,end-height-4));
}
}
