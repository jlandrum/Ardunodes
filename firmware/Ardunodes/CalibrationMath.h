#pragma once
#include "Screen.h"
// Inset targets are extrapolated to the full pixel extent, including reversed axes.
inline int16_t calibrationEdge(long a,long b,int inset,int extent,bool far) {
  const int distance=extent-1-2*inset;
  if(distance<=0) return 0;
  return far ? b+(b-a)*inset/distance : a-(b-a)*inset/distance;
}
inline Calibration calibrationFromCorners(const Touch (&points)[4],int inset,int w,int h) {
  const long left=(long(points[0].x)+points[3].x)/2;
  const long right=(long(points[1].x)+points[2].x)/2;
  const long top=(long(points[0].y)+points[1].y)/2;
  const long bottom=(long(points[2].y)+points[3].y)/2;
  return {calibrationEdge(left,right,inset,w,false),calibrationEdge(left,right,inset,w,true),
          calibrationEdge(top,bottom,inset,h,false),calibrationEdge(top,bottom,inset,h,true)};
}
