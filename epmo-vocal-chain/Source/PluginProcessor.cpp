#include <juce_audio_formats/juce_audio_formats.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>

using namespace juce;

static std::unique_ptr<AudioParameterFloat> fp(const String& id,const String& name,
    float lo,float hi,float def,const String& suffix=""){
    return std::make_unique<AudioParameterFloat>(ParameterID{id,1},name,
        NormalisableRange<float>(lo,hi),def,AudioParameterFloatAttributes().withLabel(suffix));
}
static std::unique_ptr<AudioParameterBool> bp(const String& id,const String& name,bool def=true){
    return std::make_unique<AudioParameterBool>(ParameterID{id,1},name,def);
}

AudioProcessorValueTreeState::ParameterLayout EPMOVocalChainProcessor::createLayout(){
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto add=[&](auto&& x){ps.push_back(std::move(x));};
    add(fp("inputGain","Entrada",-24,24,0,"dB"));
    add(bp("phaseInv","Inversor de fase",false)); add(bp("pad20","Pad -20 dB",false));
    add(std::make_unique<AudioParameterChoice>(ParameterID{"consoleFlavor",1},"Sabor de consola",
        StringArray{"Británica","Americana","Vintage Cálida","Neutro"},3));
    add(bp("preOn","Preamp On")); add(fp("preDrive","Preamp Drive",0,100,25,"%"));
    add(fp("preTone","Preamp Tono",-100,100,0)); add(fp("preOut","Preamp Salida",-24,24,0,"dB"));
    add(bp("micOn","Mic On"));
    add(std::make_unique<AudioParameterChoice>(ParameterID{"micType",1},"Micrófono",
        StringArray{"Condensador Brillante","Condensador Cálido","Dinámico","Cinta","Neutro",
                    "Condensador Vintage","Tubo Clásico","Dinámico Broadcast",
                    "Condensador Moderno","Tubo Vintage"},0));
    add(fp("micAmount","Mic Cantidad",0,100,70,"%"));
    add(std::make_unique<AudioParameterChoice>(ParameterID{"polarPattern",1},"Patrón polar",
        StringArray{"Cardioide","Omni","Figura-8"},0));
    add(bp("cleanOn","Limpieza On",false));
    add(std::make_unique<AudioParameterChoice>(ParameterID{"humFreq",1},"Anti-zumbido",
        StringArray{"50 Hz","60 Hz"},1));
    add(fp("humAmount","Anti-zumbido Cantidad",0,100,60,"%"));
    add(fp("noiseAmount","Reducción de ruido",0,100,0,"%"));
    add(bp("gateOn","Puerta On",false)); add(fp("gateThresh","Puerta Umbral",-80,0,-45,"dB"));
    add(fp("gateRelease","Puerta Release",10,1000,150,"ms"));
    add(bp("deOn","De-Esser On")); add(fp("deFreq","De-Esser Frec",3000,12000,6500,"Hz"));
    add(fp("deAmount","De-Esser Cantidad",0,100,40,"%"));
    add(bp("eqOn","EQ On")); add(fp("hpFreq","Paso Alto",20,400,70,"Hz"));
    add(fp("lowGain","Graves",-15,15,0,"dB")); add(fp("lowFreq","Graves Frec",40,500,120,"Hz"));
    add(fp("midGain","Medios",-15,15,0,"dB")); add(fp("midFreq","Medios Frec",200,6000,1200,"Hz"));
    add(fp("midQ","Medios Q",0.3f,6,1.0f));
    add(fp("highGain","Agudos",-15,15,2,"dB")); add(fp("highFreq","Agudos Frec",3000,16000,9000,"Hz"));
    add(bp("eqPreComp","EQ antes del compresor",true));
    add(std::make_unique<AudioParameterChoice>(ParameterID{"eqFlavor",1},"Sabor EQ",
        StringArray{"Preciso","Con carácter","Pasivo Vintage"},0));
    add(bp("compOn","Compresor On"));
    add(std::make_unique<AudioParameterChoice>(ParameterID{"compType",1},"Tipo compresor",
        StringArray{"FET rápido","Óptico suave","VCA limpio"},2));
    add(bp("compAll","FET Todo a la vez",false));
    add(fp("compThresh","Comp Umbral",-48,0,-18,"dB"));
    add(fp("compRatio","Comp Ratio",1,20,3)); add(fp("compAttack","Comp Ataque",0.1f,200,10,"ms"));
    add(fp("compRelease","Comp Release",20,1000,150,"ms")); add(fp("compMakeup","Comp Makeup",0,24,3,"dB"));
    add(bp("tuneOn","Autotune On"));
    add(std::make_unique<AudioParameterChoice>(ParameterID{"tuneKey",1},"Tonalidad",
        StringArray{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"},9));
    add(std::make_unique<AudioParameterChoice>(ParameterID{"tuneScale",1},"Escala",
        StringArray{"Mayor","Menor","Cromática"},0));
    add(fp("tuneAmount","Autotune Cantidad",0,100,80,"%"));
    add(fp("tuneSpeed","Autotune Velocidad",0,100,60,"%"));
    add(fp("tuneFormant","Autotune Formante",-100,100,0,"%"));
    add(bp("dblOn","Doubler On",false)); add(fp("dblAmount","Doubler Cantidad",0,100,35,"%"));
    add(fp("dblDetune","Doubler Detune",0,50,12,"cents"));
    add(bp("delayOn","Delay On",false)); add(fp("delayTime","Delay Tiempo",30,1200,320,"ms"));
    add(fp("delayFb","Delay Feedback",0,90,30,"%")); add(fp("delayMix","Delay Mezcla",0,100,15,"%"));
    add(std::make_unique<AudioParameterChoice>(ParameterID{"delayFlavor",1},"Sabor delay",
        StringArray{"Digital","Cinta"},0));
    add(fp("fxDuck","Ducking FX",0,100,0,"%"));
    add(bp("verbOn","Reverb On"));
    add(std::make_unique<AudioParameterChoice>(ParameterID{"verbFlavor",1},"Sabor reverb",
        StringArray{"Sala","Placa","Cámara","Hall Grande"},0));
    add(fp("verbSize","Reverb Tamaño",0,100,55,"%"));
    add(fp("verbDamp","Reverb Damp",0,100,45,"%")); add(fp("verbMix","Reverb Mezcla",0,100,18,"%"));
    add(std::make_unique<AudioParameterChoice>(ParameterID{"riserLength",1},"Riser Longitud",
        StringArray{"1/2 compás","1 compás","2 compases","4 compases"},2));
    add(fp("riserBpm","Riser BPM manual",60,200,120,"BPM"));
    add(std::make_unique<AudioParameterChoice>(ParameterID{"riserSource",1},"Riser Fuente",
        StringArray{"VOCAL","INSTRUMENT"},0));
    add(fp("riserSize","Riser Size",0,100,65,"%")); add(fp("riserTone","Riser Tone",-100,100,0));
    add(fp("riserWidth","Riser Width",0,100,70,"%"));
    add(fp("riserTremolo","Riser Tremolo",0,100,0,"%"));
    add(bp("riserLowCut","Riser Low Cut",true));
    add(fp("riserOut","Riser Output",-24,12,0,"dB"));
    add(std::make_unique<AudioParameterChoice>(ParameterID{"stutterDiv",1},"Stutter División",
        StringArray{"1/4","1/8","1/16","1/32","1/8 tresillo","1/16 tresillo"},2));
    add(fp("stutterReps","Stutter Repeticiones",2,32,8));
    add(fp("stutterPitch","Stutter Pitch",-12,12,0,"st"));
    add(fp("stutterPan","Stutter Paneo alterno",0,100,50,"%"));
    add(fp("stutterFade","Stutter Fundido",0,100,20,"%"));
    add(fp("macroColor","MACRO Color",0,100,0,"%"));
    add(fp("macroCompress","MACRO Comprimir",0,100,0,"%"));
    add(fp("macroAir","MACRO Aire",0,100,0,"%"));
    add(fp("macroFx","MACRO FX",0,100,50,"%"));
    add(bp("limOn","Limitador On")); add(fp("limCeil","Limitador Techo",-12,0,-0.3f,"dB"));
    add(fp("master","Master",-24,12,0,"dB"));
    return {ps.begin(),ps.end()};
}

EPMOVocalChainProcessor::EPMOVocalChainProcessor()
 : AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true)
                                    .withOutput("Output",AudioChannelSet::stereo(),true)),
   apvts(*this,nullptr,"PARAMS",createLayout()) {}

bool EPMOVocalChainProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    auto in=l.getMainInputChannelSet(), out=l.getMainOutputChannelSet();
    return (in==AudioChannelSet::mono()||in==AudioChannelSet::stereo()) && in==out;
}

void EPMOVocalChainProcessor::prepareToPlay(double sampleRate,int){
    sr=sampleRate;
    for(int ch=0;ch<2;++ch){
        for(auto& f:micF[ch])f.reset();
        hpF[ch].reset();lowF[ch].reset();midF[ch].reset();highF[ch].reset();deF[ch].reset();
        shifter[ch].prepare(sr);
        delayBuf[ch].assign((size_t)(sr*2),0.0f); delayPos[ch]=0;
        const int combLens[4]={1557,1617,1491,1422};
        for(int i=0;i<4;++i)combs[ch][i].prepare((int)(combLens[i]*sr/44100.0));
        allpasses[ch][0].prepare((int)(225*sr/44100.0));
        allpasses[ch][1].prepare((int)(556*sr/44100.0));
    }
    for(int ch=0;ch<2;++ch){captureRing[ch].assign((size_t)(sr*20),0.0f);
        dblBuf[ch].assign((size_t)(sr*0.1),0.0f);dblPos[ch]=0;
        humF1[ch].reset();humF2[ch].reset();humF3[ch].reset();}
    capturePos=0;
    detectBuf.assign(4096,0.0f); detectPos=0; detectCounter=0;
    gateEnv=compEnv=deEnv=0; currentRatio=targetRatio=1.0;
    setLatencySamples(2048);
}

void EPMOVocalChainProcessor::updateFilters(){
    // Mic profiles: {type,freq,q,gain} x3 bands, scaled by amount
    struct Band{int type;double f,q,g;};
    static const Band profiles[10][3]={
        {{1,120,0.7,-1.5},{0,4500,0.9,2.5},{2,11000,0.7,4.0}},
        {{1,140,0.7,2.5},{0,350,1.0,1.5},{2,10000,0.7,-2.0}},
        {{1,100,0.7,-3.0},{0,2800,1.0,3.0},{2,9000,0.7,-3.5}},
        {{1,160,0.7,2.0},{0,600,0.8,1.0},{2,8000,0.7,-5.0}},
        {{0,1000,1,0},{0,1000,1,0},{0,1000,1,0}},
        {{1,130,0.7,2.0},{0,3000,0.8,2.0},{2,12000,0.7,2.5}},   // condensador vintage
        {{1,150,0.7,3.0},{0,800,0.7,1.5},{2,9000,0.7,1.0}},     // tubo clásico
        {{1,90,0.7,-4.0},{0,2000,0.9,2.5},{2,8000,0.7,-2.0}},   // dinámico broadcast
        {{1,110,0.7,0.5},{0,6000,0.9,2.0},{2,14000,0.7,3.0}},   // condensador moderno
        {{1,140,0.7,2.5},{0,500,0.7,2.0},{2,10000,0.7,0.5}}};   // tubo vintage
    int mic=jlimit(0,9,(int)p("micType")); double amt=p("micAmount")/100.0;
    int polar=(int)p("polarPattern"); // 0 cardioide 1 omni 2 figura-8
    double polarLow=polar==1?-1.5:(polar==2?1.5:0.0);
    double polarHigh=polar==1?1.0:(polar==2?-1.0:0.0);
    for(int ch=0;ch<2;++ch){
        for(int i=0;i<3;++i){auto& b=profiles[mic][i];
            double extra=i==0?polarLow:(i==2?polarHigh:0.0);
            micF[ch][i].calc(sr,b.f,b.q,b.g*amt+extra*amt,b.type);}
        int flavor=(int)p("consoleFlavor"); // 0 brit 1 amer 2 vintage 3 neutro
        int eqFlavor=(int)p("eqFlavor");    // 0 preciso 1 carácter 2 pasivo vintage
        double qScale=flavor==0?1.3:(flavor==1?0.8:(flavor==2?0.55:1.0));
        double lowG=p("lowGain"),highG=p("highGain")+p("macroAir")/100.0*6.0;
        if(eqFlavor==2){ // pasivo vintage: boost+atten graves simultáneos
            lowG+=3.0;
        }
        hpF[ch].calc(sr,p("hpFreq"),0.707,0,3);
        double lowFreq=p("lowFreq");
        if(eqFlavor==2){ // frecuencias clásicas pasivas 20/30/60/100
            static const double classic[4]={20,30,60,100};
            double best=100,bd=1e9;
            for(double f:classic)if(std::abs(f-lowFreq)<bd){bd=std::abs(f-lowFreq);best=f;}
            lowFreq=best;
        }
        if(flavor==1){ // americano: frecuencias escalonadas
            static const double stepped[6]={50,100,200,400,800,1600};
            double best=100,bd=1e9;
            for(double f:stepped)if(std::abs(f-lowFreq)<bd){bd=std::abs(f-lowFreq);best=f;}
            lowFreq=best;
        }
        lowF[ch].calc(sr,lowFreq,0.8*qScale,lowG,1);
        midF[ch].calc(sr,p("midFreq"),p("midQ")*qScale,p("midGain"),0);
        highF[ch].calc(sr,p("highFreq"),0.8*qScale,highG,2);
        deF[ch].calc(sr,p("deFreq"),0.707,0,3);
        double hum=p("humFreq")<0.5f?50.0:60.0;
        double humAmt=p("humAmount")/100.0;
        humF1[ch].calc(sr,hum,18,-24*humAmt,0);
        humF2[ch].calc(sr,hum*2,18,-18*humAmt,0);
        humF3[ch].calc(sr,hum*3,18,-12*humAmt,0);
        formantF[ch].calc(sr,1200,0.8,p("tuneFormant")/100.0*6.0,0);
    }
}

double EPMOVocalChainProcessor::detectPitch(){
    // Autocorrelation on last 2048 mono samples, 70-500 Hz
    const int N=2048;
    std::vector<float> x(N);
    for(int i=0;i<N;++i){
        int idx=(detectPos-N+i)%4096; if(idx<0)idx+=4096;
        x[i]=detectBuf[(size_t)idx];
    }
    double energy=0; for(float v:x)energy+=v*v;
    if(energy/N<1e-6) return 0;
    int minLag=(int)(sr/500), maxLag=(int)(sr/70);
    double best=-1; int bestLag=0;
    for(int lag=minLag;lag<=maxLag;++lag){
        double c=0; for(int i=0;i<N-lag;++i)c+=x[i]*x[i+lag];
        c/=(N-lag);
        if(c>best){best=c;bestLag=lag;}
    }
    if(bestLag==0||best<0.3*energy/N) return 0;
    // primer pico local fuerte (evita errores de octava hacia abajo)
    auto corrAt=[&](int lag){double c=0;for(int i=0;i<N-lag;++i)c+=x[i]*x[i+lag];return c/(N-lag);};
    for(int lag=minLag+1;lag<bestLag;++lag){
        double c=corrAt(lag);
        if(c>0.92*best&&c>=corrAt(lag-1)&&c>=corrAt(lag+1)){bestLag=lag;break;}
    }
    // parabolic interpolation
    auto corr=[&](int lag){double c=0;for(int i=0;i<N-lag;++i)c+=x[i]*x[i+lag];return c/(N-lag);};
    double a=corr(bestLag-1),b=corr(bestLag),c=corr(bestLag+1);
    double denom=a-2*b+c;
    double shift=std::abs(denom)>1e-12?0.5*(a-c)/denom:0.0;
    shift=jlimit(-1.0,1.0,shift);
    return sr/(bestLag+shift);
}

void EPMOVocalChainProcessor::processBlock(AudioBuffer<float>& buffer,MidiBuffer&){
    ScopedNoDenormals noDenormals;
    int nCh=std::min(2,buffer.getNumChannels());
    int n=buffer.getNumSamples();
    updateFilters();
    float inGain=Decibels::decibelsToGain(p("inputGain"))
        *(p("phaseInv")>0.5f?-1.0f:1.0f)*(p("pad20")>0.5f?0.1f:1.0f);
    float master=Decibels::decibelsToGain(p("master"));
    float ceilLin=Decibels::decibelsToGain(p("limCeil"));
    float inPeak=0,outPeak=0;

    // pitch detection feed (mono sum, pre-chain input) + riser capture ring
    for(int i=0;i<n;++i){
        float mono=0; for(int ch=0;ch<nCh;++ch)mono+=buffer.getSample(ch,i);
        detectBuf[(size_t)detectPos]=mono/(float)nCh;
        detectPos=(detectPos+1)%4096;
        for(int ch=0;ch<2;++ch)
            captureRing[ch][(size_t)capturePos]=buffer.getSample(std::min(ch,nCh-1),i);
        capturePos=(capturePos+1)%(int)captureRing[0].size();
    }
    detectCounter+=n;
    if(p("tuneOn")>0.5f && detectCounter>=512){
        detectCounter=0;
        double hz=detectPitch();
        detectedHz.store((float)hz);
        if(hz>0){
            double midi=69+12*std::log2(hz/440.0);
            int key=(int)p("tuneKey"), scale=(int)p("tuneScale");
            static const int major_[7]={0,2,4,5,7,9,11};
            static const int minor_[7]={0,2,3,5,7,8,10};
            double bestMidi=std::round(midi), bestDist=1e9;
            for(int m=(int)std::floor(midi)-2;m<=(int)std::ceil(midi)+2;++m){
                int pc=((m%12)+12)%12; int rel=((pc-key)%12+12)%12; bool in=false;
                if(scale==2)in=true;
                else {auto& sc=scale==0?major_:minor_; for(int s:sc)if(s==rel)in=true;}
                if(in && std::abs(m-midi)<bestDist){bestDist=std::abs(m-midi);bestMidi=m;}
            }
            double cents=(bestMidi-midi)*100.0*(p("tuneAmount")/100.0);
            correctionCents.store((float)cents);
            targetRatio=std::pow(2.0,cents/1200.0);
        } else { targetRatio=1.0; correctionCents.store(0); }
    }
    double speed=p("tuneSpeed")/100.0;
    double smooth=std::pow(0.001,1.0/std::max(1.0,sr*(0.005+ (1-speed)*0.4))); // per-sample coeff
    // applied per block below approx:
    double blockCoeff=1-std::pow(smooth,n);
    currentRatio+=(targetRatio-currentRatio)*blockCoeff;

    int flavor=(int)p("consoleFlavor");
    float flavorDrive=flavor==2?1.6f:(flavor==1?1.25f:(flavor==0?0.9f:1.0f));
    float drive=(1.0f+(p("preDrive")+p("macroColor")*0.6f)/100.0f*24.0f)*flavorDrive;
    float tone=p("preTone")/100.0f;
    float preOut=Decibels::decibelsToGain(p("preOut"));
    float gateThresh=Decibels::decibelsToGain(p("gateThresh"));
    float gateRel=std::exp(-1.0f/(float)(sr*p("gateRelease")/1000.0));
    int compType=(int)p("compType"); // 0 FET 1 óptico 2 VCA
    bool compAll=p("compAll")>0.5f&&compType==0;
    float compThreshDb=p("compThresh")-p("macroCompress")/100.0f*12.0f;
    float ratio=compAll?20.0f:p("compRatio")*(compType==1?0.6f:1.0f);
    // FET clásico: ataque 20-800 µs, release 50-1100 ms (mapeo del knob)
    // Óptico: ataque ~10 ms, release en dos etapas dependiente del programa
    float atkMs=compType==0?0.02f+(p("compAttack")/200.0f)*0.78f
              :(compType==1?10.0f:p("compAttack"));
    float relMs=compType==0?50.0f+(p("compRelease")/1000.0f)*1050.0f
              :(compType==1?300.0f:p("compRelease"));
    float atk=std::exp(-1.0f/(float)(sr*atkMs/1000.0));
    float rel=std::exp(-1.0f/(float)(sr*relMs/1000.0));
    float makeup=Decibels::decibelsToGain(p("compMakeup"));
    int delaySamples=jlimit(1,(int)delayBuf[0].size()-1,(int)(sr*p("delayTime")/1000.0));
    float delayFb=p("delayFb")/100.0f, delayMix=p("delayMix")/100.0f;
    float verbMix=p("verbMix")/100.0f;
    float verbFb=0.7f+p("verbSize")/100.0f*0.28f;
    float verbDamp=p("verbDamp")/100.0f*0.8f;

    for(int i=0;i<n;++i){
        // linked envelope from mono
        float mono=0; for(int ch=0;ch<nCh;++ch)mono+=buffer.getSample(ch,i)*inGain;
        mono/=(float)nCh; inPeak=std::max(inPeak,std::abs(mono));
        float aMono=std::abs(mono);
        gateEnv=std::max(aMono,gateEnv*gateRel);
        float gateGain=1.0f;
        if(p("gateOn")>0.5f){
            float over=gateEnv/std::max(1e-6f,gateThresh);
            gateGain=jlimit(0.0f,1.0f,over*over);
        }
        if(compType==1&&aMono<=compEnv){
            // release óptico en dos etapas: rápido al principio, lento después
            float relSlow=std::exp(-1.0f/(float)(sr*1.5));
            float coeff=compEnv>0.2f?rel:relSlow;
            compEnv=coeff*compEnv+(1-coeff)*aMono;
        } else
            compEnv=aMono>compEnv? atk*compEnv+(1-atk)*aMono : rel*compEnv+(1-rel)*aMono;
        float compGain=1.0f;
        if(p("compOn")>0.5f && compEnv>1e-6f){
            float envDb=Decibels::gainToDecibels(compEnv);
            float over=envDb-compThreshDb;
            float knee=compType==1?12.0f:(compType==0?2.0f:6.0f);
            float gr=0;
            if(over>knee/2)gr=(over)*(1.0f-1.0f/ratio);
            else if(over>-knee/2)gr=(1.0f-1.0f/ratio)*(over+knee/2)*(over+knee/2)/(2*knee);
            if(compAll)gr*=1.4f;
            lastCompGr.store(gr);
            compGain=Decibels::decibelsToGain(-gr)*makeup;
        }
        for(int ch=0;ch<nCh;++ch){
            float x=buffer.getSample(ch,i)*inGain;
            if(p("preOn")>0.5f){
                float sat=std::tanh(x*drive)/std::tanh(std::min(drive,4.0f));
                // tone: tilt via simple blend with differentiated (bright) / integrated approx
                x=(sat + tone*0.25f*sat*std::abs(sat))*preOut;
            }
            if(p("micOn")>0.5f) for(auto& f:micF[ch]) x=f.process(x);
            if(p("cleanOn")>0.5f){
                x=humF1[ch].process(x);x=humF2[ch].process(x);x=humF3[ch].process(x);
                float nr=p("noiseAmount")/100.0f;
                if(nr>0){ // expansor descendente sencillo
                    float g=jlimit(0.0f,1.0f,gateEnv/0.02f);
                    x*= (1-nr)+nr*g*g;
                }
            }
            x*=gateGain;
            if(p("deOn")>0.5f){
                float hp=deF[ch].process(x);
                if(ch==0) deEnv=std::max(std::abs(hp),deEnv*0.999f);
                float red=jlimit(0.0f,0.9f,(deEnv-0.05f)*3.0f)*(p("deAmount")/100.0f);
                x-=hp*red;
            }
            auto applyEq=[&](float v){
                if(p("eqOn")>0.5f){
                    v=hpF[ch].process(v); v=lowF[ch].process(v);
                    v=midF[ch].process(v); v=highF[ch].process(v);
                }
                return v;
            };
            if(p("eqPreComp")>0.5f){ x=applyEq(x); x*=compGain; }
            else { x*=compGain; x=applyEq(x); }
            if(compAll) x=std::tanh(x*1.8f)*0.75f;
            if(p("tuneOn")>0.5f) x=formantF[ch].process(shifter[ch].process(x,currentRatio));
            else { shifter[ch].process(x,1.0); }
            if(p("dblOn")>0.5f){
                auto& db=dblBuf[ch];int sz=(int)db.size();
                double mod=std::sin(dblPhase+(ch?M_PI:0))*(p("dblDetune")/50.0)*0.004*sr;
                int dly=jlimit(1,sz-1,(int)(0.018*sr+mod));
                int rp=(dblPos[ch]-dly+sz)%sz;
                float wet=db[(size_t)rp];
                db[(size_t)dblPos[ch]]=x;dblPos[ch]=(dblPos[ch]+1)%sz;
                float amt=p("dblAmount")/100.0f;
                x=x*(1-amt*0.5f)+wet*amt*0.7f;
                if(ch==0)dblPhase+=2*M_PI*0.6/sr;
            }
            float dry=x;
            float duck=1.0f-(p("fxDuck")/100.0f)*jlimit(0.0f,1.0f,compEnv*4.0f)*0.85f;
            float fxScale=(p("macroFx")/50.0f)*duck;
            if(p("delayOn")>0.5f){
                bool tape=p("delayFlavor")>0.5f;
                int ds=delaySamples;
                if(tape)ds=jlimit(1,(int)delayBuf[ch].size()-1,
                    delaySamples+(int)(std::sin(tapePhase)*0.0015*sr)
                                +(int)(std::sin(tapePhase*7.3)*0.0004*sr));
                auto& db=delayBuf[ch]; int rp=(delayPos[ch]-ds+(int)db.size())%(int)db.size();
                float d=db[(size_t)rp];
                float fbSig=tape?std::tanh(d*1.6f)*0.8f:d;
                db[(size_t)delayPos[ch]]=dry+fbSig*delayFb;
                delayPos[ch]=(delayPos[ch]+1)%(int)db.size();
                float mix=jlimit(0.0f,1.0f,delayMix*fxScale);
                x=dry*(1-mix)+d*mix;
                if(ch==0)tapePhase+=2*M_PI*0.9/sr;
            }
            if(p("verbOn")>0.5f){
                int vf=(int)p("verbFlavor"); // 0 sala 1 placa 2 cámara 3 hall
                float fbScale=vf==3?1.06f:(vf==1?0.96f:(vf==2?0.9f:1.0f));
                float dampScale=vf==1?0.6f:(vf==3?1.2f:1.0f);
                float v=0; for(auto& c:combs[ch])
                    v+=c.process(dry,jlimit(0.0f,0.98f,verbFb*fbScale),
                                 jlimit(0.0f,0.95f,verbDamp*dampScale));
                v*=0.25f;
                for(auto& ap:allpasses[ch])v=ap.process(v,vf==1?0.65f:0.5f);
                float mix=jlimit(0.0f,1.0f,verbMix*fxScale);
                x=x*(1-mix)+v*mix;
            }
            x*=master;
            if(p("limOn")>0.5f) x=ceilLin*std::tanh(x/ceilLin);
            if(!std::isfinite(x))x=0;
            outPeak=std::max(outPeak,std::abs(x));
            buffer.setSample(ch,i,x);
        }
    }
    // riser preview playback
    int pp=previewPos.load();
    if(pp>=0){
        ScopedLock sl(riserLock);
        auto& src=previewSource.load()==1?stutterBuffer:riserBuffer;
        if(!src[0].empty()){
            for(int i=0;i<n && pp<(int)src[0].size();++i,++pp)
                for(int ch=0;ch<nCh;++ch)
                    buffer.addSample(ch,i,src[ch][(size_t)pp]);
            previewPos.store(pp>=(int)src[0].size()?-1:pp);
        } else previewPos.store(-1);
    }
    inLevel.store(inPeak); outLevel.store(outPeak);
}

void EPMOVocalChainProcessor::captureAndGenerateRiser(){
    double bpm=p("riserBpm");
    if(auto* ph=getPlayHead()){
        if(auto pos=ph->getPosition()){
            if(auto hostBpm=pos->getBpm()) if(*hostBpm>20) bpm=*hostBpm;
        }
    }
    static const double barsArr[4]={0.5,1.0,2.0,4.0};
    double bars=barsArr[jlimit(0,3,(int)p("riserLength"))];
    double durSec=bars*4.0*60.0/bpm;
    int len=jlimit(1024,(int)(sr*20),(int)(durSec*sr));
    // snapshot last len samples from capture ring
    std::array<std::vector<float>,2> frag;
    for(int ch=0;ch<2;++ch){
        frag[ch].assign((size_t)len,0.0f);
        int ringSize=(int)captureRing[ch].size();
        for(int i=0;i<len;++i){
            int idx=(capturePos-len+i)%ringSize; if(idx<0)idx+=ringSize;
            frag[ch][(size_t)i]=captureRing[ch][(size_t)idx];
        }
    }
    // reverb wash on fragment (Schroeder), source-dependent filtering
    bool vocal=p("riserSource")<0.5f;
    float size=p("riserSize")/100.0f;
    float fb=0.72f+size*0.26f;
    float damp=vocal?0.55f:0.35f;
    std::array<std::vector<float>,2> wet;
    for(int ch=0;ch<2;++ch){
        std::array<epmo::Comb,4> combs; std::array<epmo::Allpass,2> aps;
        const int combLens[4]={1557,1617,1491,1422};
        for(int i=0;i<4;++i)combs[i].prepare((int)(combLens[i]*sr/44100.0*(0.7+size*0.8)));
        aps[0].prepare((int)(225*sr/44100.0)); aps[1].prepare((int)(556*sr/44100.0));
        epmo::Biquad srcF; srcF.calc(sr,vocal?250.0:60.0,0.707,0,3);
        wet[ch].assign((size_t)len,0.0f);
        for(int i=0;i<len;++i){
            float x=srcF.process(frag[ch][(size_t)i]);
            float v=0; for(auto& c:combs)v+=c.process(x,fb,damp);
            v*=0.25f; for(auto& ap:aps)v=ap.process(v,0.5f);
            wet[ch][(size_t)i]=v;
        }
    }
    // reverse + growing fade + tone + width + tremolo + lowcut
    float tone=p("riserTone")/100.0f;
    float width=p("riserWidth")/100.0f;
    float trem=p("riserTremolo")/100.0f;
    float outGain=Decibels::decibelsToGain(p("riserOut"));
    std::array<std::vector<float>,2> riser;
    for(int ch=0;ch<2;++ch)riser[ch].assign((size_t)len,0.0f);
    epmo::Biquad toneF[2], lcF[2];
    double toneFreq=4000.0*std::pow(2.0,tone*1.5);
    for(int ch=0;ch<2;++ch){
        toneF[ch].calc(sr,toneFreq,0.707,0,4);
        lcF[ch].calc(sr,vocal?180.0:80.0,0.707,0,3);
    }
    float peak=0;
    for(int i=0;i<len;++i){
        double t=(double)i/len;
        float fade=(float)std::pow(t,1.6);
        float tremGain=1.0f-trem*0.7f*(0.5f+0.5f*std::sin((float)(2*M_PI*(2.0+6.0*t)*i/sr)));
        float l=wet[0][(size_t)(len-1-i)], r=wet[1][(size_t)(len-1-i)];
        float mid=(l+r)*0.5f, side=(l-r)*0.5f;
        l=mid+side*width*1.6f; r=mid-side*width*1.6f;
        float vals[2]={l,r};
        for(int ch=0;ch<2;++ch){
            float v=toneF[ch].process(vals[ch]);
            if(p("riserLowCut")>0.5f)v=lcF[ch].process(v);
            v*=fade*tremGain;
            riser[ch][(size_t)i]=v;
            peak=std::max(peak,std::abs(v));
        }
    }
    float norm=peak>1e-6f? (0.89f/peak)*outGain : outGain;
    for(int ch=0;ch<2;++ch)for(auto& v:riser[ch])v*=norm;
    ScopedLock sl(riserLock);
    riserBuffer=std::move(riser);
    riserDurationSec=durSec;
    previewPos.store(-1);
}

void EPMOVocalChainProcessor::startRiserPreview(){
    ScopedLock sl(riserLock);
    if(!riserBuffer[0].empty()){previewSource.store(0);previewPos.store(0);}
}
void EPMOVocalChainProcessor::startStutterPreview(){
    ScopedLock sl(riserLock);
    if(!stutterBuffer[0].empty()){previewSource.store(1);previewPos.store(0);}
}

void EPMOVocalChainProcessor::captureAndGenerateStutter(){
    double bpm=p("riserBpm");
    if(auto* ph=getPlayHead())if(auto pos=ph->getPosition())
        if(auto hb=pos->getBpm())if(*hb>20)bpm=*hb;
    static const double divBeats[6]={1.0,0.5,0.25,0.125,1.0/3,1.0/6};
    double beatSec=60.0/bpm;
    double fragSec=divBeats[jlimit(0,5,(int)p("stutterDiv"))]*beatSec;
    int fragLen=jlimit(256,(int)(sr*4),(int)(fragSec*sr));
    int reps=jlimit(2,32,(int)std::round(p("stutterReps")));
    double pitchRatio=std::pow(2.0,p("stutterPitch")/12.0);
    // fragmento: últimos fragLen de la captura compartida
    std::array<std::vector<float>,2> frag;
    for(int ch=0;ch<2;++ch){
        frag[ch].assign((size_t)fragLen,0.0f);
        int ring=(int)captureRing[ch].size();
        for(int i=0;i<fragLen;++i){
            int idx=(capturePos-fragLen+i)%ring;if(idx<0)idx+=ring;
            frag[ch][(size_t)i]=captureRing[ch][(size_t)idx];
        }
    }
    int total=fragLen*reps;
    std::array<std::vector<float>,2> out;
    for(int ch=0;ch<2;++ch)out[ch].assign((size_t)total,0.0f);
    float panAmt=p("stutterPan")/100.0f;
    float fadeAmt=p("stutterFade")/100.0f;
    for(int r=0;r<reps;++r){
        float pan=(r%2==0?-1.0f:1.0f)*panAmt;
        float gL=std::sqrt(0.5f*(1-pan)),gR=std::sqrt(0.5f*(1+pan));
        float repFade=1.0f-fadeAmt*0.7f*((float)r/std::max(1,reps-1));
        for(int i=0;i<fragLen;++i){
            double srcPos=i*pitchRatio;
            int si=(int)srcPos;double sf=srcPos-si;
            float vals[2]={0,0};
            for(int ch=0;ch<2;++ch){
                if(si<fragLen-1)
                    vals[ch]=(float)(frag[ch][(size_t)si]*(1-sf)+frag[ch][(size_t)si+1]*sf);
                else if(si<fragLen)vals[ch]=frag[ch][(size_t)si];
            }
            float edge=jlimit(0.0f,1.0f,std::min(i,fragLen-1-i)/64.0f);
            out[0][(size_t)(r*fragLen+i)]=vals[0]*gL*1.414f*repFade*edge;
            out[1][(size_t)(r*fragLen+i)]=vals[1]*gR*1.414f*repFade*edge;
        }
    }
    ScopedLock sl(riserLock);
    stutterBuffer=std::move(out);
    stutterDurationSec=total/sr;
    previewPos.store(-1);
}
std::vector<float> EPMOVocalChainProcessor::getStutterPeaks(int numPeaks) const {
    ScopedLock sl(riserLock);
    std::vector<float> peaks((size_t)numPeaks,0.0f);
    if(stutterBuffer[0].empty())return peaks;
    int len=(int)stutterBuffer[0].size();
    for(int i=0;i<numPeaks;++i){
        int s=i*len/numPeaks,e=std::max(s+1,(i+1)*len/numPeaks);float pk=0;
        for(int j=s;j<e;++j)pk=std::max(pk,std::abs(stutterBuffer[0][(size_t)j]));
        peaks[(size_t)i]=pk;
    }
    return peaks;
}
bool EPMOVocalChainProcessor::exportStutterWav(const File& file){
    ScopedLock sl(riserLock);
    if(stutterBuffer[0].empty())return false;
    file.deleteFile();
    std::unique_ptr<FileOutputStream> stream(file.createOutputStream());
    if(stream==nullptr)return false;
    WavAudioFormat wav;
    std::unique_ptr<AudioFormatWriter> writer(wav.createWriterFor(stream.release(),sr,2,24,{},0));
    if(writer==nullptr)return false;
    AudioBuffer<float> buf(2,(int)stutterBuffer[0].size());
    for(int ch=0;ch<2;++ch)buf.copyFrom(ch,0,stutterBuffer[ch].data(),(int)stutterBuffer[ch].size());
    return writer->writeFromAudioSampleBuffer(buf,0,buf.getNumSamples());
}

std::vector<float> EPMOVocalChainProcessor::getRiserPeaks(int numPeaks) const {
    ScopedLock sl(riserLock);
    std::vector<float> peaks((size_t)numPeaks,0.0f);
    if(riserBuffer[0].empty())return peaks;
    int len=(int)riserBuffer[0].size();
    for(int i=0;i<numPeaks;++i){
        int start=i*len/numPeaks, end=std::max(start+1,(i+1)*len/numPeaks);
        float pk=0;
        for(int j=start;j<end;++j)pk=std::max(pk,std::abs(riserBuffer[0][(size_t)j]));
        peaks[(size_t)i]=pk;
    }
    return peaks;
}

bool EPMOVocalChainProcessor::exportRiserWav(const File& file){
    ScopedLock sl(riserLock);
    if(riserBuffer[0].empty())return false;
    file.deleteFile();
    std::unique_ptr<FileOutputStream> stream(file.createOutputStream());
    if(stream==nullptr)return false;
    WavAudioFormat wav;
    std::unique_ptr<AudioFormatWriter> writer(wav.createWriterFor(stream.release(),sr,2,24,{},0));
    if(writer==nullptr)return false;
    AudioBuffer<float> buf(2,(int)riserBuffer[0].size());
    for(int ch=0;ch<2;++ch)buf.copyFrom(ch,0,riserBuffer[ch].data(),(int)riserBuffer[ch].size());
    return writer->writeFromAudioSampleBuffer(buf,0,buf.getNumSamples());
}

AudioProcessorEditor* EPMOVocalChainProcessor::createEditor(){
    return new EPMOVocalChainEditor(*this);
}
void EPMOVocalChainProcessor::getStateInformation(MemoryBlock& dest){
    auto state=apvts.copyState();
    std::unique_ptr<XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml,dest);
}
void EPMOVocalChainProcessor::setStateInformation(const void* data,int size){
    std::unique_ptr<XmlElement> xml(getXmlFromBinary(data,size));
    if(xml && xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(ValueTree::fromXml(*xml));
}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new EPMOVocalChainProcessor(); }
