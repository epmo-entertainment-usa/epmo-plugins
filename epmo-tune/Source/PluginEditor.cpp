#include "PluginEditor.h"
#include "BinaryData.h"
using namespace juce;

// Paleta de la imagen oficial: cepillado oscuro, plateado, rojo EPMO.
static const Colour kRed{0xffe01b22}, kRedDark{0xff8f1218},
                    kText{0xfff4f4f4}, kMuted{0xffc9ccd0},
                    kDark{0xff17191b}, kBar{0xff1e2124};

MetalLookAndFeel::MetalLookAndFeel(){
    setColour(Label::textColourId,kText);
    setColour(ComboBox::backgroundColourId,Colour(0xff141618));
    setColour(ComboBox::textColourId,Colours::white);
    setColour(ComboBox::outlineColourId,Colours::transparentBlack);
    setColour(ComboBox::arrowColourId,kMuted);
    setColour(TextButton::buttonColourId,kDark);
    setColour(TextButton::buttonOnColourId,kRed);
    setColour(TextButton::textColourOnId,Colours::white);
    setColour(TextButton::textColourOffId,kText);
    setColour(PopupMenu::backgroundColourId,Colour(0xff24272a));
    setColour(PopupMenu::textColourId,kText);
    setColour(PopupMenu::highlightedBackgroundColourId,kRedDark);
}

// Perilla metálica cepillada con arco rojo, como la imagen oficial.
void MetalLookAndFeel::drawRotarySlider(Graphics& g,int x,int y,int w,int h,
        float pos,float start,float end,Slider&){
    auto bounds=Rectangle<float>((float)x,(float)y,(float)w,(float)h);
    // El bounds incluye margen para el anillo rojo exterior de la oficial;
    // el cuerpo metálico queda proporcional, no gigante.
    float r=jmin(bounds.getWidth(),bounds.getHeight())/2.0f-12.0f;
    auto c=bounds.getCentre();
    float angle=start+pos*(end-start);
    // anillo rojo fino completo alrededor + tramo de valor más brillante
    Path arcBg; arcBg.addCentredArc(c.x,c.y,r+7.0f,r+7.0f,0,start,end,true);
    g.setColour(Colour(0x99e01b22)); g.strokePath(arcBg,PathStrokeType(1.6f));
    Path arc; arc.addCentredArc(c.x,c.y,r+7.0f,r+7.0f,0,start,angle,true);
    g.setColour(kRed); g.strokePath(arc,PathStrokeType(2.4f));
    // sombra
    g.setColour(Colour(0x66000000));
    g.fillEllipse(c.x-r,c.y-r+3,r*2,r*2);
    // cuerpo metálico: luz arriba-izquierda, oscuro abajo-derecha
    ColourGradient grad(Colour(0xff8f959b),c.x-r*0.7f,c.y-r*0.8f,
                        Colour(0xff222528),c.x+r*0.8f,c.y+r*0.9f,false);
    grad.addColour(0.45,Colour(0xff5c6268));
    grad.addColour(0.75,Colour(0xff33373c));
    g.setGradientFill(grad); g.fillEllipse(c.x-r,c.y-r,r*2,r*2);
    // cepillado circular muy sutil
    for(int i=1;i<=5;++i){
        float rr=r*i/6.0f;
        g.setColour(Colour(i%2?0x08ffffff:0x08000000));
        g.drawEllipse(c.x-rr,c.y-rr,rr*2,rr*2,1.0f);
    }
    // centro cónico claro como la perilla metálica oficial
    ColourGradient cone(Colour(0x44ffffff),c.x,c.y,
                        Colours::transparentWhite,c.x+r*0.7f,c.y,true);
    g.setGradientFill(cone);
    g.fillEllipse(c.x-r,c.y-r,r*2,r*2);
    g.setColour(Colour(0xff2c2f33)); g.drawEllipse(c.x-r,c.y-r,r*2,r*2,1.4f);
    // indicador discreto cerca del borde
    Point<float> p1(c.x+std::sin(angle)*r*0.78f,c.y-std::cos(angle)*r*0.78f);
    Point<float> p2(c.x+std::sin(angle)*r*0.95f,c.y-std::cos(angle)*r*0.95f);
    g.setColour(r>45?Colour(0x88333333):kRed);
    g.drawLine({p1,p2},r>45?2.0f:2.6f);
}
void MetalLookAndFeel::drawButtonBackground(Graphics& g,Button& b,const Colour&,bool over,bool down){
    auto r=b.getLocalBounds().toFloat().reduced(0.5f);
    bool on=b.getToggleState();
    Colour base=on?kRed:(down?Colour(0xff33373c):(over?Colour(0xff2a2e33):kDark));
    if(b.getProperties().getWithDefault("redBtn",false))
        base=on?kRed:kRedDark;
    if(b.getProperties().getWithDefault("ghostBtn",false))
        base=Colours::transparentBlack;
    g.setColour(base); g.fillRoundedRectangle(r,3.0f);
    if(!b.getProperties().getWithDefault("ghostBtn",false)){
        g.setColour(Colour(0x33ffffff)); g.drawRoundedRectangle(r,3.0f,0.8f);
    }
}
void MetalLookAndFeel::drawButtonText(Graphics& g,TextButton& b,bool,bool){
    g.setColour(b.findColour(b.getToggleState()?TextButton::textColourOnId
                                               :TextButton::textColourOffId));
    g.setFont(Font(FontOptions(jmin(15.0f,b.getHeight()*0.52f))));
    g.drawText(b.getButtonText(),b.getLocalBounds(),Justification::centred);
}
void MetalLookAndFeel::drawComboBox(Graphics& g,int w,int h,bool,int,int,int,int,ComboBox& box){
    // Caja visible y clicable (Jorge no encontraba las notas de Key con el
    // texto suelto): fondo oscuro, borde plateado, chevron claro.
    auto r=Rectangle<float>(0.5f,0.5f,w-1.0f,h-1.0f);
    g.setColour(Colour(0xff141618)); g.fillRoundedRectangle(r,4.0f);
    g.setColour(Colour(0x66ffffff)); g.drawRoundedRectangle(r,4.0f,1.0f);
    g.setColour(Colours::white);
    float cx=w-10.0f, cy=h/2.0f;
    Path tri; tri.addTriangle(cx-4.5f,cy-3.0f,cx+4.5f,cy-3.0f,cx,cy+3.5f);
    g.fillPath(tri);
    (void)box;
}
void MetalLookAndFeel::drawLabel(Graphics& g,Label& l){
    g.setColour(l.findColour(Label::textColourId));
    g.setFont(l.getFont());
    g.drawText(l.getText(),l.getLocalBounds(),l.getJustificationType());
}

// ---------- Medidor circular central ----------
void MeterComponent::mouseDown(const MouseEvent&){
    hold=!hold;
    if(hold){holdMidi=proc.targetMidi.load();
             holdDev=proc.correctionCents.load(); holdHz=proc.detectedHz.load();}
    repaint();
}
void MeterComponent::paint(Graphics& g){
    auto b=getLocalBounds().toFloat();
    float r=jmin(b.getWidth(),b.getHeight())/2.0f-24.0f;
    auto c=b.getCentre();
    g.setColour(Colour(0x77000000)); g.fillEllipse(c.x-r,c.y-r+4,r*2,r*2);
    ColourGradient glass(Colour(0xff1a1c1e),c.x,c.y-r,Colour(0xff0c0d0e),c.x,c.y+r,false);
    g.setGradientFill(glass); g.fillEllipse(c.x-r,c.y-r,r*2,r*2);
    g.setColour(Colour(0xff3a3e42)); g.drawEllipse(c.x-r,c.y-r,r*2,r*2,1.2f);

    // Medidor fiel: nota DESTINO (salida) y cents de CORRECCION aplicados
    // (-100..+100), como el original; la Hz detectada va debajo.
    float dev=jlimit(-100.0f,100.0f,hold?holdDev:proc.correctionCents.load());
    bool active=(hold?holdMidi:proc.targetMidi.load())>=0;
    auto ang=[](float cents){ // -100 abajo-izquierda, 0 arriba, +100 abajo-derecha
        return (cents/100.0f)*MathConstants<float>::pi*0.75f; };
    for(int cents=-100;cents<=100;cents+=2){
        float a=ang((float)cents);
        bool lit=active&&((dev>=0&&cents>=0&&cents<=dev)||(dev<0&&cents<=0&&cents>=dev));
        g.setColour(lit?kRed:Colour(0xff777d83));
        float r1=r-26,r2=r-7;
        g.drawLine(c.x+std::sin(a)*r1,c.y-std::cos(a)*r1,
                   c.x+std::sin(a)*r2,c.y-std::cos(a)*r2,1.7f);
    }
    g.setColour(kMuted); g.setFont(13.0f);
    for(int cents:{-100,-75,-50,-25,0,25,50,75,100}){
        float a=ang((float)cents); float rr=r+14;
        String t=cents>0?"+"+String(cents):String(cents);
        g.drawText(t,Rectangle<float>(c.x+std::sin(a)*rr-20,c.y-std::cos(a)*rr-9,40,18),
                   Justification::centred);
    }
    static const char* names[12]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    int midi=hold?holdMidi:proc.targetMidi.load();
    g.setColour(kRed);
    if(active){
        // Nota grande centrada en el medidor.
        g.setFont(Font(FontOptions(r*0.58f,Font::plain)));
        g.drawText(names[((midi%12)+12)%12],
                   Rectangle<float>(c.x-r*0.65f,c.y-r*0.48f,r*1.3f,r*0.8f),
                   Justification::centred);
    }else{
        // Sin señal: "--" grande dibujado, centrado (nunca una nota falsa).
        float bw=r*0.30f,bh=jmax(5.0f,r*0.065f),gap=r*0.10f;
        g.fillRoundedRectangle(c.x-gap/2-bw,c.y-r*0.10f-bh/2,bw,bh,bh/2);
        g.fillRoundedRectangle(c.x+gap/2,c.y-r*0.10f-bh/2,bw,bh,bh/2);
    }
    g.setColour(kMuted); g.setFont(14.0f);
    float hz=hold?holdHz:proc.detectedHz.load();
    g.drawText(hold?"Hold":(active?String(hz,1)+" Hz":"Hold"),
               Rectangle<float>(c.x-70,c.y+r*0.42f,140,20),Justification::centred);
    // copo de nieve (Hold) como en la imagen; rojo cuando esta congelado
    auto sc=Point<float>(c.x,c.y+r*0.68f);
    g.setColour(hold?kRed:Colour(0xff9aa0a5));
    for(int i=0;i<3;++i){
        float a=i*MathConstants<float>::pi/3.0f;
        g.drawLine(sc.x-std::cos(a)*9,sc.y-std::sin(a)*9,
                   sc.x+std::cos(a)*9,sc.y+std::sin(a)*9,1.6f);
    }
}

// ---------- Teclado C2-C6 ----------
static bool isBlack(int pc){return pc==1||pc==3||pc==6||pc==8||pc==10;}
int KeyboardComponent::midiAt(Point<float> pt) const {
    auto b=getLocalBounds().toFloat();
    int whites=0; for(int m=36;m<=84;++m)if(!isBlack(m%12))++whites;
    float ww=b.getWidth()/whites;
    if(pt.y<b.getHeight()*0.62f){
        int wi=0;
        for(int m=36;m<=84;++m){
            if(!isBlack(m%12)){++wi;continue;}
            if(std::abs(pt.x-wi*ww)<ww*0.32f)return m;
        }
    }
    int idx=jlimit(0,whites-1,(int)(pt.x/ww)); int wi=0;
    for(int m=36;m<=84;++m){if(isBlack(m%12))continue; if(wi++==idx)return m;}
    return 60;
}
void KeyboardComponent::mouseDown(const MouseEvent& e){
    int midi=midiAt(e.position); int pc=((midi%12)+12)%12;
    int edit=(int)proc.apvts.getRawParameterValue("keyboardEdit")->load();
    int cur=proc.noteState[(size_t)pc].load();
    int target=edit==0?1:2;
    bool latch=proc.apvts.getRawParameterValue("latch")->load()>0.5f;
    if(!latch){momentaryPc=pc; momentaryPrev=cur;} // clutch: solo mientras se pulsa
    proc.noteState[(size_t)pc].store(cur==target?0:target);
    repaint();
}
void KeyboardComponent::mouseUp(const MouseEvent&){
    if(momentaryPc>=0){
        proc.noteState[(size_t)momentaryPc].store(momentaryPrev);
        momentaryPc=-1; repaint();
    }
}
void KeyboardComponent::paint(Graphics& g){
    auto b=getLocalBounds().toFloat();
    int whites=0; for(int m=36;m<=84;++m)if(!isBlack(m%12))++whites;
    float ww=b.getWidth()/whites;
    int activeMidi=proc.detectedMidi.load();
    int targetMidi=proc.targetMidi.load();
    // La escala ACTUAL se ve en el teclado al instante: notas fuera de la
    // escala atenuadas, raíz marcada. Cambiar Key/Scale repinta (timer 15 Hz
    // + onChange) y la cuantización sigue la nueva escala en cada hop.
    int key=(int)proc.apvts.getRawParameterValue("key")->load();
    int scale=(int)proc.apvts.getRawParameterValue("scale")->load();
    auto inScale=[&](int pc){return EPMOTuneProcessor::scaleContains(pc-key,scale);};
    int wi=0;
    for(int m=36;m<=84;++m){
        int pc=m%12; if(isBlack(pc))continue;
        Rectangle<float> r(wi*ww,b.getY(),ww-1,b.getHeight());
        int st=proc.noteState[(size_t)pc].load();
        bool out=!inScale(pc)||st==2;
        if(m==activeMidi)g.setColour(kRed);
        else if(out)g.setColour(Colour(0xff8b9096));
        else if(st==1)g.setColour(Colour(0xfff3c6c8));
        else{
            ColourGradient wg(Colours::white,r.getX(),r.getY(),
                              Colour(0xffd9dbdd),r.getX(),r.getBottom(),false);
            g.setGradientFill(wg);
        }
        g.fillRect(r);
        g.setColour(Colour(0xff8a8f94)); g.drawRect(r,0.7f);
        if(pc==key&&!out){ // raíz de la tonalidad (sobre la etiqueta C)
            g.setColour(kRed);
            g.fillEllipse(r.getCentreX()-3.5f,r.getBottom()-34,7,7);
        }
        if(m==targetMidi&&m!=activeMidi){
            g.setColour(Colour(0xffe08a1b));
            g.drawRect(r.reduced(1.5f),2.2f);
        }
        if(pc==0){g.setColour(m==activeMidi?Colours::white:Colour(0xff44484c));
            g.setFont(11.0f);
            g.drawText("C"+String(m/12-1),Rectangle<float>(r.getX()+2,r.getBottom()-18,r.getWidth()-4,16),
                       Justification::centredRight);}
        ++wi;
    }
    wi=0;
    for(int m=36;m<=84;++m){
        int pc=m%12; if(!isBlack(pc)){++wi;continue;}
        Rectangle<float> r(wi*ww-ww*0.32f,b.getY(),ww*0.64f,b.getHeight()*0.62f);
        int st=proc.noteState[(size_t)pc].load();
        bool out=!inScale(pc)||st==2;
        g.setColour(m==activeMidi?kRed:(out?Colour(0xff4a4f54):
                    st==1?Colour(0xff7a2b30):Colour(0xff101214)));
        g.fillRoundedRectangle(r.withTrimmedTop(-4),3.0f);
        g.setColour(Colour(0x33ffffff));
        g.drawLine(r.getX()+2,r.getY()+2,r.getX()+2,r.getBottom()-4,1.0f);
        if(pc==key&&!out){
            g.setColour(kRed);
            g.fillEllipse(r.getCentreX()-3,r.getBottom()-12,6,6);
        }
        if(m==targetMidi&&m!=activeMidi){
            g.setColour(Colour(0xffe08a1b));
            g.drawRoundedRectangle(r.reduced(1.5f),3.0f,2.0f);
        }
    }
}

// ---------- Editor ----------
EPMOTuneEditor::EPMOTuneEditor(EPMOTuneProcessor& p)
 : AudioProcessorEditor(p),proc(p),meter(p),keyboard(p){
    setLookAndFeel(&lnf);
    logo=ImageCache::getFromMemory(BinaryData::epmoojo_png,BinaryData::epmoojo_pngSize);
    // Textura cepillada horizontal pre-renderizada (panel oficial)
    brushed=Image(Image::RGB,1280,800,true);
    {
        Graphics bg(brushed);
        ColourGradient grad(Colour(0xff2e3236),0,0,Colour(0xff1a1c1e),0,800,false);
        bg.setGradientFill(grad); bg.fillAll();
        Random rng(11);
        for(int i=0;i<2600;++i){
            float y=rng.nextFloat()*800.0f;
            float x=rng.nextFloat()*900.0f, len=120+rng.nextFloat()*380;
            bg.setColour(rng.nextBool()?Colour(0x08ffffff):Colour(0x08000000));
            bg.drawLine(x,y,x+len,y,0.7f);
        }
    }
    addAndMakeVisible(meter); addAndMakeVisible(keyboard);

    setupKnob(tracking,"tracking","Tracking");
    setupCombo(inputType,"inputType","Input Type");
    setupCombo(key,"key","Key"); setupCombo(scale,"scale","Scale");
    setupBtn(harmony,"harmonyOn","Harmony Player");
    setupKnob(formant,"formant","Formant"); setupKnob(transpose,"transpose","Transpose");
    setupKnob(detune,"detune","Detune"); setupKnob(mix,"mix","Mix");
    setupKnob(retune,"retuneSpeed","Retune Speed"); setupKnob(flex,"flexTune","Flex Tune");
    setupKnob(vibrato,"naturalVibrato","Natural Vibrato"); setupKnob(humanize,"humanize","Humanize");
    setupBtn(bypass,"bypass","Bypass"); setupBtn(latch,"latch","Latch");
    setupCombo(preset,"preset","");
    preset.c.setColour(ComboBox::textColourId,Colours::transparentBlack);
    presetName.setText("1-Lead Vocals",dontSendNotification);
    presetName.setFont(Font(FontOptions(16.0f,Font::bold)));
    presetName.setInterceptsMouseClicks(false,false);
    addAndMakeVisible(presetName);
    displayName.setJustificationType(Justification::centred);
    displayName.setFont(Font(FontOptions(17.0f)));
    displayName.setColour(Label::textColourId,kRed);
    displayName.setInterceptsMouseClicks(false,false);
    addAndMakeVisible(displayName);

    setupKnob(amount,"amount","Amount"); setupKnob(throat,"throat","Throat");
    setupKnob(harmInterval,"harmonyInterval","Harm. Int");
    setupKnob(harmMix,"harmonyMix","Harm. Mix");
    setupKnob(dblAmount,"doublerAmount","Doubler Amt");
    setupKnob(empaste,"empaste","Empaste");
    setupBtn(doubler,"doublerOn","Doubler");
    scaleInfo.setJustificationType(Justification::centred);
    scaleInfo.setFont(Font(FontOptions(15.0f,Font::bold)));
    scaleInfo.setColour(Label::textColourId,Colours::white);
    scaleInfo.setInterceptsMouseClicks(false,false);
    addAndMakeVisible(scaleInfo);
    for(auto* b:{&abBtnA,&abBtnB}){
        b->setClickingTogglesState(true);
        b->getProperties().set("redBtn",true);
        addAndMakeVisible(*b);
    }
    abBtnA.setToggleState(true,dontSendNotification);
    auto captureAB=[this](ValueTree& st,std::array<int,12>& notes){
        st=proc.apvts.copyState();
        for(int i=0;i<12;++i)notes[(size_t)i]=proc.noteState[(size_t)i].load();
    };
    auto recallAB=[this](const ValueTree& st,const std::array<int,12>& notes){
        if(!st.isValid())return;
        proc.apvts.replaceState(st.createCopy());
        for(int i=0;i<12;++i)proc.noteState[(size_t)i].store(notes[(size_t)i]);
        syncModeButtons(); keyboard.repaint(); repaint();
    };
    abBtnA.onClick=[this,captureAB,recallAB]{
        if(!abIsB){abBtnA.setToggleState(true,dontSendNotification);return;}
        captureAB(abStateB,abNotesB); abHasB=true;
        recallAB(abStateA,abNotesA); abIsB=false;
        abBtnA.setToggleState(true,dontSendNotification);
        abBtnB.setToggleState(false,dontSendNotification);
    };
    abBtnB.onClick=[this,captureAB,recallAB]{
        if(abIsB){abBtnB.setToggleState(true,dontSendNotification);return;}
        captureAB(abStateA,abNotesA);
        if(abHasB)recallAB(abStateB,abNotesB);
        abIsB=true;
        abBtnB.setToggleState(true,dontSendNotification);
        abBtnA.setToggleState(false,dontSendNotification);
    };
    if(auto* par=dynamic_cast<AudioParameterChoice*>(proc.apvts.getParameter("latencyMode")))
        latencyMode.addItemList(par->choices,1);
    latencyMode.setColour(ComboBox::textColourId,kText);
    addAndMakeVisible(latencyMode);
    latencyAtt=std::make_unique<ComboAtt>(proc.apvts,"latencyMode",latencyMode);
    for(auto* c:{(Component*)&amount.s,(Component*)&amount.name,(Component*)&amount.value,
                 (Component*)&throat.s,(Component*)&throat.name,(Component*)&throat.value,
                 (Component*)&harmInterval.s,(Component*)&harmInterval.name,(Component*)&harmInterval.value,
                 (Component*)&harmMix.s,(Component*)&harmMix.name,(Component*)&harmMix.value,
                 (Component*)&dblAmount.s,(Component*)&dblAmount.name,(Component*)&dblAmount.value,
                 (Component*)&empaste.s,(Component*)&empaste.name,(Component*)&empaste.value,
                 (Component*)&doubler.b,(Component*)&latencyMode,
                 (Component*)&abBtnA,(Component*)&abBtnB,
                 (Component*)&latencyLabel,(Component*)&graphLabel}){
        advancedComps.push_back(c); c->setVisible(false);
    }
    latencyLabel.setFont(12.0f); graphLabel.setFont(12.0f);
    graphLabel.setText("Graph: curva en vivo (edicion por nota: en camino)",
                       dontSendNotification);
    addAndMakeVisible(latencyLabel); addAndMakeVisible(graphLabel);

    for(auto* b:{&learnBtn,&autoKeyBtn}){
        b->getProperties().set("redBtn",true); addAndMakeVisible(*b);
    }
    learnBtn.onClick=[this]{proc.learnInputType();};
    autoKeyBtn.onClick=[this]{proc.applyAutoKey();};
    for(auto* b:{&autoModeBtn,&graphModeBtn}){
        b->setClickingTogglesState(true);
        b->getProperties().set("redBtn",true); addAndMakeVisible(*b);
    }
    autoModeBtn.onClick=[this]{setParam("mode",0);syncModeButtons();};
    graphModeBtn.onClick=[this]{setParam("mode",1);syncModeButtons();};
    for(auto* b:{&modernBtn,&classicBtn}){
        b->setClickingTogglesState(true);
        b->getProperties().set("ghostBtn",true); addAndMakeVisible(*b);
    }
    modernBtn.onClick=[this]{setParam("character",0);syncModeButtons();};
    classicBtn.onClick=[this]{setParam("character",1);syncModeButtons();};
    removeBtn.setClickingTogglesState(true);
    removeBtn.getProperties().set("ghostBtn",true);
    addAndMakeVisible(removeBtn);
    removeBtn.onClick=[this]{
        setParam("keyboardEdit",removeBtn.getToggleState()?1:0);};
    harmony.b.getProperties().set("ghostBtn",true);
    bypass.b.getProperties().set("ghostBtn",true);
    latch.b.getProperties().set("ghostBtn",true);
    advancedBtn.getProperties().set("ghostBtn",true);
    addAndMakeVisible(advancedBtn);
    advancedBtn.onClick=[this]{
        advancedOpen=!advancedOpen;
        advancedBtn.setButtonText(advancedOpen?"Advanced  v":"Advanced  ^");
        for(auto* c:advancedComps)c->setVisible(advancedOpen);
        // El panel Advanced EXPANDE la ventana (no se sobrepone a perillas,
        // medidor ni teclado: ese era el solape reportado por Jorge).
        int w=getWidth();
        if(auto* c=getConstrainer())
            c->setFixedAspectRatio(1280.0/(800+(advancedOpen?150:0)));
        setSize(w,(int)std::round(w/1280.0*(800+(advancedOpen?150:0))));
        resized(); repaint();
    };
    preset.c.onChange=[this]{
        // El selector superior es la categoria (1-Lead Vocals, fijo como
        // en la portada); el nombre del preset va en la pantalla central.
        applyPreset(preset.c.getSelectedItemIndex());
    };
    // Key/Scale: repintado inmediato del teclado y de la info de escala
    auto scaleChanged=[this]{keyboard.repaint(); syncModeButtons(); repaint();};
    key.c.onChange=scaleChanged;
    scale.c.onChange=scaleChanged;
    inputType.c.onChange=[this]{repaint();};
    // Latency Mode se aplica al instante (re-prepara el motor), no al recargar
    latencyMode.onChange=[this]{
        proc.suspendProcessing(true);
        proc.prepareToPlay(proc.getSampleRate()>0?proc.getSampleRate():48000,
                           proc.getBlockSize()>0?proc.getBlockSize():512);
        proc.suspendProcessing(false);
        repaint();
    };
    for(auto* b:{&prevPresetBtn,&nextPresetBtn}){
        b->getProperties().set("ghostBtn",true); addAndMakeVisible(*b);
    }
    prevPresetBtn.setTooltip("Preset anterior");
    nextPresetBtn.setTooltip("Preset siguiente");
    auto stepPreset=[this](int dir){
        int n=preset.c.getNumItems(); if(n<=0)return;
        int idx=(preset.c.getSelectedItemIndex()+dir+n)%n;
        preset.c.setSelectedItemIndex(idx,sendNotificationSync);
    };
    prevPresetBtn.onClick=[stepPreset]{stepPreset(-1);};
    nextPresetBtn.onClick=[stepPreset]{stepPreset(1);};
    // Ayudas honestas de cada control visible
    tracking.s.setTooltip("Tracking: sensibilidad de deteccion (50 = normal)");
    inputType.c.setTooltip("Soprano 220-1200 Hz, Alto/Tenor 130-880, Low Male 65-520, "
                           "Instrument 80-2000, Bass 30-400");
    learnBtn.setTooltip("Learn: canta unos segundos y pulsa; elige el rango vocal");
    autoKeyBtn.setTooltip("Auto Key: propone Key/Scale desde lo cantado (Major/Minor)");
    formant.s.setTooltip("Formant: 100 = neutro; mueve el cuerpo de la voz");
    transpose.s.setTooltip("Transpose: semitonos -12 a +12");
    detune.s.setTooltip("Detune: referencia A4 de 432 a 444 Hz");
    retune.s.setTooltip("Retune Speed ms: 40-80 natural, 10-20 moderno, 0-5 efecto");
    flex.s.setTooltip("Flex Tune: tolerancia expresiva (solo Modern)");
    vibrato.s.setTooltip("Natural Vibrato: -100 aplana, +100 exagera");
    humanize.s.setTooltip("Humanize: correccion mas suave en notas largas (solo Modern)");
    graphModeBtn.setTooltip("Graph Mode: curva en vivo; edicion por nota en camino");
    harmony.b.setTooltip("Harmony Player: 1 voz en v1 (intervalo/mix en Advanced); 4 voces en v2");
    removeBtn.setTooltip("Keyboard Edit: activo = clic quita la nota (Remove); "
                         "inactivo = clic exime la nota (Bypass por nota)");
    bypass.b.setTooltip("Bypass global del plugin");
    latch.b.setTooltip("Latch: activo fija el estado de la tecla; inactivo, solo al pulsar");
    latencyMode.setTooltip("Recording = 12 ms (grabar/monitorear); Mix HQ = 24 ms "
                           "(mezcla, graves mas precisos). Se aplica al instante");
    empaste.s.setTooltip("Empaste: difusion corta que pega la voz (glue) sin ensuciar; 0 = seco");
    abBtnA.setTooltip("A/B: guarda y compara dos configuraciones completas");
    abBtnB.setTooltip("A/B: guarda y compara dos configuraciones completas");
    key.c.setTooltip("Key: tonalidad de la cancion (C, C#, D...). El teclado muestra la escala");
    scale.c.setTooltip("Scale: Mayor, Menor y demas escalas. Las notas fuera se atenúan en el teclado");
    syncModeButtons();
    setResizable(true,true);
    // Tamaño manejable en Cubase (antes 1280x800, Jorge lo vio bastante grande)
    setResizeLimits(832,520,1536,1140);
    if(auto* c=getConstrainer())c->setFixedAspectRatio(1280.0/800.0);
    setSize(1024,640);
    startTimerHz(15);
}
EPMOTuneEditor::~EPMOTuneEditor(){setLookAndFeel(nullptr);}

void EPMOTuneEditor::setParam(const char* id,float v){
    if(auto* par=proc.apvts.getParameter(id))
        par->setValueNotifyingHost(par->convertTo0to1(v));
}
void EPMOTuneEditor::syncModeButtons(){
    bool graph=proc.apvts.getRawParameterValue("mode")->load()>0.5f;
    autoModeBtn.setToggleState(!graph,dontSendNotification);
    graphModeBtn.setToggleState(graph,dontSendNotification);
    bool classic=proc.apvts.getRawParameterValue("character")->load()>0.5f;
    modernBtn.setToggleState(!classic,dontSendNotification);
    classicBtn.setToggleState(classic,dontSendNotification);
    // Classic: Flex/Humanize/Natural Vibrato NO aplican (cuantizacion
    // dura clasica). Se atenúan y se desactivan con su razon visible,
    // nunca fingir que ejecutan. En Modern vuelven activos al instante.
    for(auto* k:{&flex,&humanize,&vibrato,&formant,&transpose,&throat}){
        k->s.setEnabled(!classic);
        k->s.setAlpha(classic?0.35f:1.0f);
        k->name.setAlpha(classic?0.35f:1.0f);
        k->value.setAlpha(classic?0.35f:1.0f);
    }
    flex.s.setTooltip(classic?"Flex Tune: no aplica en Classic (cuantizacion dura)"
                              :"Flex Tune: tolerancia expresiva cerca de la nota");
    humanize.s.setTooltip(classic?"Humanize: no aplica en Classic (cuantizacion dura)"
                                  :"Humanize: correccion mas suave en notas largas");
    vibrato.s.setTooltip(classic?"Natural Vibrato: no aplica en Classic (vibrato aplanado)"
                                 :"Natural Vibrato: -100 aplana, +100 preserva/exagera");
    modernBtn.setTooltip("Modern: transparente y musical; Flex, Humanize y "
                         "vibrato natural activos, formante neutro");
    classicBtn.setTooltip("Classic: autotune clasico marcado; retune corto con "
                          "escalon, cuantizacion dura, formante que sigue a la "
                          "correccion y empaste propio");
    bool removeMode=proc.apvts.getRawParameterValue("keyboardEdit")->load()>0.5f;
    removeBtn.setToggleState(removeMode,dontSendNotification);
    removeBtn.setButtonText(removeMode?"Remove":"Exempt");
    if(auto* par=dynamic_cast<AudioParameterChoice*>(proc.apvts.getParameter("preset")))
        displayName.setText(par->getCurrentChoiceName(),dontSendNotification);
    // Info de escala visible sobre el teclado: Key + Scale + notas activas
    static const char* names[12]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    int key=(int)proc.apvts.getRawParameterValue("key")->load();
    int scale=(int)proc.apvts.getRawParameterValue("scale")->load();
    String scaleName="Major";
    if(auto* par=dynamic_cast<AudioParameterChoice*>(proc.apvts.getParameter("scale")))
        scaleName=par->choices[scale];
    String notes;
    for(int i=0;i<12;++i){
        int pc=(key+i)%12;
        if(EPMOTuneProcessor::scaleContains(i,scale)&&proc.noteState[(size_t)pc].load()!=2)
            notes+=String(names[pc])+" ";
    }
    scaleInfo.setText("Key: "+String(names[key])+"   Scale: "+scaleName+"   Notas: "+notes.trim()
                      +(classic?"   |   Classic: Flex/Humanize/Vibrato/Formant/Transpose no aplican"
                               :"   |   Modern: todos los controles activos"),
                      dontSendNotification);
}
void EPMOTuneEditor::setupKnob(Knob& k,const char* id,const char* label){
    k.s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
    k.s.setTextBoxStyle(Slider::NoTextBox,false,0,0);
    k.s.setRotaryParameters(MathConstants<float>::pi*1.25f,
                            MathConstants<float>::pi*2.75f,true);
    k.name.setText(label,dontSendNotification);
    k.name.setJustificationType(Justification::centred);
    k.value.setJustificationType(Justification::centred);
    k.value.setColour(Label::textColourId,kRed);
    addAndMakeVisible(k.s);addAndMakeVisible(k.name);addAndMakeVisible(k.value);
    k.att=std::make_unique<SliderAtt>(proc.apvts,id,k.s);
    k.s.onValueChange=[this,&k,id]{
        float v=proc.apvts.getRawParameterValue(id)->load();
        String sid=id;
        String t=sid=="detune"?String(v,1)+"Hz "+String((int)std::round(1200*std::log2(v/440.0)))+"c":
                 sid=="mix"||sid=="amount"?String(v,0)+"%":
                 sid=="naturalVibrato"?String(v/100.0f,1):String(v,0);
        k.value.setText(t,dontSendNotification);
    };
    k.s.onValueChange();
}
void EPMOTuneEditor::setupCombo(Combo& c,const char* id,const char* label){
    if(auto* par=dynamic_cast<AudioParameterChoice*>(proc.apvts.getParameter(id)))
        c.c.addItemList(par->choices,1);
    c.c.setJustificationType(Justification::centred);
    c.name.setText(label,dontSendNotification);
    c.name.setJustificationType(Justification::centred);
    addAndMakeVisible(c.c);addAndMakeVisible(c.name);
    c.att=std::make_unique<ComboAtt>(proc.apvts,id,c.c);
}
void EPMOTuneEditor::setupBtn(Btn& b,const char* id,const char* label){
    b.b.setButtonText(label); b.b.setClickingTogglesState(true);
    addAndMakeVisible(b.b);
    b.att=std::make_unique<ButtonAtt>(proc.apvts,id,b.b);
}
// cx,cy = centro de la perilla en coordenadas base 1280x800; d = diámetro
// visual del cuerpo. Etiqueta centrada sobre el centro exacto de la perilla
// y valor pegado debajo del anillo, como en la imagen oficial.
void EPMOTuneEditor::placeKnob(Knob& k,float cx,float cy,float d,float sc){
    auto S=[sc](float v){return (int)std::round(v*sc);};
    k.s.setBounds(S(cx-d/2-10),S(cy-d/2-10),S(d+20),S(d+20));
    bool big=d>90;
    float nameH=big?22:17, valH=big?20:16;
    float nameW=big?jmax(d*1.7f,190.0f):64.0f;
    k.name.setFont(Font(FontOptions((big?16.0f:12.5f)*sc)));
    k.value.setFont(Font(FontOptions((big?15.0f:12.5f)*sc)));
    k.name.setBounds(S(cx-nameW/2),S(cy-d/2-nameH-13),S(nameW),S(nameH));
    k.value.setBounds(S(cx-50),S(cy+d/2+11),S(100),S(valH));
}
void EPMOTuneEditor::applyPreset(int idx){
    // retune ms, flex, humanize, vibrato, amount, character, empaste
    // Rangos musicales: 0-5 efecto duro, 10-20 moderno, 40-80 transparente.
    // Valores por genero de la investigacion (tabla 5.1): urbano 5-20 ms,
    // pop/R&B 10-25, natural 25-50, balada 50-100, efecto duro 0-5 Classic.
    static const float presets[9][7]={
        {20,25,30,0,100,0,25},{12,15,15,0,100,0,35},{3,0,0,0,100,1,40},
        {0,0,0,0,100,1,45},{18,25,30,10,95,0,20},{15,30,40,20,95,0,35},
        {20,20,30,10,95,0,25},{60,45,50,30,90,0,15},{0,0,0,0,100,1,50}};
    if(idx<0||idx>8)return;
    setParam("retuneSpeed",presets[idx][0]);setParam("flexTune",presets[idx][1]);
    setParam("humanize",presets[idx][2]);setParam("naturalVibrato",presets[idx][3]);
    setParam("amount",presets[idx][4]);setParam("character",presets[idx][5]);
    setParam("empaste",presets[idx][6]);
    syncModeButtons();
}
void EPMOTuneEditor::timerCallback(){
    keyboard.refresh();
    syncModeButtons(); // Key/Scale/notas siempre al día en la barra inferior
    if(proc.apvts.getRawParameterValue("mode")->load()>0.5f)repaint();
    double ms=1000.0*proc.latencySamples()/jmax(1.0,proc.getSampleRate());
    latencyLabel.setText("Latencia del plugin: "+String(proc.latencySamples())
        +" muestras ("+String(ms,1)+" ms) + buffer de la interfaz"
        " - Recording 12 ms / Mix HQ 24 ms",
        dontSendNotification);
}
void EPMOTuneEditor::paint(Graphics& g){
    float sc=getWidth()/1280.0f;
    auto S=[sc](float v){return v*sc;};
    g.fillAll(Colours::black);
    // panel cepillado con esquinas redondeadas
    Path panel; panel.addRoundedRectangle(0,0,(float)getWidth(),(float)getHeight(),S(14));
    g.saveState(); g.reduceClipRegion(panel);
    g.drawImage(brushed,Rectangle<float>(0,0,(float)getWidth(),(float)getHeight()));
    // cabecera
    g.setColour(Colour(0x33000000)); g.fillRect(0.0f,0.0f,(float)getWidth(),S(46));
    // barra superior de controles
    g.setColour(kBar); g.fillRect(0.0f,S(46),(float)getWidth(),S(96));
    g.setColour(Colour(0x22ffffff));
    g.drawLine(0,S(46),(float)getWidth(),S(46),1);
    g.drawLine(0,S(142),(float)getWidth(),S(142),1);
    // separadores verticales de secciones
    g.setColour(Colour(0x2effffff));
    for(float x:{104.0f,252.0f,322.0f,452.0f,792.0f,918.0f,1062.0f,1150.0f})
        g.drawLine(S(x),S(54),S(x),S(134),1);
    // pantalla central *Transparent
    g.setColour(Colour(0xff101214));
    g.fillRoundedRectangle(S(462),S(56),S(320),S(34),S(4));
    g.setColour(Colour(0x33ffffff));
    g.drawRoundedRectangle(S(462),S(56),S(320),S(34),S(4),0.8f);
    g.setColour(kMuted); g.setFont(15.0f*sc);
    g.drawText("^",Rectangle<float>(S(746),S(56),S(30),S(34)),Justification::centred);
    // título
    g.setColour(kText); g.setFont(Font(FontOptions(19.0f*sc,Font::bold)));
    g.drawText("EPMO TUNE PRO",Rectangle<float>(S(490),S(8),S(300),S(30)),
               Justification::centred);
    // ojo EPMO fiel, proporción original
    if(logo.isValid()){
        Rectangle<float> box(S(12),S(9),S(58),S(29));
        auto fit=RectanglePlacement(RectanglePlacement::centred)
            .appliedTo(Rectangle<float>(0,0,(float)logo.getWidth(),
                                        (float)logo.getHeight()),box);
        g.drawImage(logo,fit);
    }
    // radios Modern/Classic + puntos de Harmony/Bypass/Remove
    auto dot=[&](float cx,float cy,bool on,Colour col){
        g.setColour(on?col:Colours::transparentBlack);
        g.fillEllipse(S(cx-6),S(cy-6),S(12),S(12));
        g.setColour(col); g.drawEllipse(S(cx-6),S(cy-6),S(12),S(12),1.4f);
    };
    bool classic=proc.apvts.getRawParameterValue("character")->load()>0.5f;
    dot(812,68,!classic,kRed); dot(812,92,classic,kRed);
    dot(806,120,proc.apvts.getRawParameterValue("harmonyOn")->load()>0.5f,kRed);
    dot(922,60,proc.apvts.getRawParameterValue("formant")->load()!=100.0f,kRed);
    // tornillos de rack
    for(auto pt:{Point<float>(18,160),Point<float>(1262,160),
                 Point<float>(18,612),Point<float>(1262,612)}){
        ColourGradient sg(Colour(0xffd7dade),S(pt.x-7),S(pt.y-7),
                          Colour(0xff555a5f),S(pt.x+7),S(pt.y+7),false);
        g.setGradientFill(sg); g.fillEllipse(S(pt.x-7),S(pt.y-7),S(14),S(14));
        g.setColour(Colour(0xff33373c));
        g.drawLine(S(pt.x-4),S(pt.y+3),S(pt.x+4),S(pt.y-3),1.8f);
    }
    // etiqueta Harmony Player sobre el medidor
    g.setColour(Colour(0xcc141618));
    g.fillRoundedRectangle(S(588),S(150),S(104),S(20),S(3));
    g.setColour(Colour(0x44ffffff));
    g.drawRoundedRectangle(S(588),S(150),S(104),S(20),S(3),0.8f);
    g.setColour(kMuted); g.setFont(12.0f*sc);
    g.drawText("Harmony Player",Rectangle<float>(S(588),S(150),S(104),S(20)),
               Justification::centred);
    // pestaña Advanced (sobre la barra del teclado, sin tocar el medidor)
    float yOff=advancedOpen?150.0f:0.0f;
    Path tab;
    tab.startNewSubPath(S(566),S(632+yOff));
    tab.quadraticTo(S(600),S(600+yOff),S(640),S(600+yOff));
    tab.quadraticTo(S(680),S(600+yOff),S(714),S(632+yOff));
    tab.closeSubPath();
    g.setColour(Colour(0xff141618)); g.fillPath(tab);
    // barra del teclado: Bypass | Remove/Exempt | info escala | Latch
    // (sin línea deslizante ni puntos sobre los botones: solape corregido)
    g.setColour(Colour(0xff141618)); g.fillRect(0.0f,S(632+yOff),(float)getWidth(),S(40));
    g.setColour(kRed); g.fillRect(0.0f,S(671+yOff),(float)getWidth(),S(2));
    // candado Latch a la derecha del botón, sin encimarse
    g.setColour(proc.apvts.getRawParameterValue("latch")->load()>0.5f
                ?kRed:Colour(0xff777d83));
    g.fillRoundedRectangle(S(1216),S(646+yOff),S(14),S(12),S(2));
    g.drawEllipse(S(1218),S(638+yOff),S(10),S(10),2.0f);
    // Graph Mode: curva de desviacion en vivo bajo el medidor (edicion v2)
    if(proc.apvts.getRawParameterValue("mode")->load()>0.5f){
        Rectangle<float> gr(S(430),S(176),S(420),S(58));
        g.setColour(Colour(0xe0141618)); g.fillRoundedRectangle(gr,S(6));
        g.setColour(Colour(0x44ffffff)); g.drawRoundedRectangle(gr,S(6),0.8f);
        g.setColour(Colour(0x55ffffff));
        g.drawLine(gr.getX(),gr.getCentreY(),gr.getRight(),gr.getCentreY(),0.8f);
        Path curve; int pos=proc.curvePos.load();
        for(int i=0;i<EPMOTuneProcessor::kCurveSize;++i){
            float cents=proc.curveCents[(size_t)((pos+i)%EPMOTuneProcessor::kCurveSize)].load();
            float x=gr.getX()+gr.getWidth()*i/(EPMOTuneProcessor::kCurveSize-1);
            float y=gr.getCentreY()-jlimit(-100.0f,100.0f,cents)/100.0f*(gr.getHeight()/2-4);
            if(i==0)curve.startNewSubPath(x,y); else curve.lineTo(x,y);
        }
        g.setColour(kRed); g.strokePath(curve,PathStrokeType(1.6f));
        g.setColour(kMuted); g.setFont(11.0f*sc);
        g.drawText("Graph en vivo - edicion por nota en camino",
                   gr.withHeight(S(16)),Justification::centred);
    }
    // panel Advanced desplegado: franja propia 600..750 (ventana expandida),
    // no tapa perillas ni medidor
    if(advancedOpen){
        g.setColour(Colour(0xf0141618));
        g.fillRoundedRectangle(S(40),S(602),S(1200),S(146),S(10));
        g.setColour(Colour(0x33ffffff));
        g.drawRoundedRectangle(S(40),S(602),S(1200),S(146),S(10),1.0f);
    }
    g.restoreState();
}

void EPMOTuneEditor::resized(){
    float sc=getWidth()/1280.0f;
    auto B=[sc](float x,float y,float w,float h){
        return Rectangle<int>((int)std::round(x*sc),(int)std::round(y*sc),
                              (int)std::round(w*sc),(int)std::round(h*sc));};
    // Cabecera: ojo + preset / título (pintado)
    preset.c.setBounds(B(150,8,220,30));
    presetName.setBounds(B(170,9,190,28));
    // Barra superior
    placeKnob(tracking,52,94,38,sc);
    inputType.name.setFont(13.0f*sc); scale.name.setFont(13.0f*sc);
    key.name.setFont(13.0f*sc);
    inputType.name.setBounds(B(112,52,132,18));
    inputType.c.setBounds(B(112,70,132,26));
    learnBtn.setBounds(B(140,102,76,26));
    key.name.setBounds(B(256,52,64,18));
    key.c.setBounds(B(254,70,66,28));
    scale.name.setBounds(B(328,52,118,18));
    scale.c.setBounds(B(326,70,120,28));
    autoKeyBtn.setBounds(B(348,102,78,26));
    displayName.setBounds(B(520,58,204,30));
    prevPresetBtn.setBounds(B(466,58,26,30));
    nextPresetBtn.setBounds(B(714,58,26,30));
    autoModeBtn.setBounds(B(462,98,154,30));
    graphModeBtn.setBounds(B(628,98,154,30));
    modernBtn.setBounds(B(826,56,86,24));
    classicBtn.setBounds(B(826,80,86,24));
    harmony.b.setBounds(B(818,108,98,24));
    placeKnob(formant,962,94,38,sc);
    placeKnob(transpose,1018,94,38,sc);
    placeKnob(detune,1106,94,38,sc);
    placeKnob(mix,1214,94,38,sc);
    // Centro en espejo + medidor, proporciones de la imagen oficial
    // (perillas grandes ~10% del ancho, medianas ~9%, medidor ~21%).
    placeKnob(retune,175,352,132,sc);
    placeKnob(flex,368,420,116,sc);
    placeKnob(vibrato,912,420,116,sc);
    placeKnob(humanize,1105,352,132,sc);
    meter.setBounds(B(640-160,400-160,320,320));
    // Advanced: franja expandida 602..748, todo dentro sin solapes
    float yOff=advancedOpen?150.0f:0.0f;
    advancedBtn.setBounds(B(590,604+yOff,100,26));
    if(advancedOpen){
        graphLabel.setBounds(B(850,610,380,18));
        latencyLabel.setBounds(B(70,728,900,18));
        placeKnob(amount,150,668,52,sc);
        placeKnob(throat,270,668,52,sc);
        placeKnob(empaste,390,668,52,sc);
        placeKnob(harmInterval,510,668,52,sc);
        placeKnob(harmMix,630,668,52,sc);
        placeKnob(dblAmount,750,668,52,sc);
        doubler.b.setBounds(B(830,662,104,32));
        latencyMode.setBounds(B(950,662,170,32));
        abBtnA.setBounds(B(1140,662,40,32));
        abBtnB.setBounds(B(1188,662,40,32));
    }
    // Barra teclado + piano: botones e info sin encimarse
    bypass.b.setBounds(B(24,640+yOff,84,24));
    removeBtn.setBounds(B(120,640+yOff,92,24));
    scaleInfo.setFont(Font(FontOptions(15.0f*sc,Font::bold)));
    scaleInfo.setBounds(B(224,640+yOff,880,24));
    latch.b.setBounds(B(1128,640+yOff,76,24));
    keyboard.setBounds(B(3,673+yOff,1274,127));
}
