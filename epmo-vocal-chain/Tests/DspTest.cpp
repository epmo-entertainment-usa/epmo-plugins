#include "../Source/PluginProcessor.h"
#include <iostream>
#include <cmath>

static double measurePitch(const std::vector<float>& x,double sr){
    // pico espectral (Goertzel) 300-600 Hz
    double best=-1,bestF=0;
    for(double f=300;f<=600;f+=1.0){
        double w=2*M_PI*f/sr,coeff=2*std::cos(w),s0=0,s1=0,s2=0;
        for(float v:x){s0=v+coeff*s1-s2;s2=s1;s1=s0;}
        double power=s1*s1+s2*s2-coeff*s1*s2;
        if(power>best){best=power;bestF=f;}
    }
    return bestF;
}

int main(){
    juce::ScopedJuceInitialiser_GUI init;
    const double sr=48000; const int block=512;
    auto run=[&](bool tuneOn,double freq){
        EPMOVocalChainProcessor proc;
        proc.setPlayConfigDetails(2,2,sr,block);
        proc.prepareToPlay(sr,block);
        auto set=[&](const char* id,float v){
            if(auto* p=proc.apvts.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v)); };
        set("tuneOn",tuneOn?1.0f:0.0f);
        set("tuneKey",9); set("tuneScale",0); // A mayor
        set("tuneAmount",100); set("tuneSpeed",100);
        set("verbMix",0); set("delayOn",0);
        std::vector<float> out; double phase=0; bool nan=false; double peak=0;
        for(int b=0;b<200;++b){
            juce::AudioBuffer<float> buf(2,block);
            for(int i=0;i<block;++i){
                // voz sintética: fundamental + armónicos con vibrato leve
                double t=(b*block+i)/sr;
                float v=(float)(0.5*std::sin(phase)+0.25*std::sin(2*phase)+0.12*std::sin(3*phase));
                phase+=2*M_PI*freq/sr; (void)t;
                buf.setSample(0,i,v); buf.setSample(1,i,v);
            }
            juce::MidiBuffer midi; proc.processBlock(buf,midi);
            for(int i=0;i<block;++i){
                float v=buf.getSample(0,i);
                if(!std::isfinite(v))nan=true;
                peak=std::max(peak,(double)std::abs(v));
                if(b>=150)out.push_back(v);
            }
        }
        std::cout<<"  detectado="<<proc.detectedHz.load()<<" Hz correccion="
                 <<proc.correctionCents.load()<<" cents\n";
        double rms=0; for(float v:out)rms+=v*v; rms=std::sqrt(rms/out.size());
        return std::tuple<double,double,double,bool>{measurePitch(out,sr),rms,peak,nan};
    };
    // 466.16 = A#4, fuera de A mayor -> debe bajar hacia A4 440
    auto [hzOff,rmsOff,peakOff,nanOff]=run(false,466.16);
    auto [hzOn,rmsOn,peakOn,nanOn]=run(true,466.16);
    std::cout<<"Sin autotune: pitch="<<hzOff<<" Hz rms="<<rmsOff<<" peak="<<peakOff<<" nan="<<nanOff<<"\n";
    std::cout<<"Con autotune: pitch="<<hzOn<<" Hz rms="<<rmsOn<<" peak="<<peakOn<<" nan="<<nanOn<<"\n";
    // RISER: 2 compases a 120 BPM = 4.0 s; debe crecer hacia el final
    double riserDur=0, firstRms=0, lastRms=0; bool riserOk=false;
    {
        EPMOVocalChainProcessor proc;
        proc.setPlayConfigDetails(2,2,sr,block);
        proc.prepareToPlay(sr,block);
        auto set=[&](const char* id,float v){
            if(auto* p=proc.apvts.getParameter(id)) p->setValueNotifyingHost(p->convertTo0to1(v)); };
        set("riserLength",2); set("riserBpm",120); set("riserSource",0);
        double phase=0;
        for(int b=0;b<500;++b){ // ~5.3 s de voz sintética
            juce::AudioBuffer<float> buf(2,block);
            for(int i=0;i<block;++i){
                float v=(float)(0.5*std::sin(phase)+0.25*std::sin(2*phase));
                phase+=2*M_PI*220.0/sr;
                buf.setSample(0,i,v); buf.setSample(1,i,v);
            }
            juce::MidiBuffer midi; proc.processBlock(buf,midi);
        }
        proc.captureAndGenerateRiser();
        riserDur=proc.getRiserDurationSeconds();
        auto peaks=proc.getRiserPeaks(100);
        double f=0,l=0;
        for(int i=0;i<25;++i)f+=peaks[i];
        for(int i=75;i<100;++i)l+=peaks[i];
        firstRms=f/25; lastRms=l/25;
        riserOk=proc.hasRiser() && std::abs(riserDur-4.0)<0.05 && lastRms>firstRms*1.5 && lastRms>0.05;
        std::cout<<"Riser: duracion="<<riserDur<<" s picoPrimerCuarto="<<firstRms
                 <<" picoUltimoCuarto="<<lastRms<<" ok="<<riserOk<<"\n";
    }
    // STUTTER: 1/16 a 120 BPM = 0.125 s x 8 reps = 1.0 s
    bool stutterOk=false; double stutterDur=0;
    {
        EPMOVocalChainProcessor proc;
        proc.setPlayConfigDetails(2,2,sr,block);proc.prepareToPlay(sr,block);
        auto set=[&](const char* id,float v){
            if(auto* p=proc.apvts.getParameter(id))p->setValueNotifyingHost(p->convertTo0to1(v));};
        set("riserBpm",120);set("stutterDiv",2);set("stutterReps",8);
        double ph=0;
        for(int b=0;b<200;++b){
            juce::AudioBuffer<float> buf(2,block);
            for(int i=0;i<block;++i){
                float v=0.6f*(float)std::sin(ph);ph+=2*M_PI*330.0/sr;
                buf.setSample(0,i,v);buf.setSample(1,i,v);
            }
            juce::MidiBuffer midi;proc.processBlock(buf,midi);
        }
        proc.captureAndGenerateStutter();
        stutterDur=proc.getStutterDurationSeconds();
        auto peaks=proc.getStutterPeaks(80);
        float mx=0;for(float v:peaks)mx=std::max(mx,v);
        stutterOk=proc.hasStutter()&&std::abs(stutterDur-1.0)<0.02&&mx>0.1f;
        std::cout<<"Stutter: duracion="<<stutterDur<<" s pico="<<mx<<" ok="<<stutterOk<<"\n";
    }
    // Tipos de compresor: GR distinta FET vs óptico vs VCA
    float grByType[3]={0,0,0};
    for(int t=0;t<3;++t){
        EPMOVocalChainProcessor proc;
        proc.setPlayConfigDetails(2,2,sr,block);proc.prepareToPlay(sr,block);
        auto set=[&](const char* id,float v){
            if(auto* p=proc.apvts.getParameter(id))p->setValueNotifyingHost(p->convertTo0to1(v));};
        set("compType",(float)t);set("compThresh",-24);set("compRatio",4);
        set("tuneOn",0);set("verbMix",0);
        double ph=0;
        for(int b=0;b<100;++b){
            juce::AudioBuffer<float> buf(2,block);
            for(int i=0;i<block;++i){
                float v=0.8f*(float)std::sin(ph);ph+=2*M_PI*220.0/sr;
                buf.setSample(0,i,v);buf.setSample(1,i,v);
            }
            juce::MidiBuffer midi;proc.processBlock(buf,midi);
        }
        grByType[t]=proc.compGrDb();
    }
    std::cout<<"GR por tipo: FET="<<grByType[0]<<" Optico="<<grByType[1]
             <<" VCA="<<grByType[2]<<"\n";
    bool compOk=grByType[0]>0&&grByType[1]>0&&grByType[2]>0&&
        std::abs(grByType[0]-grByType[1])>0.5f;
    bool ok=!nanOn && rmsOn>0.01 && peakOn<=1.0 &&
            std::abs(hzOn-440.0)<std::abs(hzOff-440.0) && std::abs(hzOn-440.0)<15.0
            && riserOk && stutterOk && compOk;
    std::cout<<(ok?"TEST OK":"TEST FAIL")<<"\n";
    return ok?0:1;
}
