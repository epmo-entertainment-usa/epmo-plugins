#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace epmo {
struct Biquad {
    double b0=1,b1=0,b2=0,a1=0,a2=0,x1=0,x2=0,y1=0,y2=0;
    void reset(){x1=x2=y1=y2=0;}
    void calc(double sr,double freq,double q,double gainDb,int type){
        freq=juce::jlimit(20.0,sr*0.45,freq); q=juce::jlimit(0.3,10.0,q);
        double A=std::pow(10.0,gainDb/40.0),w=2*M_PI*freq/sr;
        double cw=std::cos(w),sw=std::sin(w),alpha=sw/(2*q);
        double nb0,nb1,nb2,na0,na1,na2;
        switch(type){
            case 1:{double s=2*std::sqrt(A)*alpha;
                nb0=A*((A+1)-(A-1)*cw+s);nb1=2*A*((A-1)-(A+1)*cw);nb2=A*((A+1)-(A-1)*cw-s);
                na0=(A+1)+(A-1)*cw+s;na1=-2*((A-1)+(A+1)*cw);na2=(A+1)+(A-1)*cw-s;break;}
            case 2:{double s=2*std::sqrt(A)*alpha;
                nb0=A*((A+1)+(A-1)*cw+s);nb1=-2*A*((A-1)+(A+1)*cw);nb2=A*((A+1)+(A-1)*cw-s);
                na0=(A+1)-(A-1)*cw+s;na1=2*((A-1)-(A+1)*cw);na2=(A+1)-(A-1)*cw-s;break;}
            case 3: nb0=(1+cw)/2;nb1=-(1+cw);nb2=(1+cw)/2;na0=1+alpha;na1=-2*cw;na2=1-alpha;break;
            case 4: nb0=(1-cw)/2;nb1=1-cw;nb2=(1-cw)/2;na0=1+alpha;na1=-2*cw;na2=1-alpha;break;
            default: nb0=1+alpha*A;nb1=-2*cw;nb2=1-alpha*A;na0=1+alpha/A;na1=-2*cw;na2=1-alpha/A;break;
        }
        b0=nb0/na0;b1=nb1/na0;b2=nb2/na0;a1=na1/na0;a2=na2/na0;
    }
    float process(float x){
        double y=b0*x+b1*x1+b2*x2-a1*y1-a2*y2;
        x2=x1;x1=x;y2=y1;y1=y;return (float)y;
    }
};
} // namespace epmo

class EPMOMasterProcessor : public juce::AudioProcessor {
public:
    EPMOMasterProcessor();
    void prepareToPlay(double,int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Default"; }
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*,int) override;

    // Medición (para interfaz y test)
    std::atomic<float> lufsMomentary{-70},lufsShort{-70},lufsIntegrated{-70};
    std::atomic<float> truePeakDb{-70},samplePeakDb{-70},crestDb{0};
    std::atomic<float> correlation{1},balance{0},grDb{0};
    void resetMeters();
    juce::String analyzeAndApply();   // botón ANALIZAR
    float targetLufs() const;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
private:
    double sr=48000;
    std::array<epmo::Biquad,2> hpF,lowF,midF,highF;
    // multibanda: LP/HP cruces 200Hz y 3kHz por canal
    std::array<epmo::Biquad,2> mbLp1,mbHp1,mbLp2,mbHp2,monoBassLp;
    std::array<float,3> mbEnv{0,0,0};
    float busEnv=0;
    // espacial: reflexiones tempranas
    std::array<std::vector<float>,2> erBuf; std::array<int,2> erPos{0,0};
    // medición K-weighting
    std::array<epmo::Biquad,2> kShelf,kHp;
    std::vector<float> energyRing; int energyPos=0; // energía por bloque ~10ms
    double integratedEnergy=0; long long integratedCount=0;
    float tpPeak=0,spPeak=0;
    std::array<float,2> prevSample{0,0},prev2{0,0};
    double corrLR=0,corrLL=0,corrRR=0; long long corrCount=0;
    // análisis
    double bandEnergy[3]={0,0,0}; double analysisPeak=0,analysisRms=0; long long analysisCount=0;
    std::array<epmo::Biquad,2> anLp,anHp;
    epmo::Biquad scHp,dynBand[2],listenLp[2],listenHp[2];
    float dynEnv=0;
    float p(const char* id) const { return apvts.getRawParameterValue(id)->load(); }
    void updateFilters();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EPMOMasterProcessor)
};
