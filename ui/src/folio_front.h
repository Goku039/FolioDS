#pragma once
#include "../rnds/RndsUI.h"
#include "../third_party/stb_image.h"
#include <algorithm>
#include <cmath>
namespace banana::folio {
// Only invoked by the Classic rail's image worker. Reuse the original
// scan in the TF1 cache so other views and future themes keep the source.
inline rnds::Bitmap matteShell(int w,int h) {
 static const unsigned char png[]={
#include "folio_matte.inc"
 };
 static const auto shell=[](){
   rnds::Bitmap b;
   int x,y,n;
   auto px=stbi_load_from_memory(png,sizeof png,&x,&y,&n,4);
   if(px) {
     b.w=x;b.h=y;b.px.assign(px,px+4*x*y);stbi_image_free(px);
   }
   return b;
 }();
 if(shell.empty())return {};
 // One device scale per process. The fallback handles custom layout sizes.
 static const auto sized=rnds::resize(shell,w,h);
 if(sized.w==w && sized.h==h)return sized;
 return rnds::resize(shell,w,h);
}
inline rnds::Bitmap matteFront(const rnds::Bitmap& b,int w,int h) {
 if(b.empty()||b.alpha||b.w<100||b.h<100||w<32||h<32)return rnds::resize(b,w,h);
 // Use the median of nine scan lines to ignore stray dust and the corners.
 auto edge=[&](bool vertical,bool reverse) {
   int length=vertical?b.h:b.w, extent=vertical?b.w:b.h;
   int samples[9];
   for(int k=0;k<9;++k) {
     int pos=extent*(30+k*5)/100, offset=0;
     for(;offset<length/4;++offset) {
       int d=reverse?length-1-offset:offset;
       auto q=&b.px[((vertical?d:pos)*b.w+(vertical?pos:d))*4];
       if(q[3]>128 && std::min({q[0],q[1],q[2]})<182)break;
     }
     samples[k]=offset;
   }
   std::sort(samples,samples+9);
   return samples[4]==length/4?0:samples[4];
 };
 int l=edge(false,false),t=edge(true,false);
 int cw=b.w-l-edge(false,true), ch=b.h-t-edge(true,true);
 if(cw*100<ch*76 || cw*100>ch*115)return rnds::resize(b,w,h);
 auto out=matteShell(w,h);
 if(out.empty())return rnds::resize(b,w,h);
 // The entire sticker, including system banner and serial number.
 int x=std::lround(w*29./304),y=std::lround(h*18./330);
 int W=w-2*x,H=std::lround(h*290./330)-y;
 int left=std::lround(cw*.097),right=cw-left;
 // Photos on white often have an off-centre sticker. Locate the white
 // header at both ends independently. Leave dark labels on the safe fit.
 auto inset=[&](int dir) {
   int samples[7];
   for(int i=0;i<7;i++) {
     int j=(i+9)*ch/100, n=0;
     for(int u=cw*5/100;u<cw*16/100;u++){
       auto q=&b.px[((t+j)*b.w+l+(dir>0?u:cw-1-u))*4];
       if(q[3]>220 && std::min({q[0],q[1],q[2]})>186)++n;else n=0;
       if(n>=3){n=u-1;break;}
     }
     samples[i]=n;
   }
   std::sort(samples,samples+7);
   return samples[5]-samples[1]<=cw/80?samples[3]:0;
 };
 if(cw*100<b.w*92 || ch*100<b.h*92) {
   int a=inset(1),z=inset(-1);
   if(a>=cw*.06 && z>=cw*.06 && a+z<cw*.26) {left=a;right=cw-z;}
 }
 auto sticker=rnds::resize(rnds::crop(b,l+left,t+std::lround(ch*.054),
                                     right-left,std::lround(ch*.829)),W,H);
 if(sticker.empty())return rnds::resize(b,w,h);
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){
    float u=i+.5f,v=j+.5f,r=W*.04f;
    float coverage;
    if(u<W/2 && v>H/2)coverage=.5f+.7071f*(u+H-v-W*.075f);
    else {
      float dx=std::max(0.f,r-std::min(u,W-u)),dy=std::max(0.f,r-std::min(v,H-v));
      coverage=r+.5f-std::sqrt(dx*dx+dy*dy);
    }
    auto &a=sticker.px[(j*W+i)*4+3];
    a=std::lround(a*std::clamp(coverage,0.f,1.f));
 }
 rnds::blit(out,sticker,x,y);
 return out;
}
}
