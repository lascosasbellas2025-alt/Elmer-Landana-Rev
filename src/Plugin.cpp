#include <juce_audio_utils/juce_audio_utils.h>
#include <BinaryData.h>
#include "Presets.h"
using namespace juce;
static const char* ids[12]={"predelay","decay","mix","tone","width","size","diffusion","density","damping","lowcut","highcut","early"};
static const char* names[12]={"Pre Delay","Decay","Mix","Tone","Width","Size","Diffusion","Density","Damping","Low Cut","High Cut","Early Reflections"};
static const float lo[12]={0,0.2f,0,0,0,0,0,0,0,20,1000,0}, hi[12]={200,15,100,100,200,100,100,100,100,1000,20000,100};
static float* field(el::Params& p,int i){ float* f[12]={&p.predelay,&p.decay,&p.mix,&p.tone,&p.width,&p.size,&p.diffusion,&p.density,&p.damping,&p.lowcut,&p.highcut,&p.early}; return f[i]; }
static AudioProcessorValueTreeState::ParameterLayout layout(){
    AudioProcessorValueTreeState::ParameterLayout l; el::Params d=presets[0].p;
    for(int i=0;i<12;++i){ NormalisableRange<float> r(lo[i],hi[i],0.01f); if(i==1||i==9||i==10) r.setSkewForCentre(std::sqrt(lo[i]*hi[i]));
        l.add(std::make_unique<AudioParameterFloat>(ParameterID{ids[i],1},names[i],r,*field(d,i))); }
    return l;
}
struct Proc : AudioProcessor {
    AudioProcessorValueTreeState state{*this,nullptr,"state",layout()};
    std::atomic<float>* raw[12]; el::Reverb reverb; std::atomic<float> in{0},out{0}; int program=0;
    Proc():AudioProcessor(BusesProperties().withInput("In",AudioChannelSet::stereo()).withOutput("Out",AudioChannelSet::stereo())){
        for(int i=0;i<12;++i) raw[i]=state.getRawParameterValue(ids[i]); }
    el::Params read(){ el::Params p; for(int i=0;i<12;++i)*field(p,i)=raw[i]->load(); return p; }
    void prepareToPlay(double sr,int) override { reverb.set(read()); reverb.prepare(sr); }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        auto i=b.getMainInputChannelSet(), o=b.getMainOutputChannelSet();
        return (i==AudioChannelSet::mono()||i==AudioChannelSet::stereo()) && (o==AudioChannelSet::stereo()||(o==i)); }
    void processBlock(AudioBuffer<float>& b,MidiBuffer&) override {
        ScopedNoDenormals nd; const int n=b.getNumSamples(), ni=getTotalNumInputChannels(), no=getTotalNumOutputChannels();
        reverb.set(read()); float pi=0,po=0;
        auto* L=b.getWritePointer(0); auto* R=no>1?b.getWritePointer(1):nullptr;
        for(int s=0;s<n;++s){
            float l=L[s], r=ni>1?R[s]:l; pi=jmax(pi,std::abs(l),std::abs(r));
            reverb.process(l,r);
            if(R){ L[s]=l; R[s]=r; } else L[s]=0.5f*(l+r);
            po=jmax(po,std::abs(l),std::abs(r));
        }
        in=jmax(in.load(),pi); out=jmax(out.load(),po);
    }
    void load(int i){ program=(i+numPresets)%numPresets; el::Params p=presets[program].p;
        for(int k=0;k<12;++k){ auto* a=state.getParameter(ids[k]); a->beginChangeGesture(); a->setValueNotifyingHost(a->convertTo0to1(*field(p,k))); a->endChangeGesture(); } }
    const String getName() const override { return "ELMER LANDANA REV"; }
    bool acceptsMidi() const override { return false; }  bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 15.0; }
    int getNumPrograms() override { return numPresets; } int getCurrentProgram() override { return program; }
    void setCurrentProgram(int i) override { if(i!=program) load(i); }
    const String getProgramName(int i) override { return presets[jlimit(0,numPresets-1,i)].name; }
    void changeProgramName(int,const String&) override {}
    bool hasEditor() const override { return true; } AudioProcessorEditor* createEditor() override;
    void getStateInformation(MemoryBlock& m) override { auto t=state.copyState(); t.setProperty("program",program,nullptr); if(auto x=t.createXml()) copyXmlToBinary(*x,m); }
    void setStateInformation(const void* d,int n) override { if(auto x=getXmlFromBinary(d,n)){ auto t=ValueTree::fromXml(*x); if(t.hasType("state")){ program=jlimit(0,numPresets-1,(int)t.getProperty("program",0)); state.replaceState(t); } } }
};
// Todo se dibuja en coordenadas de la imagen de referencia (1536x1024)
struct Knob : Slider {
    float capR,ringR;
    Knob(float c,float r):capR(c),ringR(r){ setSliderStyle(RotaryHorizontalVerticalDrag); setTextBoxStyle(NoTextBox,true,0,0); }
    bool hitTest(int x,int y) override { return getLocalBounds().toFloat().getCentre().getDistanceFrom({(float)x,(float)y})<ringR+8; }
    void paint(Graphics& g) override {
        auto c=getLocalBounds().toFloat().getCentre(); const float v=(float)valueToProportionOfLength(getValue());
        const float a0=-2.35f, a=a0+v*4.7f;
        Path back,lit; back.addCentredArc(c.x,c.y,ringR,ringR,0,a0,a0+4.7f,true); lit.addCentredArc(c.x,c.y,ringR,ringR,0,a0,a,true);
        g.setColour(Colour(0xffc9a45c)); g.strokePath(back,PathStrokeType(8));
        g.setColour(Colour(0x55ffd45a)); g.strokePath(lit,PathStrokeType(15));
        g.setColour(Colour(0xfffff0a8)); g.strokePath(lit,PathStrokeType(7));
        auto cap=Rectangle<float>(capR*2,capR*2).withCentre(c);
        g.setGradientFill(ColourGradient(Colour(0xfffffefb),cap.getX(),cap.getY(),Colour(0xffded7d0),cap.getRight(),cap.getBottom(),false)); g.fillEllipse(cap);
        g.setColour(Colour(0xff32200f)); g.drawLine({c.getPointOnCircumference(capR*0.52f,a),c.getPointOnCircumference(capR*0.86f,a)},capR*0.14f);
        g.setFont(FontOptions(capR>70?30.f:20.f,Font::bold));
        g.drawText(getTextFromValue(getValue()),cap.withSizeKeepingCentre(capR*2,34).translated(0,capR*0.28f),Justification::centred);
    }
};
struct Canvas : Component, Timer {
    Proc& p; Image bg=ImageCache::getFromMemory(BinaryData::ui_png,BinaryData::ui_pngSize), off=ImageCache::getFromMemory(BinaryData::vocal_off_png,BinaryData::vocal_off_pngSize);
    Knob k[5]{{64,73},{64,73},{105,119},{64,73},{64,73}};
    std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> att[5];
    float li=0,lo_=0;
    const Rectangle<int> prev{335,413,78,65}, box{442,410,653,72}, next{1123,413,78,65};
    const Rectangle<int> mode[6]{{181,838,184,106},{382,838,184,106},{580,838,184,106},{778,838,184,106},{979,838,184,106},{1178,838,184,106}};
    Canvas(Proc& pr):p(pr){
        const Point<int> at[5]={{274,638},{495,638},{767,640},{1048,638},{1267,638}};
        for(int i=0;i<5;++i){ addAndMakeVisible(k[i]); const int s=i==2?270:170; k[i].setBounds(Rectangle<int>(s,s).withCentre(at[i]));
            att[i]=std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(p.state,ids[i],k[i]);
            k[i].textFromValueFunction=[i](double v){ return i==1?String(v,1)+" s":String(roundToInt(v))+(i==0?" ms":"%"); };
            k[i].setDoubleClickReturnValue(true,p.state.getParameter(ids[i])->convertFrom0to1(p.state.getParameter(ids[i])->getDefaultValue())); }
        setSize(1536,1024); startTimerHz(30);
    }
    void timerCallback() override { li=jmax(li*0.85f,p.in.exchange(0)); lo_=jmax(lo_*0.85f,p.out.exchange(0)); repaint(); }
    void meter(Graphics& g,int x,float peak){
        const int lit=jlimit(0,12,roundToInt((Decibels::gainToDecibels(peak,-60.f)+60)/5));
        for(int i=0;i<12;++i){ g.setColour(i<lit?Colour(0xffffe35c):Colour(0xffaea297)); g.fillRect(x,759-i*22,29,16); } }
    void paint(Graphics& g) override {
        g.drawImageAt(bg,0,0);
        g.setColour(Colour(0xfff1ece8)); g.fillRect(86,510,37,273); g.fillRect(1413,510,37,273);
        meter(g,90,li); meter(g,1417,lo_);
        g.setColour(Colour(0xfff1ece8)); g.fillRect(470,423,540,46); g.setColour(Colour(0xff32200f)); g.setFont(FontOptions(32.f,Font::bold));
        g.drawText(presets[p.program].name,470,423,540,46,Justification::centred);
        g.drawImageAt(off,181,838);
        auto r=mode[presets[p.program].cat].toFloat().reduced(4);
        g.setColour(Colour(0x45ffd34d)); g.fillRoundedRectangle(r,14);
        g.setColour(Colour(0x66ffd34d)); g.drawRoundedRectangle(r.expanded(3),16,9);
        g.setColour(Colour(0xfff5c443)); g.drawRoundedRectangle(r,14,4);
    }
    void mouseUp(const MouseEvent& e) override {
        auto at=e.getPosition();
        if(prev.contains(at)) p.load(p.program-1);
        else if(next.contains(at)) p.load(p.program+1);
        else if(box.contains(at)){
            PopupMenu m; const char* cats[6]={"VOCAL","PIANO","GUITAR","KEYS","DRUMS","AMBIENCE"};
            for(int c=0;c<6;++c){ PopupMenu s; for(int i=0;i<numPresets;++i) if(presets[i].cat==c) s.addItem(i+1,presets[i].name,true,i==p.program); m.addSubMenu(cats[c],s); }
            m.showMenuAsync(PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(box)),
                [safe=SafePointer<Canvas>(this)](int r){ if(safe!=nullptr && r>0) safe->p.load(r-1); });
        }
        else for(int c=0;c<6;++c) if(mode[c].contains(at)) for(int i=0;i<numPresets;++i) if(presets[i].cat==c){ p.load(i); break; }
        repaint();
    }
};
struct Editor : AudioProcessorEditor {
    Canvas c;
    Editor(Proc& p):AudioProcessorEditor(p),c(p){ addAndMakeVisible(c); setResizable(true,true); setResizeLimits(750,500,1536,1024); getConstrainer()->setFixedAspectRatio(1.5); setSize(900,600); }
    void resized() override { c.setTransform(AffineTransform::scale((float)getWidth()/1536.f)); }
};
AudioProcessorEditor* Proc::createEditor(){ return new Editor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new Proc(); }
