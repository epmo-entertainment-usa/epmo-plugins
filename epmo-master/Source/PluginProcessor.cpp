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

AudioProcessorValueTreeState::ParameterLayout EPMOMasterProcessor::createLayout(){
    std::vector<std::unique_ptr<RangedAudioParameter>> ps;
    auto add=[&](auto&& x){ps.push_back(std::move(x));};
    add(fp("inputGain","Entrada",-24,24,0,"dB"));
    add(std::make_unique<AudioParameterChoice>(ParameterID{"target",1},"Objetivo",
        StringArray{"Streaming -14 LUFS","Club/EDM -8 LUFS","CD -9 LUFS","Streaming -16 LUFS"},0));
    add(bp("eqOn","EQ On")); add(fp("hpFreq","Paso Alto",10,120,25,"Hz"));
    add(fp("lowGain","Graves",-12,12,0,"dB")); add(fp("midGain","Medios",-12,12,0,"dB"));
    add(fp("highGain","Agudos",-12,12,0,"dB"));
    add(bp("tapeOn","Cinta On",false)); add(fp("tapeAmount","Cinta Cantidad",0,100,35,"%"));
    add(bp("busOn","Bus Comp On"));
    add(std::make_unique<AudioParameterChoice>(ParameterID{"busFlavor",1},"Sabor bus",
        StringArray{"FET rápido","Óptico suave","VCA limpio"},2));
    add(fp("busScFreq","Sidechain Filtro",20,500,80,"Hz"));
    add(fp("busThresh","Bus Umbral",-36,0,-16,"dB"));
    add(fp("busRatio","Bus Ratio",1,10,2)); add(fp("busAttack","Bus Ataque",0.1f,200,30,"ms"));
    add(fp("busRelease","Bus Release",20,1000,200,"ms")); add(fp("busMakeup","Bus Makeup",0,18,0,"dB"));
    add(bp("mbOn","Multibanda On")); add(fp("mbAmount","Multibanda Cantidad",0,100,40,"%"));
    add(fp("mbLow","MB Graves",-12,12,0,"dB")); add(fp("mbMid","MB Medios",-12,12,0,"dB"));
    add(fp("mbHigh","MB Agudos",-12,12,0,"dB"));
    add(bp("excOn","Excitador On",false)); add(fp("excAmount","Excitador Cantidad",0,100,25,"%"));
    add(bp("imgOn","Imagen On")); add(fp("width","Ancho Estéreo",0,200,100,"%"));
    add(bp("monoBass","Mono en Graves",true)); add(fp("monoFreq","Mono Frec",40,400,120,"Hz"));
    add(bp("spaceOn","Espacial 3D On",false)); add(fp("spaceAmount","Espacial Cantidad",0,100,30,"%"));
    add(fp("spaceDepth","Espacial Profundidad",0,100,50,"%"));
    add(bp("dynEqOn","EQ Dinámico On",false));
    add(fp("dynEqFreq","DynEQ Frecuencia",100,12000,3000,"Hz"));
    add(fp("dynEqAmount","DynEQ Cantidad",0,100,50,"%"));
    add(std::make_unique<AudioParameterChoice>(ParameterID{"listenCheck",1},"Escucha",
        StringArray{"Normal","Mono","Teléfono","Coche","Auriculares"},0));
    add(fp("refLevel","Nivel referencia",-24,0,-14,"LUFS"));
    add(bp("limOn","Limitador On")); add(fp("limCeil","Techo True Peak",-6,0,-1.0f,"dBTP"));
    add(fp("limDrive","Limitador Drive",0,24,0,"dB"));
    add(fp("outputGain","Salida",-24,12,0,"dB"));
    return {ps.begin(),ps.end()};
}

EPMOMasterProcessor::EPMOMasterProcessor()
 : AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true)
                                    .withOutput("Output",AudioChannelSet::stereo(),true)),
   apvts(*this,nullptr,"PARAMS",createLayout()) {}

bool EPMOMasterProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    auto in=l.getMainInputChannelSet(),out=l.getMainOutputChannelSet();
    return (in==AudioChannelSet::mono()||in==AudioChannelSet::stereo())&&in==out;
}
float EPMOMasterProcessor::targetLufs() const {
    static const float t[4]={-14,-8,-9,-16};
    return t[jlimit(0,3,(int)p("target"))];
}
void EPMOMasterProcessor::resetMeters(){
    integratedEnergy=0;integratedCount=0;tpPeak=0;spPeak=0;
    corrLR=corrLL=corrRR=0;corrCount=0;
    bandEnergy[0]=bandEnergy[1]=bandEnergy[2]=0;
    analysisPeak=0;analysisRms=0;analysisCount=0;
    std::fill(energyRing.begin(),energyRing.end(),0.0f);
}
void EPMOMasterProcessor::prepareToPlay(double sampleRate,int){
    sr=sampleRate;
    for(int ch=0;ch<2;++ch){
        hpF[ch].reset();lowF[ch].reset();midF[ch].reset();highF[ch].reset();
        mbLp1[ch].reset();mbHp1[ch].reset();mbLp2[ch].reset();mbHp2[ch].reset();
        monoBassLp[ch].reset();kShelf[ch].reset();kHp[ch].reset();
        anLp[ch].reset();anHp[ch].reset();
        // K-weighting aprox BS.1770: shelf +4dB @1681Hz, HP @38Hz
        kShelf[ch].calc(sr,1681,0.707,4.0,2);
        kHp[ch].calc(sr,38,0.5,0,3);
        anLp[ch].calc(sr,200,0.707,0,4);
        anHp[ch].calc(sr,3000,0.707,0,3);
        erBuf[ch].assign((size_t)(sr*0.3),0.0f);erPos[ch]=0;
    }
    energyRing.assign(300,0.0f);energyPos=0; // 300 x 10ms = 3s
    mbEnv={0,0,0};busEnv=0;
    resetMeters();
}
void EPMOMasterProcessor::updateFilters(){
    for(int ch=0;ch<2;++ch){
        hpF[ch].calc(sr,p("hpFreq"),0.707,0,3);
        lowF[ch].calc(sr,100,0.8,p("lowGain"),1);
        midF[ch].calc(sr,1000,0.7,p("midGain"),0);
        highF[ch].calc(sr,10000,0.8,p("highGain"),2);
        mbLp1[ch].calc(sr,200,0.707,0,4); mbHp1[ch].calc(sr,200,0.707,0,3);
        mbLp2[ch].calc(sr,3000,0.707,0,4); mbHp2[ch].calc(sr,3000,0.707,0,3);
        monoBassLp[ch].calc(sr,p("monoFreq"),0.707,0,4);
        dynBand[ch].calc(sr,p("dynEqFreq"),1.2,0,0);
        int listen=(int)p("listenCheck");
        double lpF=listen==2?3500:(listen==3?6000:18000);
        double hpFq=listen==2?400:(listen==3?120:20);
        listenLp[ch].calc(sr,lpF,0.707,0,4);
        listenHp[ch].calc(sr,hpFq,0.707,0,3);
    }
    scHp.calc(sr,p("busScFreq"),0.707,0,3);
}

void EPMOMasterProcessor::processBlock(AudioBuffer<float>& buffer,MidiBuffer&){
    ScopedNoDenormals nd;
    int nCh=std::min(2,buffer.getNumChannels()),n=buffer.getNumSamples();
    updateFilters();
    float inGain=Decibels::decibelsToGain(p("inputGain"));
    float outGain=Decibels::decibelsToGain(p("outputGain"));
    float ceilLin=Decibels::decibelsToGain(p("limCeil"));
    float drive=Decibels::decibelsToGain(p("limDrive"));
    float width=p("width")/100.0f;
    float mbAmt=p("mbAmount")/100.0f;
    float excAmt=p("excAmount")/100.0f;
    float spaceAmt=p("spaceAmount")/100.0f,spaceDepth=p("spaceDepth")/100.0f;
    float atk=std::exp(-1.0f/(float)(sr*p("busAttack")/1000.0));
    float rel=std::exp(-1.0f/(float)(sr*p("busRelease")/1000.0));
    float maxGr=0;
    double blockKEnergy=0;

    for(int i=0;i<n;++i){
        float in[2]={buffer.getSample(0,i)*inGain,
                     nCh>1?buffer.getSample(1,i)*inGain:buffer.getSample(0,i)*inGain};
        // análisis (entrada)
        {
            float mono=(in[0]+in[1])*0.5f;
            float lo=anLp[0].process(mono),hi=anHp[0].process(mono);
            float mid=mono-lo-hi;
            bandEnergy[0]+=lo*lo;bandEnergy[1]+=mid*mid;bandEnergy[2]+=hi*hi;
            analysisPeak=std::max(analysisPeak,(double)std::abs(mono));
            analysisRms+=mono*mono;analysisCount++;
        }
        float x[2]={in[0],in[1]};
        if(p("eqOn")>0.5f)for(int ch=0;ch<2;++ch){
            x[ch]=hpF[ch].process(x[ch]);x[ch]=lowF[ch].process(x[ch]);
            x[ch]=midF[ch].process(x[ch]);x[ch]=highF[ch].process(x[ch]);
        }
        if(p("tapeOn")>0.5f){
            float amt=p("tapeAmount")/100.0f;
            for(int ch=0;ch<2;++ch)
                x[ch]=x[ch]*(1-amt*0.6f)+std::tanh(x[ch]*(1+amt*2.2f))*amt*0.6f;
        }
        // bus glue con sidechain filtrado y sabor
        float mono=(x[0]+x[1])*0.5f;
        float sc=scHp.process(mono),aMono=std::abs(sc);
        int busFlavor=(int)p("busFlavor");
        float atkF=busFlavor==0?0.25f:(busFlavor==1?4.0f:1.0f);
        float atkE=std::pow(atk,1.0f/atkF),relE=std::pow(rel,1.0f/(busFlavor==1?2.5f:1.0f));
        busEnv=aMono>busEnv?atkE*busEnv+(1-atkE)*aMono:relE*busEnv+(1-relE)*aMono;
        if(p("busOn")>0.5f&&busEnv>1e-6f){
            float envDb=Decibels::gainToDecibels(busEnv);
            float g=Decibels::decibelsToGain(p("busMakeup"));
            float ratioEff=p("busRatio")*(busFlavor==1?0.6f:1.0f);
            if(envDb>p("busThresh")){
                float gr=(envDb-p("busThresh"))*(1-1/ratioEff);
                maxGr=std::max(maxGr,gr);
                g*=Decibels::decibelsToGain(-gr);
            }
            x[0]*=g;x[1]*=g;
            if(busFlavor==0){x[0]=std::tanh(x[0]*1.3f)*0.85f;x[1]=std::tanh(x[1]*1.3f)*0.85f;}
        }
        // multibanda 3 bandas
        if(p("mbOn")>0.5f){
            float bandGainDb[3]={p("mbLow"),p("mbMid"),p("mbHigh")};
            float out[2]={0,0};
            for(int ch=0;ch<2;++ch){
                float lo=mbLp1[ch].process(x[ch]);
                float rest=mbHp1[ch].process(x[ch]);
                float mid=mbLp2[ch].process(rest);
                float hi=mbHp2[ch].process(rest);
                float bands[3]={lo,mid,hi};
                for(int b=0;b<3;++b){
                    if(ch==0){
                        float a=std::abs(bands[b]);
                        mbEnv[b]=a>mbEnv[b]?0.999f*mbEnv[b]+0.001f*a:0.99995f*mbEnv[b];
                    }
                    float g=Decibels::decibelsToGain(bandGainDb[b]);
                    if(mbEnv[b]>0.25f)
                        g*=Decibels::decibelsToGain(-mbAmt*6.0f*
                            jlimit(0.0f,1.0f,(Decibels::gainToDecibels(mbEnv[b])+12.0f)/12.0f));
                    out[ch]+=bands[b]*g;
                }
            }
            x[0]=out[0];x[1]=out[1];
        }
        if(p("excOn")>0.5f)for(int ch=0;ch<2;++ch)
            x[ch]=x[ch]*(1-excAmt*0.5f)+std::tanh(x[ch]*2.5f)*excAmt*0.5f;
        // imagen estéreo + mono graves
        if(p("imgOn")>0.5f){
            float mid=(x[0]+x[1])*0.5f,side=(x[0]-x[1])*0.5f;
            if(p("monoBass")>0.5f){
                float sideLow=monoBassLp[0].process(side);
                side-=sideLow;
            }
            x[0]=mid+side*width;x[1]=mid-side*width;
        }
        // ESPACIAL 3D: reflexiones tempranas cruzadas + ensanchamiento
        if(p("spaceOn")>0.5f){
            int taps[3]={(int)(sr*(0.011+0.02*spaceDepth)),
                         (int)(sr*(0.023+0.035*spaceDepth)),
                         (int)(sr*(0.041+0.05*spaceDepth))};
            float wet[2]={0,0};
            for(int ch=0;ch<2;++ch){
                auto& buf=erBuf[ch];int sz=(int)buf.size();
                float v=0;
                for(int t=0;t<3;++t){
                    int rp=(erPos[ch]-taps[t]+sz)%sz;
                    v+=buf[(size_t)rp]*(0.5f-0.13f*t);
                }
                wet[ch]=v;
                buf[(size_t)erPos[ch]]=x[1-ch]*0.8f+x[ch]*0.2f; // cruce estéreo
                erPos[ch]=(erPos[ch]+1)%sz;
            }
            x[0]=x[0]*(1-spaceAmt*0.4f)+wet[0]*spaceAmt;
            x[1]=x[1]*(1-spaceAmt*0.4f)+wet[1]*spaceAmt;
        }
        // EQ dinámico: atenúa la banda cuando sobresale
        if(p("dynEqOn")>0.5f){
            float bandMono=dynBand[0].process((x[0]+x[1])*0.5f);
            float a=std::abs(bandMono);
            dynEnv=a>dynEnv?0.999f*dynEnv+0.001f*a:0.9999f*dynEnv;
            float red=jlimit(0.0f,0.85f,(dynEnv-0.08f)*2.5f)*(p("dynEqAmount")/100.0f);
            for(int ch=0;ch<2;++ch){
                float band=ch==0?bandMono:dynBand[ch].process(x[ch]);
                x[ch]-=band*red;
            }
        }
        // limitador true peak (drive + soft clip + techo duro)
        for(int ch=0;ch<2;++ch){
            float v=x[ch]*drive*outGain;
            if(p("limOn")>0.5f){
                v=ceilLin*std::tanh(v/ceilLin);
                v=jlimit(-ceilLin,ceilLin,v);
            }
            if(!std::isfinite(v))v=0;
            x[ch]=v;
        }
        // comprobaciones de escucha (solo monitoreo)
        {
            int listen=(int)p("listenCheck");
            if(listen==1){float m=(x[0]+x[1])*0.5f;x[0]=m;x[1]=m;}
            else if(listen==2||listen==3){
                for(int ch=0;ch<2;++ch)
                    x[ch]=listenLp[ch].process(listenHp[ch].process(x[ch]));
                if(listen==2){float m=(x[0]+x[1])*0.5f;x[0]=m;x[1]=m;}
            } else if(listen==4){
                float mid=(x[0]+x[1])*0.5f,side=(x[0]-x[1])*0.5f;
                x[0]=mid+side*1.25f;x[1]=mid-side*1.25f;
            }
        }
        // medición salida
        double kSum=0;
        for(int ch=0;ch<2;++ch){
            float k=kHp[ch].process(kShelf[ch].process(x[ch]));
            kSum+=k*k;
            spPeak=std::max(spPeak,std::abs(x[ch]));
            // true peak aprox: interpolación cúbica 4x entre muestras
            float y0=prev2[ch],y1=prevSample[ch],y2=x[ch];
            for(int s=1;s<4;++s){
                float t=s/4.0f;
                float interp=y1+(y2-y0)*0.5f*t+(y0-2*y1+y2)*0.5f*t*t;
                tpPeak=std::max(tpPeak,std::abs(interp));
            }
            tpPeak=std::max(tpPeak,std::abs(x[ch]));
            prev2[ch]=prevSample[ch];prevSample[ch]=x[ch];
        }
        blockKEnergy+=kSum;
        corrLR+=x[0]*x[1];corrLL+=x[0]*x[0];corrRR+=x[1]*x[1];corrCount++;
        for(int ch=0;ch<nCh;++ch)buffer.setSample(ch,i,x[ch]);
    }
    // LUFS: -0.691 + 10log10(energía media K ponderada)
    double meanK=blockKEnergy/std::max(1,n);
    energyRing[(size_t)energyPos]=(float)meanK;
    energyPos=(energyPos+1)%(int)energyRing.size();
    integratedEnergy+=meanK*n;integratedCount+=n;
    auto lufsFrom=[&](double mean){return mean>1e-12?-0.691+10*std::log10(mean):-70.0;};
    // momentáneo 400ms = últimos 40 bloques de 10ms aprox (bloque variable: usar fracción)
    auto windowMean=[&](int blocks){
        double s=0;int c=0;
        for(int i=0;i<std::min(blocks,(int)energyRing.size());++i){
            int idx=(energyPos-1-i)%(int)energyRing.size();if(idx<0)idx+=(int)energyRing.size();
            if(energyRing[(size_t)idx]>0){s+=energyRing[(size_t)idx];c++;}
        }
        return c?s/c:0.0;
    };
    // bloques por segundo según tamaño actual
    int bps=std::max(1,(int)std::round(sr/std::max(1,n)));
    lufsMomentary.store((float)lufsFrom(windowMean(std::max(1,bps*2/5))));
    lufsShort.store((float)lufsFrom(windowMean(bps*3)));
    lufsIntegrated.store((float)lufsFrom(integratedCount?integratedEnergy/integratedCount:0));
    truePeakDb.store(Decibels::gainToDecibels(tpPeak,-70.0f));
    samplePeakDb.store(Decibels::gainToDecibels(spPeak,-70.0f));
    crestDb.store(truePeakDb.load()-lufsShort.load());
    if(corrLL>0&&corrRR>0)
        correlation.store((float)(corrLR/std::sqrt(corrLL*corrRR)));
    if(corrLL+corrRR>0)
        balance.store((float)((corrRR-corrLL)/(corrLL+corrRR)));
    grDb.store(maxGr);
}

String EPMOMasterProcessor::analyzeAndApply(){
    if(analysisCount<sr*0.5)
        return "Reproduce la canción unos segundos y pulsa ANALIZAR otra vez.";
    double total=bandEnergy[0]+bandEnergy[1]+bandEnergy[2]+1e-12;
    double loFrac=bandEnergy[0]/total,hiFrac=bandEnergy[2]/total;
    double rmsDb=10*std::log10(analysisRms/analysisCount+1e-12);
    double peakDb=20*std::log10(analysisPeak+1e-12);
    double crest=peakDb-rmsDb;
    auto set=[&](const char* id,float v){
        if(auto* par=apvts.getParameter(id))
            par->setValueNotifyingHost(par->convertTo0to1(v)); };
    // EQ: corregir desequilibrios suaves hacia curva de referencia
    float lowCorr=jlimit(-4.0f,4.0f,(float)((0.38-loFrac)*14.0));
    float highCorr=jlimit(-4.0f,4.0f,(float)((0.16-hiFrac)*18.0));
    set("lowGain",lowCorr);set("highGain",highCorr);set("midGain",0);
    set("hpFreq",25);
    // bus comp según crest
    set("busThresh",(float)jlimit(-24.0,-8.0,rmsDb+4));
    set("busRatio",crest>14?3.0f:2.0f);
    set("mbAmount",40);
    // drive del limitador para acercarse al objetivo
    float current=lufsIntegrated.load();
    float need=jlimit(0.0f,12.0f,targetLufs()-current);
    set("limDrive",need);
    set("limCeil",-1.0f);
    resetMeters();
    return "Análisis aplicado: graves "+String(lowCorr,1)+" dB, agudos "+String(highCorr,1)
        +" dB, bus "+String(jlimit(-24.0,-8.0,rmsDb+4),1)+" dB, drive +"+String(need,1)
        +" dB hacia "+String(targetLufs(),0)+" LUFS. Retoca a tu gusto.";
}

AudioProcessorEditor* EPMOMasterProcessor::createEditor(){return new EPMOMasterEditor(*this);}
void EPMOMasterProcessor::getStateInformation(MemoryBlock& dest){
    auto state=apvts.copyState();
    std::unique_ptr<XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml,dest);
}
void EPMOMasterProcessor::setStateInformation(const void* data,int size){
    std::unique_ptr<XmlElement> xml(getXmlFromBinary(data,size));
    if(xml&&xml->hasTagName(apvts.state.getType()))
        apvts.replaceState(ValueTree::fromXml(*xml));
}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new EPMOMasterProcessor();}
