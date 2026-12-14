#include "../Source/PluginProcessor.h"
#include <iostream>
#include <cmath>
int main(){
    juce::ScopedJuceInitialiser_GUI init;
    const double sr=48000;const int block=512;
    EPMOMasterProcessor proc;
    proc.setPlayConfigDetails(2,2,sr,block);
    proc.prepareToPlay(sr,block);
    auto set=[&](const char* id,float v){
        if(auto* p=proc.apvts.getParameter(id))p->setValueNotifyingHost(p->convertTo0to1(v));};
    // cadena neutra, sin limitador: seno 1kHz a -20 dBFS pico, estéreo idéntico
    // LUFS esperado aprox: RMS -23.01 dB + K-weighting ~0 + suma estéreo... 
    // BS.1770: energía suma de canales: -0.691+10log10(2*0.005)= -20.69 LUFS aprox
    set("busOn",0);set("mbOn",0);set("limOn",0);set("eqOn",0);set("imgOn",0);
    double phase=0;float amp=std::pow(10.0f,-20.0f/20.0f);
    for(int b=0;b<300;++b){
        juce::AudioBuffer<float> buf(2,block);
        for(int i=0;i<block;++i){
            float v=amp*(float)std::sin(phase);phase+=2*M_PI*1000.0/sr;
            buf.setSample(0,i,v);buf.setSample(1,i,v);
        }
        juce::MidiBuffer midi;proc.processBlock(buf,midi);
    }
    float lufs=proc.lufsIntegrated.load(),tp=proc.truePeakDb.load(),sp=proc.samplePeakDb.load();
    std::cout<<"Seno -20dBFS: LUFS int="<<lufs<<" TP="<<tp<<" pico="<<sp
             <<" corr="<<proc.correlation.load()<<"\n";
    bool meterOk=std::abs(lufs-(-20.7f))<1.5f && std::abs(tp-(-20.0f))<1.0f
                 && std::abs(sp-(-20.0f))<0.5f && proc.correlation.load()>0.99f;
    // limitador: drive alto, techo -1 dBTP, señal caliente
    proc.resetMeters();set("limOn",1);set("limCeil",-1.0f);set("limDrive",18);
    float peakOut=0;bool nan=false;
    for(int b=0;b<200;++b){
        juce::AudioBuffer<float> buf(2,block);
        for(int i=0;i<block;++i){
            float v=0.9f*(float)std::sin(phase);phase+=2*M_PI*100.0/sr;
            buf.setSample(0,i,v);buf.setSample(1,i,v);
        }
        juce::MidiBuffer midi;proc.processBlock(buf,midi);
        for(int i=0;i<block;++i){
            float v=buf.getSample(0,i);
            if(!std::isfinite(v))nan=true;
            peakOut=std::max(peakOut,std::abs(v));
        }
    }
    float ceilLin=std::pow(10.0f,-1.0f/20.0f);
    std::cout<<"Limitador: pico salida="<<peakOut<<" techo lineal="<<ceilLin
             <<" TP medido="<<proc.truePeakDb.load()<<" nan="<<nan<<"\n";
    bool limOk=!nan&&peakOut<=ceilLin+0.001f&&peakOut>0.5f;
    std::cout<<((meterOk&&limOk)?"TEST OK":"TEST FAIL")<<"\n";
    return (meterOk&&limOk)?0:1;
}
