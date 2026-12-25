#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
namespace el {
struct Params { float predelay=20, decay=1.8f, mix=25, tone=50, width=100, size=50, diffusion=70, density=70, damping=40, lowcut=150, highcut=10000, early=40; };
struct Line {
    std::vector<float> b; int w=0;
    void prepare(int n){ b.assign((size_t)n+4,0.f); w=0; }
    void push(float x){ b[(size_t)w]=x; if(++w==(int)b.size()) w=0; }
    float read(float d) const { int n=(int)b.size(); float p=(float)w-std::clamp(d,1.f,(float)n-2); if(p<0)p+=(float)n;
        int i=(int)p; float f=p-(float)i; if(i>=n)i-=n; return b[(size_t)i]+f*(b[(size_t)((i+1)%n)]-b[(size_t)i]); }
    float allpass(float x,float d,float g){ float z=read(d), v=x+g*z; push(v); return z-g*v; }
};
class Reverb {
public:
    void prepare(double rate){ sr=(float)rate; k=1.f-std::exp(-1.f/(0.05f*sr));
        for(auto& p:pre) p.prepare((int)(sr*0.3f));
        for(auto& c:ap) for(auto& a:c) a.prepare((int)(sr*0.02f));
        for(auto& l:fdn) l.prepare((int)(sr*0.12f));
        for(int i=0;i<8;++i) lp[i]=0; hp[0]=hp[1]=hc[0]=hc[1]=0; phase=0; cur=tgt; }
    void set(const Params& p){ tgt=p; }
    void process(float& L,float& R){
        smooth();
        const float ms=sr*0.001f, size=0.4f+cur.size*0.012f, dry[2]={L,R};
        const float cut=std::min(cur.highcut*std::pow(2.f,(cur.tone-50)/25.f), sr*0.45f);
        const float a=1-std::exp(-6.2832f*cut/sr), h=1-std::exp(-6.2832f*cur.lowcut/sr);
        const float g=cur.diffusion*0.0072f;
        float in[2], er[2];
        static const float tap[2][5]={{7.1f,13.9f,21.3f,31.7f,43.1f},{8.3f,15.7f,24.1f,34.9f,47.3f}};
        static const float apt[4]={4.77f,3.59f,12.73f,9.31f};
        for(int c=0;c<2;++c){
            hc[c]+=a*(dry[c]-hc[c]); hp[c]+=h*(hc[c]-hp[c]); pre[c].push(hc[c]-hp[c]);
            const float d=1+cur.predelay*ms; float x=pre[c].read(d), e=0, gain=0.5f;
            for(int t=0;t<5;++t){ e+=gain*pre[c].read(d+tap[c][t]*size*ms); gain*=0.78f; }
            er[c]=e*0.6f;
            for(int s=0;s<4;++s) x=ap[c][s].allpass(x,apt[s]*ms*(c?1.07f:1.f),s<2?g:g*cur.density*0.01f);
            in[c]=x;
        }
        static const float len[8]={29.7f,37.1f,41.1f,43.7f,53.3f,61.7f,71.9f,79.3f};
        phase+=0.6f/sr; if(phase>1)phase-=1;
        const float damp=cur.damping*0.0085f;
        float y[8], sum=0;
        for(int i=0;i<8;++i){
            const float mod=std::sin(6.2832f*(phase+(float)i*0.125f))*0.12f*ms;
            const float d=len[i]*size*ms+mod;
            const float x=fdn[i].read(d);
            lp[i]+=(1-damp)*(x-lp[i]);
            y[i]=lp[i]*std::pow(10.f,-3.f*d/(cur.decay*sr)); sum+=y[i];
        }
        float wl=0,wr=0;
        for(int i=0;i<8;++i){
            fdn[i].push(y[i]-0.25f*sum+in[i&1]*0.5f+1e-18f);
            wl+=(i&2?-y[i]:y[i]); wr+=((i+1)&2?-y[i]:y[i]);
        }
        const float e=cur.early*0.01f;
        wl=er[0]*e+wl*0.35f*(1-0.5f*e); wr=er[1]*e+wr*0.35f*(1-0.5f*e);
        const float mid=0.5f*(wl+wr), side=0.5f*(wl-wr)*cur.width*0.01f;
        const float m=cur.mix*0.01f*1.5708f, dg=std::cos(m), wg=std::sin(m);
        L=dry[0]*dg+(mid+side)*wg; R=dry[1]*dg+(mid-side)*wg;
    }
private:
    void smooth(){
        auto s=[this](float& c,float t){ c+=k*(t-c); };
        s(cur.predelay,tgt.predelay); s(cur.decay,tgt.decay); s(cur.mix,tgt.mix); s(cur.tone,tgt.tone);
        s(cur.width,tgt.width); s(cur.size,tgt.size); s(cur.diffusion,tgt.diffusion); s(cur.density,tgt.density);
        s(cur.damping,tgt.damping); s(cur.lowcut,tgt.lowcut); s(cur.highcut,tgt.highcut); s(cur.early,tgt.early);
    }
    float sr=44100,k=0.001f,phase=0,lp[8]{},hp[2]{},hc[2]{};
    Params tgt,cur; Line pre[2],ap[2][4],fdn[8];
};
}
