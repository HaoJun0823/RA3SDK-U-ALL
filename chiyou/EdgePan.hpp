// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <stdint.h>
namespace cy {
struct EdgePan {
    enum { Left=1, Right=2, Up=4, Down=8 };
    static unsigned sample(int x,int y,int w,int h,int margin,bool gameplay,bool foreground,bool freeCursor){
        if(!gameplay||!foreground||freeCursor||w<64||h<64||x<0||y<0||x>=w||y>=h)return 0;
        return (x<margin?Left:x>=w-margin?Right:0)|(y<margin?Up:y>=h-margin?Down:0);
    }
    static float phase(float end,unsigned count,unsigned i){
        return end-0.5f*float(count-1-i)/float(count);
    }
    struct Box {int x,y,w,h;};
    static Box center(int left,int top,int width,int height,int w,int h){
        return {left+(width-w)/2,top+(height-h)/2,w,h};
    }
    static int snap(int p,int extent,int margin){
        if(p<0||p>=extent)return p;
        return p<margin?0:p>=extent-margin?extent-1:p;
    }
};
}
