#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace epmo {

// Simple RBJ biquad
struct Biquad {
    double b0=1,b1=0,b2=0,a1=0,a2=0, x1=0,x2=0,y1=0,y2=0;
    void reset(){x1=x2=y1=y2=0;}
    void setIdentity(){b0=1;b1=b2=a1=a2=0;}
    void calc(double sr,double freq,double q,double gainDb,int type){
        // type 0=peak 1=lowshelf 2=highshelf 3=highpass 4=lowpass
        freq=juce::jlimit(20.0,sr*0.45,freq); q=juce::jlimit(0.3,10.0,q);
        double A=std::pow(10.0,gainDb/40.0), w=2*M_PI*freq/sr;
        double cw=std::cos(w), sw=std::sin(w), alpha=sw/(2*q);
        double nb0,nb1,nb2,na0,na1,na2;
        switch(type){
            case 1:{double s=2*std::sqrt(A)*alpha;
                nb0=A*((A+1)-(A-1)*cw+s); nb1=2*A*((A-1)-(A+1)*cw); nb2=A*((A+1)-(A-1)*cw-s);
                na0=(A+1)+(A-1)*cw+s; na1=-2*((A-1)+(A+1)*cw); na2=(A+1)+(A-1)*cw-s; break;}
            case 2:{double s=2*std::sqrt(A)*alpha;
                nb0=A*((A+1)+(A-1)*cw+s); nb1=-2*A*((A-1)+(A+1)*cw); nb2=A*((A+1)+(A-1)*cw-s);
                na0=(A+1)-(A-1)*cw+s; na1=2*((A-1)-(A+1)*cw); na2=(A+1)-(A-1)*cw-s; break;}
            case 3: nb0=(1+cw)/2; nb1=-(1+cw); nb2=(1+cw)/2; na0=1+alpha; na1=-2*cw; na2=1-alpha; break;
            case 4: nb0=(1-cw)/2; nb1=1-cw; nb2=(1-cw)/2; na0=1+alpha; na1=-2*cw; na2=1-alpha; break;
            default: nb0=1+alpha*A; nb1=-2*cw; nb2=1-alpha*A; na0=1+alpha/A; na1=-2*cw; na2=1-alpha/A; break;
        }
        b0=nb0/na0;b1=nb1/na0;b2=nb2/na0;a1=na1/na0;a2=na2/na0;
    }
    float process(float x){
        double y=b0*x+b1*x1+b2*x2-a1*y1-a2*y2;
        x2=x1;x1=x;y2=y1;y1=y; return (float)y;
    }
};

// Granular pitch shifter (dual crossfaded delay taps)
struct PitchShifter {
    std::vector<float> buf; int writePos=0; double phase=0; double sr=48000;
    static constexpr int kSize=16384;
    void prepare(double s){sr=s;buf.assign(kSize,0.0f);writePos=0;phase=0;}
    void reset(){std::fill(buf.begin(),buf.end(),0.0f);phase=0;}
    float readTap(double delay) const {
        double pos=(double)writePos-delay;
        while(pos<0)pos+=kSize; while(pos>=kSize)pos-=kSize;
        int i=(int)pos; double f=pos-i;
        return (float)(buf[i]*(1-f)+buf[(i+1)%kSize]*f);
    }
    float process(float x,double ratio){
        if(buf.empty())return x;
        buf[writePos]=x;
        const double window=2048.0;
        phase += (1.0-ratio)/window;
        if(phase>=1.0)phase-=1.0; if(phase<0)phase+=1.0;
        double p2=phase+0.5; if(p2>=1.0)p2-=1.0;
        double d1=64+phase*window, d2=64+p2*window;
        double g1=std::sin(M_PI*phase), g2=std::sin(M_PI*p2);
        float y=(float)(readTap(d1)*g1+readTap(d2)*g2);
        writePos=(writePos+1)%kSize;
        return y;
    }
};

struct Comb {
    std::vector<float> buf; int pos=0; float filt=0;
    void prepare(int len){buf.assign((size_t)len,0.0f);pos=0;filt=0;}
    float process(float x,float feedback,float damp){
        float y=buf[(size_t)pos];
        filt=y*(1-damp)+filt*damp;
        buf[(size_t)pos]=x+filt*feedback;
        pos=(pos+1)%(int)buf.size(); return y;
    }
};
struct Allpass {
    std::vector<float> buf; int pos=0;
    void prepare(int len){buf.assign((size_t)len,0.0f);pos=0;}
    float process(float x,float g){
        float b=buf[(size_t)pos]; float y=-g*x+b;
        buf[(size_t)pos]=x+g*y; pos=(pos+1)%(int)buf.size(); return y;
    }
};

} // namespace epmo

class EPMOVocalChainProcessor : public juce::AudioProcessor {
public:
    EPMOVocalChainProcessor();
    ~EPMOVocalChainProcessor() override = default;
    void prepareToPlay(double sampleRate,int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Default"; }
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;

    // RISER (reverb invertida)
    void captureAndGenerateRiser();
    void startRiserPreview();
    bool exportRiserWav(const juce::File& file);
    void captureAndGenerateStutter();
    void startStutterPreview();
    bool exportStutterWav(const juce::File& file);
    bool hasStutter() const { return !stutterBuffer[0].empty(); }
    double getStutterDurationSeconds() const { return stutterDurationSec; }
    std::vector<float> getStutterPeaks(int) const;
    float compGrDb() const { return lastCompGr.load(); }
    std::vector<float> getRiserPeaks(int numPeaks) const;
    double getRiserDurationSeconds() const { return riserDurationSec; }
    bool hasRiser() const { return !riserBuffer.empty(); }

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> inLevel{0}, outLevel{0}, detectedHz{0}, correctionCents{0};
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
private:
    double sr=48000;
    // per channel filters: mic(3), hp, low, mid, high, deesser hp
    std::array<std::array<epmo::Biquad,3>,2> micF;
    std::array<epmo::Biquad,2> hpF, lowF, midF, highF, deF;
    std::array<epmo::PitchShifter,2> shifter;
    std::array<std::vector<float>,2> delayBuf; std::array<int,2> delayPos{0,0};
    std::array<std::array<epmo::Comb,4>,2> combs;
    std::array<std::array<epmo::Allpass,2>,2> allpasses;
    float gateEnv=0, compEnv=0, deEnv=0;
    // pitch detection
    std::vector<float> detectBuf; int detectPos=0, detectCounter=0;
    double currentRatio=1.0, targetRatio=1.0;
    // riser state
    std::array<std::vector<float>,2> captureRing; int capturePos=0;
    std::array<std::vector<float>,2> riserBuffer, stutterBuffer;
    double riserDurationSec=0, stutterDurationSec=0;
    std::atomic<int> previewPos{-1}, previewSource{0};
    std::atomic<float> lastCompGr{0};
    std::array<epmo::Biquad,2> humF1,humF2,humF3,formantF;
    std::array<std::vector<float>,2> dblBuf; std::array<int,2> dblPos{0,0};
    double dblPhase=0, tapePhase=0;
    mutable juce::CriticalSection riserLock;
    float p(const char* id) const { return apvts.getRawParameterValue(id)->load(); }
    void updateFilters();
    double detectPitch();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EPMOVocalChainProcessor)
};
