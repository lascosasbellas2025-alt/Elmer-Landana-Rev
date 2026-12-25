#include "../src/Presets.h"
#include <cstdio>
#include <cstdlib>
int main(){
    int bad=0;
    for(float sr:{44100.f,96000.f}) for(auto& pr:presets){
        el::Reverb r; r.set(pr.p); r.prepare(sr); float peak=0, early=0, late=0;
        for(int i=0;i<(int)(sr*20);++i){
            float l=i<sr/10?(std::rand()/(float)RAND_MAX-0.5f):0, x=l; r.process(l,x);
            if(!std::isfinite(l)||!std::isfinite(x)) ++bad;
            peak=std::fmax(peak,std::fabs(l));
            if(i>sr/10&&i<sr) early+=l*l; if(i>sr*19) late+=l*l;
        }
        if(peak>2||late>early*0.01f){ ++bad; std::printf("FALLA %s pico %f\n",pr.name,peak); }
    }
    std::printf("%d presets, fallos: %d\n",numPresets,bad); return bad!=0;
}
