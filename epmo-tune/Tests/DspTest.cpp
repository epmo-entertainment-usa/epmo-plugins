#include "../Source/PluginProcessor.h"
#include <iostream>
#include <cmath>
#include <tuple>

static double measurePitch(const std::vector<float>& x,double sr){
    double best=-1,bestF=0;
    for(double f=80;f<=1200;f+=0.5){
        double w=2*M_PI*f/sr,coeff=2*std::cos(w),s0=0,s1=0,s2=0;
        for(float v:x){s0=v+coeff*s1-s2;s2=s1;s1=s0;}
        double power=s1*s1+s2*s2-coeff*s1*s2;
        if(power>best){best=power;bestF=f;}
    }
    return bestF;
}
static void setP(EPMOTuneProcessor& proc,const char* id,float v){
    if(auto* p=proc.apvts.getParameter(id))p->setValueNotifyingHost(p->convertTo0to1(v));
}

int main(){
    juce::ScopedJuceInitialiser_GUI init;
    const double sr=48000; const int block=512;
    bool ok=true;
    auto check=[&](const char* name,bool cond){
        std::cout<<(cond?"  OK  ":"  FAIL")<<" "<<name<<"\n"; ok=ok&&cond;};

    // 1) Corrección 466.16 (A#4) -> 440 (A4) en A mayor
    auto runTone=[&](bool bypass,double freq){
        EPMOTuneProcessor proc;
        proc.setPlayConfigDetails(2,2,sr,block); proc.prepareToPlay(sr,block);
        setP(proc,"key",9); setP(proc,"scale",1);          // A mayor
        setP(proc,"retuneSpeed",5); setP(proc,"amount",100);
        setP(proc,"flexTune",0); setP(proc,"humanize",0);
        setP(proc,"bypass",bypass?1.0f:0.0f);
        std::vector<float> out; double phase=0; bool nan=false; double peak=0;
        for(int b=0;b<220;++b){
            juce::AudioBuffer<float> buf(2,block);
            for(int i=0;i<block;++i){
                float v=(float)(0.5*std::sin(phase)+0.25*std::sin(2*phase)+0.12*std::sin(3*phase));
                phase+=2*M_PI*freq/sr;
                buf.setSample(0,i,v); buf.setSample(1,i,v);
            }
            juce::MidiBuffer midi; proc.processBlock(buf,midi);
            for(int i=0;i<block;++i){
                float v=buf.getSample(0,i);
                if(!std::isfinite(v))nan=true;
                peak=std::max(peak,(double)std::abs(v));
                if(b>=170)out.push_back(v);
            }
        }
        std::cout<<"  detectado="<<proc.detectedHz.load()<<" Hz correccion="
                 <<proc.correctionCents.load()<<" cents latencia="
                 <<proc.latencySamples()<<" muestras\n";
        return std::tuple<double,double,bool>{measurePitch(out,sr),peak,nan};
    };
    auto [hzOff,peakOff,nanOff]=runTone(true,466.16);
    auto [hzOn,peakOn,nanOn]=runTone(false,466.16);
    std::cout<<"Bypass: "<<hzOff<<" Hz | EPMO TUNE: "<<hzOn<<" Hz (meta 440)\n";
    check("466->440 (error < 12 Hz y mejor que bypass)",
          std::abs(hzOn-440)<12 && std::abs(hzOn-440)<std::abs(hzOff-440));
    check("sin NaN, pico <= 1.0",!nanOn&&!nanOff&&peakOn<=1.0);

    // 2) Silencio absoluto: entrada cero -> salida exactamente cero
    {
        EPMOTuneProcessor proc;
        proc.setPlayConfigDetails(2,2,sr,block); proc.prepareToPlay(sr,block);
        double maxOut=0;
        for(int b=0;b<100;++b){
            juce::AudioBuffer<float> buf(2,block); buf.clear();
            juce::MidiBuffer midi; proc.processBlock(buf,midi);
            for(int i=0;i<block;++i)maxOut=std::max(maxOut,(double)std::abs(buf.getSample(0,i)));
        }
        std::cout<<"Silencio: max salida="<<maxOut<<"\n";
        check("silencio exacto sin ruido",maxOut==0.0);
    }

    // 3) Entrada de voz sin chasquido + latencia medida
    {
        EPMOTuneProcessor proc;
        proc.setPlayConfigDetails(2,2,sr,block); proc.prepareToPlay(sr,block);
        setP(proc,"key",9); setP(proc,"scale",1); setP(proc,"retuneSpeed",20);
        const int total=block*60, onset=block*20;
        std::vector<float> out; double phase=0;
        for(int b=0;b<60;++b){
            juce::AudioBuffer<float> buf(2,block);
            for(int i=0;i<block;++i){
                int idx=b*block+i;
                // voz que entra con fundido natural de 10 ms
                double env=idx<onset?0.0:std::min(1.0,(idx-onset)/(0.010*sr));
                float v=(float)(env*0.6*std::sin(phase));
                phase+=2*M_PI*440.0/sr;
                buf.setSample(0,i,v); buf.setSample(1,i,v);
            }
            juce::MidiBuffer midi; proc.processBlock(buf,midi);
            for(int i=0;i<block;++i)out.push_back(buf.getSample(0,i));
        }
        double maxDelta=0; int firstAudible=-1;
        for(int i=1;i<total;++i){
            maxDelta=std::max(maxDelta,(double)std::abs(out[(size_t)i]-out[(size_t)i-1]));
            if(firstAudible<0&&std::abs(out[(size_t)i])>0.01)firstAudible=i;
        }
        int measuredLatency=firstAudible-onset;
        std::cout<<"Onset: salto max muestra-a-muestra="<<maxDelta
                 <<" latencia medida="<<measuredLatency<<" muestras ("
                 <<1000.0*measuredLatency/sr<<" ms) reportada="
                 <<proc.latencySamples()<<"\n";
        check("sin chasquido al entrar (salto < 0.15)",maxDelta<0.15);
        check("latencia medida < 2048 muestras y reportada > 0",
              measuredLatency>0&&measuredLatency<2048&&proc.latencySamples()>0);
    }

    // 4) Nota removida en teclado: A# fuera -> sigue corrigiendo a A;
    //    A removida -> destino siguiente B (493.88) en A mayor... A# entre A y B
    {
        EPMOTuneProcessor proc;
        proc.setPlayConfigDetails(2,2,sr,block); proc.prepareToPlay(sr,block);
        setP(proc,"key",9); setP(proc,"scale",1); setP(proc,"retuneSpeed",5);
        proc.noteState[9].store(2); // Remove A
        std::vector<float> out; double phase=0;
        for(int b=0;b<220;++b){
            juce::AudioBuffer<float> buf(2,block);
            for(int i=0;i<block;++i){
                float v=(float)(0.5*std::sin(phase)+0.25*std::sin(2*phase));
                phase+=2*M_PI*466.16/sr;
                buf.setSample(0,i,v); buf.setSample(1,i,v);
            }
            juce::MidiBuffer midi; proc.processBlock(buf,midi);
            if(b>=170)for(int i=0;i<block;++i)out.push_back(buf.getSample(0,i));
        }
        double hz=measurePitch(out,sr);
        std::cout<<"Con A removida: "<<hz<<" Hz (esperado ~493.9 B4)\n";
        check("Remove en teclado cambia el destino",std::abs(hz-493.88)<15);
    }

    // 5) Parámetros uno por uno (medibles)
    auto runCfg=[&](double freq,int blocks,auto cfg){
        EPMOTuneProcessor proc;
        proc.setPlayConfigDetails(2,2,sr,block); proc.prepareToPlay(sr,block);
        setP(proc,"key",9); setP(proc,"scale",1); setP(proc,"retuneSpeed",5);
        setP(proc,"flexTune",0); setP(proc,"humanize",0); cfg(proc);
        std::vector<float> out; double phase=0; double rms=0; long cnt=0;
        for(int b=0;b<blocks;++b){
            juce::AudioBuffer<float> buf(2,block);
            for(int i=0;i<block;++i){
                float v=(float)(0.5*std::sin(phase)+0.25*std::sin(2*phase)+0.12*std::sin(3*phase));
                phase+=2*M_PI*freq/sr; buf.setSample(0,i,v); buf.setSample(1,i,v);
            }
            juce::MidiBuffer midi; proc.processBlock(buf,midi);
            if(b>=blocks-50)for(int i=0;i<block;++i){
                float v=buf.getSample(0,i); out.push_back(v); rms+=v*v; ++cnt;}
        }
        double centroid=0,wsum=0; // centroide espectral grosero 100-4000
        for(double f=100;f<=4000;f+=25){
            double w=2*M_PI*f/sr,coeff=2*std::cos(w),s0=0,s1=0,s2=0;
            for(float v:out){s0=v+coeff*s1-s2;s2=s1;s1=s0;}
            double pw=s1*s1+s2*s2-coeff*s1*s2; centroid+=f*pw; wsum+=pw;
        }
        struct R{double hz,rms,centroid,corr,det;int latency;};
        return R{measurePitch(out,sr),std::sqrt(rms/cnt),centroid/wsum,
                 proc.correctionCents.load(),proc.detectedHz.load(),proc.latencySamples()};
    };
    auto base=runCfg(466.16,220,[](EPMOTuneProcessor&){});
    std::cout<<"Base 466->"<<base.hz<<" Hz corr="<<base.corr<<" cents rms="<<base.rms<<"\n";
    check("base corrige ~-100 cents",base.corr<-80&&base.corr>-120);
    auto amt50=runCfg(466.16,220,[](EPMOTuneProcessor& p){setP(p,"amount",50);});
    std::cout<<"Amount50 corr="<<amt50.corr<<" hz="<<amt50.hz<<"\n";
    check("Amount 50 = mitad de correccion",std::abs(amt50.corr+50)<15);
    auto flex=runCfg(452.0,220,[](EPMOTuneProcessor& p){setP(p,"flexTune",100);});
    auto noflex=runCfg(452.0,220,[](EPMOTuneProcessor&){});
    std::cout<<"Flex100 corr="<<flex.corr<<" sinFlex corr="<<noflex.corr<<"\n";
    check("Flex Tune reduce correccion cerca de la nota",std::abs(flex.corr)<std::abs(noflex.corr));
    auto classic=runCfg(452.0,220,[](EPMOTuneProcessor& p){
        setP(p,"flexTune",100);setP(p,"character",1);});
    std::cout<<"Classic+Flex corr="<<classic.corr<<"\n";
    check("Classic ignora Flex",std::abs(classic.corr-noflex.corr)<10);
    auto transp=runCfg(440.0,220,[](EPMOTuneProcessor& p){setP(p,"transpose",12);});
    std::cout<<"Transpose+12 hz medido(300-600)="<<transp.hz<<" corr="<<transp.corr<<"\n";
    check("Transpose +12 = +1200 cents",std::abs(transp.corr-1200)<30);
    auto mix0=runCfg(466.16,220,[](EPMOTuneProcessor& p){setP(p,"mix",0);});
    std::cout<<"Mix0 hz="<<mix0.hz<<" rms="<<mix0.rms<<"\n";
    check("Mix 0 = seco sin corregir",std::abs(mix0.hz-466)<8);
    auto harm=runCfg(440.0,220,[](EPMOTuneProcessor& p){
        setP(p,"harmonyOn",1);setP(p,"harmonyInterval",7);setP(p,"harmonyMix",100);});
    std::cout<<"Harmony +7st rms="<<harm.rms<<" vs base rms="<<base.rms<<"\n";
    auto harmBase=runCfg(440.0,220,[](EPMOTuneProcessor&){});
    std::cout<<"Harmony base440 rms="<<harmBase.rms<<"\n";
    check("Harmony anade voz (RMS sube)",harm.rms>harmBase.rms*1.05);
    auto formHi=runCfg(220.0,220,[](EPMOTuneProcessor& p){setP(p,"formant",200);setP(p,"key",9);});
    auto formLo=runCfg(220.0,220,[](EPMOTuneProcessor& p){setP(p,"formant",0);});
    std::cout<<"Formant centroide alto="<<formHi.centroid<<" bajo="<<formLo.centroid<<"\n";
    check("Formant cambia el timbre (centroide)",std::abs(formHi.centroid-formLo.centroid)>5);
    auto throat=runCfg(220.0,220,[](EPMOTuneProcessor& p){setP(p,"throat",100);});
    std::cout<<"Throat centroide="<<throat.centroid<<" rms="<<throat.rms<<"\n";
    check("Throat cambia timbre/ganancia",std::abs(throat.centroid-formLo.centroid)>10||std::abs(throat.rms-formLo.rms)>0.01);
    // Natural Vibrato con vibrato real +-50 cents a 5.5 Hz sobre A3:
    // retune 0 aplana (efecto duro), knob +100 preserva, -100 aplana mas.
    auto vibDepth=[&](float retune,float knob){
        EPMOTuneProcessor proc; proc.setPlayConfigDetails(2,2,sr,block);
        proc.prepareToPlay(sr,block); setP(proc,"key",9);setP(proc,"scale",1);
        setP(proc,"retuneSpeed",retune);setP(proc,"flexTune",0);setP(proc,"humanize",0);
        setP(proc,"naturalVibrato",knob);setP(proc,"empaste",0);
        std::vector<float> out; double phase=0;
        for(int b=0;b<150;++b){
            juce::AudioBuffer<float> buf(2,block);
            for(int i=0;i<block;++i){double t=(b*block+i)/sr;
                double f=220*std::pow(2.0,(50*std::sin(2*M_PI*5.5*t))/1200);
                phase+=2*M_PI*f/sr;
                float v=(float)(0.5*std::sin(phase)+0.25*std::sin(2*phase)+0.12*std::sin(3*phase));
                buf.setSample(0,i,v);buf.setSample(1,i,v);}
            juce::MidiBuffer midi;proc.processBlock(buf,midi);
            for(int i=0;i<block;++i)out.push_back(buf.getSample(0,i));
        }
        double mn=1e9,mx=-1e9;
        for(double t=0.8;t<1.5;t+=0.02){
            std::vector<float> w(out.begin()+(int)(t*sr),out.begin()+(int)(t*sr)+1920);
            double hz=measurePitch(w,sr); double c=1200*std::log2(hz/220);
            mn=std::min(mn,c);mx=std::max(mx,c);
        }
        return mx-mn;
    };
    double vibHard=vibDepth(0,0), vibNat=vibDepth(50,0),
           vibKeep=vibDepth(10,100), vibFlat=vibDepth(10,-100);
    std::cout<<"Vibrato pp: retune0="<<vibHard<<" retune50="<<vibNat
             <<" knob+100="<<vibKeep<<" knob-100="<<vibFlat<<" cents\n";
    check("Retune 0 aplana vibrato (efecto duro)",vibHard<25);
    check("Retune 50 preserva vibrato",vibNat>50);
    check("Natural Vibrato +100 preserva, -100 aplana",vibKeep>70&&vibFlat<25);
    // Escala menor: en A menor, F# (370) no esta -> F o G
    auto minor=runCfg(369.99,220,[](EPMOTuneProcessor& p){setP(p,"scale",2);});
    std::cout<<"A menor F#->"<<minor.hz<<" Hz corr="<<minor.corr<<"\n";
    check("Escala menor excluye F#",std::abs(minor.corr)>50);
    // Bypass por nota: A exenta, 445 Hz cerca de A pasa sin corregir
    auto exempt=runCfg(445.0,220,[](EPMOTuneProcessor& p){p.noteState[9].store(1);});
    std::cout<<"Nota A bypass corr="<<exempt.corr<<"\n";
    check("Bypass por nota exime",std::abs(exempt.corr)<5);
    // Retune Speed: correccion aplicada tras ~50ms, rapido vs lento
    auto retuneAt=[&](float ms){
        EPMOTuneProcessor proc; proc.setPlayConfigDetails(2,2,sr,block);
        proc.prepareToPlay(sr,block); setP(proc,"key",9);setP(proc,"scale",1);
        setP(proc,"retuneSpeed",ms);setP(proc,"flexTune",0);setP(proc,"humanize",0);
        double phase=0; std::vector<float> out;
        for(int b=0;b<40;++b){ // ~0.43 s
            juce::AudioBuffer<float> buf(2,block);
            for(int i=0;i<block;++i){float v=(float)(0.6*std::sin(phase));
                phase+=2*M_PI*466.16/sr;buf.setSample(0,i,v);buf.setSample(1,i,v);}
            juce::MidiBuffer midi;proc.processBlock(buf,midi);
            if(b>=35)for(int i=0;i<block;++i)out.push_back(buf.getSample(0,i));
        }
        return measurePitch(out,sr);
    };
    double fastHz=retuneAt(0), slowHz=retuneAt(400);
    std::cout<<"Retune 0ms->"<<fastHz<<" Hz, 400ms->"<<slowHz<<" Hz (a 0.43s)\n";
    check("Retune Speed manda en el tiempo",fastHz<slowHz-5);
    // Humanize: nota sostenida larga corrige mas lento con humanize alto
    auto humHz=[&](float hum){
        EPMOTuneProcessor proc; proc.setPlayConfigDetails(2,2,sr,block);
        proc.prepareToPlay(sr,block); setP(proc,"key",9);setP(proc,"scale",1);
        setP(proc,"retuneSpeed",50);setP(proc,"flexTune",0);setP(proc,"humanize",hum);
        double phase=0; std::vector<float> out;
        for(int b=0;b<60;++b){
            juce::AudioBuffer<float> buf(2,block);
            for(int i=0;i<block;++i){float v=(float)(0.6*std::sin(phase));
                phase+=2*M_PI*466.16/sr;buf.setSample(0,i,v);buf.setSample(1,i,v);}
            juce::MidiBuffer midi;proc.processBlock(buf,midi);
            if(b>=55)for(int i=0;i<block;++i)out.push_back(buf.getSample(0,i));
        }
        return measurePitch(out,sr);
    };
    double hum0=humHz(0), hum100=humHz(100);
    std::cout<<"Humanize 0->"<<hum0<<" Hz, 100->"<<hum100<<" Hz\n";
    check("Humanize suaviza nota sostenida",hum100>=hum0);
    // Latencia HQ > Recording; Input Type bajo detecta 82 Hz
    auto hq=runCfg(440.0,60,[](EPMOTuneProcessor& p){setP(p,"latencyMode",1);p.prepareToPlay(48000,512);});
    std::cout<<"Latencia Recording="<<base.latency<<" HQ="<<hq.latency<<" muestras\n";
    check("HQ latencia mayor que Recording",hq.latency>base.latency);
    auto bass=runCfg(82.4,220,[](EPMOTuneProcessor& p){setP(p,"inputType",2);setP(p,"key",4);});
    std::cout<<"Input bajo 82.4 detectado="<<bass.det<<" Hz\n";
    check("Input Type bajo detecta graves",bass.det>70&&bass.det<95);
    // Nuevas escalas profesionales: Blues en A excluye B (493.9 -> destino blues)
    auto blues=runCfg(493.88,220,[](EPMOTuneProcessor& p){setP(p,"scale",12);});
    std::cout<<"Blues A: B->corr="<<blues.corr<<" cents\n";
    check("Escala Blues excluye la 2a",std::abs(blues.corr)>50);
    // Bass Instrument detecta 55 Hz (A1)
    auto bassInst=runCfg(55.0,220,[](EPMOTuneProcessor& p){setP(p,"inputType",4);setP(p,"key",9);});
    std::cout<<"Bass Instrument 55 detectado="<<bassInst.det<<" Hz\n";
    check("Bass Instrument detecta graves extremos",bassInst.det>45&&bassInst.det<70);
    // Latencia real en régimen (ventana adaptativa): tono sostenido 440 Hz,
    // escalón de amplitud tras 1 s; medir cuándo aparece en la salida
    {
        EPMOTuneProcessor proc; proc.setPlayConfigDetails(2,2,sr,block);
        proc.prepareToPlay(sr,block); setP(proc,"key",9);setP(proc,"scale",1);
        setP(proc,"retuneSpeed",5);setP(proc,"flexTune",0);setP(proc,"humanize",0);
        const int stepAt=48000; std::vector<float> out; double phase=0;
        for(int b=0;b<140;++b){
            juce::AudioBuffer<float> buf(2,block);
            for(int i=0;i<block;++i){
                int idx=b*block+i;
                double amp=idx<stepAt?0.2:0.7;
                float v=(float)(amp*std::sin(phase));
                phase+=2*M_PI*440.0/sr; buf.setSample(0,i,v); buf.setSample(1,i,v);
            }
            juce::MidiBuffer midi; proc.processBlock(buf,midi);
            for(int i=0;i<block;++i)out.push_back(buf.getSample(0,i));
        }
        // envolvente por bloques de 64: primer bloque tras el escalón con RMS alto
        int found=-1;
        for(int s=stepAt;s+64<(int)out.size();s+=16){
            double r=0; for(int i=0;i<64;++i)r+=out[(size_t)(s+i)]*out[(size_t)(s+i)];
            if(std::sqrt(r/64)>0.30){found=s;break;}
        }
        int steady=found-stepAt;
        std::cout<<"Latencia regimen 440Hz="<<steady<<" muestras ("
                 <<1000.0*steady/sr<<" ms) reportada="<<proc.latencySamples()<<"\n";
        check("Latencia regimen Recording ~12 ms honesta",steady>400&&steady<700);
    }
    // Latencia en régimen por tono (cruce del punto medio de la envolvente
    // tras un escalón de amplitud: retardo de grupo, sin sesgo del tap corto)
    // y precisión de corrección en varios tonos
    for(double f0:{220.0,440.0,660.0}){
        // Tono desafinado +100 cents (corrección activa, fase del tap en
        // movimiento) y promedio de 4 instantes de escalón: retardo medio
        double fin=f0*std::pow(2.0,100.0/1200.0), delaySum=0; int runs=0;
        for(int rep=0;rep<4;++rep){
            EPMOTuneProcessor proc; proc.setPlayConfigDetails(2,2,sr,block);
            proc.prepareToPlay(sr,block); setP(proc,"key",9);setP(proc,"scale",1);
            setP(proc,"retuneSpeed",5);setP(proc,"flexTune",0);setP(proc,"humanize",0);
            const int stepAt=48000+rep*1379; std::vector<float> out; double phase=0;
            for(int b=0;b<150;++b){
                juce::AudioBuffer<float> buf(2,block);
                for(int i=0;i<block;++i){
                    int idx=b*block+i; double amp=idx<stepAt?0.2:0.7;
                    float v=(float)(amp*(std::sin(phase)+0.5*std::sin(2*phase)));
                    phase+=2*M_PI*fin/sr; buf.setSample(0,i,v); buf.setSample(1,i,v);
                }
                juce::MidiBuffer midi; proc.processBlock(buf,midi);
                for(int i=0;i<block;++i)out.push_back(buf.getSample(0,i));
            }
            auto envAt=[&](int s){double r=0;for(int i=0;i<96;++i)r+=out[(size_t)(s+i)]*out[(size_t)(s+i)];
                return std::sqrt(r/96);};
            double before=envAt(stepAt-3000), after=envAt(stepAt+6000), mid=(before+after)/2;
            int cross=-1;
            for(int s=stepAt-500;s+96<(int)out.size();s+=8)if(envAt(s)>mid){cross=s;break;}
            if(cross>0){delaySum+=cross-stepAt;++runs;}
        }
        double delay=delaySum/std::max(1,runs);
        std::cout<<"Latencia regimen "<<f0<<"Hz="<<delay<<" muestras ("
                 <<1000.0*delay/sr<<" ms, promedio "<<runs<<" escalones)\n";
        check("Latencia regimen por tono ~12 ms",delay>400&&delay<700);
    }
    // Precisión: -100 cents -> nota exacta en tres registros
    // (medición por autocorrelación de la salida, inmune a armónicos)
    auto autocorrPitch=[&](double fin){
        EPMOTuneProcessor proc; proc.setPlayConfigDetails(2,2,sr,block);
        proc.prepareToPlay(sr,block); setP(proc,"key",9);setP(proc,"scale",1);
        setP(proc,"retuneSpeed",5);setP(proc,"flexTune",0);setP(proc,"humanize",0);
        std::vector<float> out; double phase=0;
        for(int b=0;b<220;++b){
            juce::AudioBuffer<float> buf(2,block);
            for(int i=0;i<block;++i){
                float v=(float)(0.5*std::sin(phase)+0.25*std::sin(2*phase)+0.12*std::sin(3*phase));
                phase+=2*M_PI*fin/sr; buf.setSample(0,i,v); buf.setSample(1,i,v);
            }
            juce::MidiBuffer midi; proc.processBlock(buf,midi);
            if(b>=170)for(int i=0;i<block;++i)out.push_back(buf.getSample(0,i));
        }
        int N=(int)out.size(); double best=-1,bestF=0;
        for(double f=150;f<=800;f+=0.25){
            double w=2*M_PI*f/sr,cw=std::cos(w),sw=std::sin(w),re=0,im=0,cr=1,ci=0;
            for(int i=0;i<N;++i){
                double hann=0.5-0.5*std::cos(2*M_PI*i/(N-1));
                double v=out[(size_t)i]*hann; re+=v*cr; im-=v*ci;
                double nr=cr*cw-ci*sw; ci=cr*sw+ci*cw; cr=nr;
            }
            double pw=re*re+im*im; if(pw>best){best=pw;bestF=f;}
        }
        return bestF;
    };
    for(auto [fin,ftarget]:{std::pair{233.08,220.0},std::pair{466.16,440.0},std::pair{698.46,659.25}}){
        auto r=runCfg(fin,220,[](EPMOTuneProcessor&){});
        double hzAc=autocorrPitch(fin);
        double errCents=1200*std::log2(hzAc/ftarget); r.hz=hzAc;
        std::cout<<"Precision "<<fin<<"->"<<r.hz<<" Hz (meta "<<ftarget
                 <<", error "<<errCents<<" cents) rms="<<r.rms
                 <<" det="<<r.det<<" corr="<<r.corr<<"\n";
        check("Precision de correccion < 25 cents",std::abs(errCents)<25);
    }
    // Ganancia: salida RMS comparable a entrada (sin salto de volumen)
    std::cout<<"Ganancia RMS salida="<<base.rms<<" (entrada ~0.40)\n";
    check("Ganancia estable (RMS 0.2-0.7)",base.rms>0.2&&base.rms<0.7);

    // === v2: calibración por registro (entrada +60 cents, A mayor) ===
    std::cout<<"Calibracion por registro (err salida cents / dB):\n";
    for(auto [f0,inputType]:{std::pair{110.0,2},std::pair{164.81,1},std::pair{220.0,1},
                             std::pair{329.63,1},std::pair{440.0,1},std::pair{659.25,0},
                             std::pair{880.0,0}}){
        double fin=f0*std::pow(2.0,60.0/1200);
        auto r=runCfg(fin,220,[&](EPMOTuneProcessor& p){
            setP(p,"inputType",(float)inputType);setP(p,"empaste",0);});
        double err=1200*std::log2(r.hz/f0);
        std::cout<<"  "<<f0<<" Hz -> "<<r.hz<<" err "<<err<<" cents rms "<<r.rms<<"\n";
        check("Calibracion registro < 15 cents",std::abs(err)<15);
    }
    // === v2: misma entrada, Mayor vs Menor = destino distinto ===
    {
        auto maj=runCfg(369.99,220,[](EPMOTuneProcessor& p){setP(p,"scale",1);});
        auto min=runCfg(369.99,220,[](EPMOTuneProcessor& p){setP(p,"scale",2);});
        std::cout<<"F#4 en A Mayor -> "<<maj.hz<<" Hz | A Menor -> "<<min.hz<<" Hz\n";
        check("Mayor/Menor cambia el destino",std::abs(maj.hz-369.99)<8&&std::abs(min.hz-349.23)<8);
        // Cambio de escala EN VIVO a mitad de nota
        EPMOTuneProcessor proc; proc.setPlayConfigDetails(2,2,sr,block);
        proc.prepareToPlay(sr,block); setP(proc,"key",9);setP(proc,"scale",1);
        setP(proc,"retuneSpeed",5);setP(proc,"humanize",0);
        std::vector<float> out; double phase=0;
        for(int b=0;b<220;++b){
            if(b==110)setP(proc,"scale",2); // mayor -> menor en vivo
            juce::AudioBuffer<float> buf(2,block);
            for(int i=0;i<block;++i){
                float v=(float)(0.5*std::sin(phase)+0.25*std::sin(2*phase));
                phase+=2*M_PI*365.0/sr;buf.setSample(0,i,v);buf.setSample(1,i,v);}
            juce::MidiBuffer midi;proc.processBlock(buf,midi);
            if(b>=170)for(int i=0;i<block;++i)out.push_back(buf.getSample(0,i));
        }
        double hzLive=measurePitch(out,sr);
        std::cout<<"Cambio Mayor->Menor en vivo: F#4 -> "<<hzLive<<" Hz\n";
        check("Cambio de escala en vivo aplica",std::abs(hzLive-349.23)<10);
    }
    // === v2: Empaste no mete ruido (silencio exacto con empaste 100) ===
    {
        EPMOTuneProcessor proc; proc.setPlayConfigDetails(2,2,sr,block);
        proc.prepareToPlay(sr,block); setP(proc,"empaste",100);
        double maxOut=0;
        for(int b=0;b<60;++b){
            juce::AudioBuffer<float> buf(2,block); buf.clear();
            juce::MidiBuffer midi; proc.processBlock(buf,midi);
            for(int i=0;i<block;++i)maxOut=std::max(maxOut,(double)std::abs(buf.getSample(0,i)));
        }
        std::cout<<"Empaste100 silencio max="<<maxOut<<"\n";
        check("Empaste silencio exacto",maxOut==0.0);
    }

    // === Modern vs Classic: dos caracteres reales y medibles ===
    {
        // Misma entrada con vibrato +-50 cents, retune 20, Flex 50,
        // Humanize 50, Vibrato +80: Modern lo preserva, Classic lo aplana
        // con el escalon clasico aunque los knobs digan lo contrario.
        auto vibMode=[&](float character){
            EPMOTuneProcessor proc; proc.setPlayConfigDetails(2,2,sr,block);
            proc.prepareToPlay(sr,block); setP(proc,"key",9);setP(proc,"scale",1);
            setP(proc,"retuneSpeed",20);setP(proc,"flexTune",50);
            setP(proc,"humanize",50);setP(proc,"naturalVibrato",80);
            setP(proc,"empaste",0);setP(proc,"character",character);
            std::vector<float> out; double phase=0; double rms=0; long cnt=0;
            for(int b=0;b<150;++b){
                juce::AudioBuffer<float> buf(2,block);
                for(int i=0;i<block;++i){double t=(b*block+i)/sr;
                    double f=220*std::pow(2.0,(50*std::sin(2*M_PI*5.5*t))/1200);
                    phase+=2*M_PI*f/sr;
                    float v=(float)(0.5*std::sin(phase)+0.25*std::sin(2*phase)+0.12*std::sin(3*phase));
                    buf.setSample(0,i,v);buf.setSample(1,i,v);}
                juce::MidiBuffer midi;proc.processBlock(buf,midi);
                for(int i=0;i<block;++i){float v=buf.getSample(0,i);out.push_back(v);
                    if(b>=100){rms+=v*v;++cnt;}}
            }
            double mn=1e9,mx=-1e9;
            for(double t=0.8;t<1.5;t+=0.02){
                std::vector<float> w(out.begin()+(int)(t*sr),out.begin()+(int)(t*sr)+1920);
                double c=1200*std::log2(measurePitch(w,sr)/220);
                mn=std::min(mn,c);mx=std::max(mx,c);
            }
            struct R{double pp,rmsDb;}; return R{mx-mn,10*std::log10(rms/cnt)};
        };
        auto vMod=vibMode(0), vCla=vibMode(1);
        std::cout<<"Modern vs Classic vibrato pp: Modern="<<vMod.pp
                 <<" Classic="<<vCla.pp<<" cents | nivel dB Modern="<<vMod.rmsDb
                 <<" Classic="<<vCla.rmsDb<<"\n";
        check("Modern preserva vibrato, Classic lo aplana",
              vMod.pp>55&&vCla.pp<35&&vCla.pp<vMod.pp-30);
        check("Modern/Classic mismo nivel (sin salto dB)",
              std::abs(vMod.rmsDb-vCla.rmsDb)<1.5);
        // Transicion: nota fuera de escala con retune 80 ms; a 0.43 s
        // Classic (retune comprimido ~8.8 ms) ya llego, Modern va en camino
        auto transMode=[&](float character){
            EPMOTuneProcessor proc; proc.setPlayConfigDetails(2,2,sr,block);
            proc.prepareToPlay(sr,block); setP(proc,"key",9);setP(proc,"scale",1);
            setP(proc,"retuneSpeed",80);setP(proc,"flexTune",0);
            setP(proc,"humanize",0);setP(proc,"character",character);
            double phase=0; std::vector<float> out;
            for(int b=0;b<16;++b){ // ~0.17 s: Modern aun en camino
                juce::AudioBuffer<float> buf(2,block);
                for(int i=0;i<block;++i){float v=(float)(0.6*std::sin(phase));
                    phase+=2*M_PI*466.16/sr;buf.setSample(0,i,v);buf.setSample(1,i,v);}
                juce::MidiBuffer midi;proc.processBlock(buf,midi);
                if(b>=11)for(int i=0;i<block;++i)out.push_back(buf.getSample(0,i));
            }
            return measurePitch(out,sr);
        };
        double tMod=transMode(0), tCla=transMode(1);
        std::cout<<"Transicion retune80 a 0.17s: Modern="<<tMod
                 <<" Hz Classic="<<tCla<<" Hz (meta 440)\n";
        check("Classic llega antes (escalon clasico)",tCla<tMod-3&&std::abs(tCla-440)<8);
        // Formante clasico: corrigiendo hacia abajo (466.16->440) el
        // centroide baja en Classic frente a Modern (formante sigue)
        auto cMod=runCfg(466.16,220,[](EPMOTuneProcessor& p){setP(p,"empaste",0);});
        auto cCla=runCfg(466.16,220,[](EPMOTuneProcessor& p){
            setP(p,"empaste",0);setP(p,"character",1);});
        std::cout<<"Formante clasico centroide: Modern="<<cMod.centroid
                 <<" Classic="<<cCla.centroid<<" | hz Modern="<<cMod.hz
                 <<" Classic="<<cCla.hz<<"\n";
        check("Classic formante sigue a la correccion",
              cCla.centroid<cMod.centroid-3&&std::abs(cCla.hz-440)<8);
        // Cambio Modern->Classic EN VIVO sin chasquido ni salto de nivel
        {
            EPMOTuneProcessor proc; proc.setPlayConfigDetails(2,2,sr,block);
            proc.prepareToPlay(sr,block); setP(proc,"key",9);setP(proc,"scale",1);
            setP(proc,"retuneSpeed",20);
            std::vector<float> out; double phase=0;
            for(int b=0;b<120;++b){
                if(b==60)setP(proc,"character",1);
                if(b==90)setP(proc,"character",0);
                juce::AudioBuffer<float> buf(2,block);
                for(int i=0;i<block;++i){
                    float v=(float)(0.5*std::sin(phase)+0.25*std::sin(2*phase));
                    phase+=2*M_PI*445.0/sr;buf.setSample(0,i,v);buf.setSample(1,i,v);}
                juce::MidiBuffer midi;proc.processBlock(buf,midi);
                for(int i=0;i<block;++i)out.push_back(buf.getSample(0,i));
            }
            double maxDelta=0;
            for(size_t i=1;i<out.size();++i)
                maxDelta=std::max(maxDelta,(double)std::abs(out[i]-out[i-1]));
            std::cout<<"Cambio Modern<->Classic en vivo salto max="<<maxDelta<<"\n";
            check("Cambio de modo en vivo sin chasquido",maxDelta<0.15);
        }
        // Silencio exacto y calibracion intactos en Classic
        {
            EPMOTuneProcessor proc; proc.setPlayConfigDetails(2,2,sr,block);
            proc.prepareToPlay(sr,block); setP(proc,"character",1);
            setP(proc,"empaste",100); double maxOut=0;
            for(int b=0;b<60;++b){
                juce::AudioBuffer<float> buf(2,block); buf.clear();
                juce::MidiBuffer midi; proc.processBlock(buf,midi);
                for(int i=0;i<block;++i)
                    maxOut=std::max(maxOut,(double)std::abs(buf.getSample(0,i)));
            }
            std::cout<<"Classic silencio max="<<maxOut<<"\n";
            check("Classic silencio exacto",maxOut==0.0);
        }
        auto calCla=runCfg(440*std::pow(2.0,60.0/1200),220,
            [](EPMOTuneProcessor& p){setP(p,"character",1);setP(p,"empaste",0);});
        double calErr=1200*std::log2(calCla.hz/440);
        std::cout<<"Classic calibracion A4+60c err="<<calErr<<" cents\n";
        check("Classic calibracion < 15 cents",std::abs(calErr)<15);
    }

    std::cout<<(ok?"TEST OK":"TEST FAIL")<<"\n";
    return ok?0:1;
}
