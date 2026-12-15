#include "PluginEditor.h"
#include "BinaryData.h"
using namespace juce;

// Paleta de la imagen oficial: cepillado oscuro, plateado, rojo EPMO.
static const Colour kRed{0xffe01b22}, kRedDark{0xff8f1218},
                    kText{0xfff4f4f4}, kMuted{0xffc9ccd0},
                    kDark{0xff17191b}, kBar{0xff1e2124};
// Alto extra de ventana cuando la franja Funciones está abierta
// (guardián ajustable + fila de instrumento + cuaderno).
static constexpr float kStripH = 160.0f;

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
    // Sliders horizontales de la franja (guardián): pista y pulgar EPMO
    setColour(Slider::trackColourId,kRed);
    setColour(Slider::backgroundColourId,Colour(0xff33373c));
    setColour(Slider::thumbColourId,Colour(0xffd7dade));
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
    // Coros / armonías diatónicas / apoyos / empaste avanzado
    setupCombo(choirMode,"choirMode","Coro");
    setupKnob(choirMix,"choirMix","Coro Mix");
    setupKnob(choirDetune,"choirDetune","Desafin. c");
    setupKnob(choirDelay,"choirDelay","Retardo ms");
    setupKnob(choirWidth,"choirWidth","Ancho %");
    setupKnob(choirFormant,"choirFormant","Formante %");
    setupKnob(choirTune,"choirTune","Afinación %");
    setupCombo(harmonyVoicing,"harmonyVoicing","Armonía");
    setupKnob(harmNaturalize,"harmonyNaturalize","Naturalize");
    setupKnob(empDiffusion,"empasteDiffusion","Difusión %");
    setupKnob(empWidth,"empasteWidth","Ancho %");
    setupKnob(empTail,"empasteTail","Cola %");
    setupCombo(empPreset,"empastePreset","Empaste género");
    setupCombo(supportMode,"supportMode","Apoyo");
    setupKnob(supportDelay,"supportDelay","Retardo ms");
    setupKnob(supportDetune,"supportDetune","Desafin. c");
    setupKnob(supportPan,"supportPan","Paneo");
    setupKnob(tuneMacro,"tuneMacro","Afinación");
    setupKnob(naturalEmotion,"naturalEmotion","Emoción c");
    setupKnob(naturalSlide,"naturalSlide","Deslizam. %");
    setupCombo(detectorMode,"detectorMode","Detector IA");
    setupCombo(genreProfile,"genreProfile","Perfil género");
    // Perfil de género: aplica el procesador al cambiar el parámetro
    // (interfaz, automatización, estado o A/B); aquí solo se refleja.
    genreProfile.c.onChange=[this]{syncModeButtons();};
    // Macro simple de afinacion (sencillez UAD, valores visibles):
    // un gesto lleva de natural a duro moviendo Retune/Amount/Flex/
    // Humanize/Vibrato/Deslizamiento; cada valor queda en su perilla.
    tuneMacro.s.onValueChange=[this]{
        float v=proc.apvts.getRawParameterValue("tuneMacro")->load();
        tuneMacro.value.setText(String((int)std::round(v))+"%",dontSendNotification);
        if(applyingMacro)return;
        auto lerp=[](float a,float b,float t){return a+(b-a)*t;};
        // 0 natural -> 50 musical -> 100 duro
        float retune,amount,flex,hum,vib,slide;
        if(v<=50){float t=v/50.0f;
            retune=lerp(80,20,t);amount=lerp(85,100,t);flex=lerp(45,25,t);
            hum=lerp(50,30,t);vib=lerp(30,0,t);slide=lerp(60,25,t);
        }else{float t=(v-50)/50.0f;
            retune=lerp(20,0,t);amount=100;flex=lerp(25,0,t);
            hum=lerp(30,0,t);vib=lerp(0,-50,t);slide=lerp(25,0,t);
        }
        applyingMacro=true;
        setParam("retuneSpeed",retune);setParam("amount",amount);
        setParam("flexTune",flex);setParam("humanize",hum);
        setParam("naturalVibrato",vib);setParam("naturalSlide",slide);
        applyingMacro=false;
    };
    applyingMacro=true; tuneMacro.s.onValueChange(); applyingMacro=false;
    for(auto* l:{&choirInfo,&empInfo}){
        l->setJustificationType(Justification::centredLeft);
        l->setFont(Font(FontOptions(13.0f)));
        l->setColour(Label::textColourId,kMuted);
        l->setInterceptsMouseClicks(false,false);
        addAndMakeVisible(*l);
    }
    choirInfo.setText(String::fromUTF8(
                      "Dúo/Trío/Coro desde tu voz: desafinación, retardo, "
                      "formante y paneo por voz. Armonía sigue Key/Scale."),
                      dontSendNotification);
    empInfo.setText(String::fromUTF8(
                    "Empaste: difusión + ancho + cola. Apoyo: doble, apoyo "
                    "o ad-lib respuesta con retardo y paneo."),
                    dontSendNotification);
    for(int i=0;i<3;++i){
        auto& b=*advPageBtns[i];
        b.setClickingTogglesState(true);
        b.getProperties().set("redBtn",true);
        addAndMakeVisible(b);
        b.onClick=[this,i]{advancedPage=i;refreshAdvancedVisibility();};
    }
    advPageBtns[0]->setToggleState(true,dontSendNotification);
    // Empaste por género: aplica el procesador (ver genreProfile).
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
    forgetBtn.getProperties().set("redBtn",true);
    addAndMakeVisible(forgetBtn);
    forgetBtn.setTooltip("Olvida el perfil aprendido local (registro/tonalidad). "
                         "Nada sale de tu computadora");
    forgetBtn.onClick=[this]{proc.forgetLearn();};
    // --- Franja de funciones (divulgacion progresiva) ---
    // Basico por defecto: oculta. Sale solo al tocar Funciones dentro
    // de Advanced y se vuelve a esconder igual; presencia tal cual.
    stripToggleBtn.getProperties().set("redBtn",true);
    stripToggleBtn.setTooltip(String::fromUTF8("Funciones: ejecución Voz/Instrumento/Oído, "
        "guardián, instrumento, confianza IA, memoria y cuaderno"));
    addAndMakeVisible(stripToggleBtn);
    stripToggleBtn.onClick=[this]{
        stripOpen=!stripOpen;
        stripToggleBtn.setButtonText(stripOpen?"Funciones -":"Funciones +");
        int w=getWidth();
        if(auto* c=getConstrainer())
            c->setFixedAspectRatio(1280.0/(800+(advancedOpen?190:0)
                                           +((advancedOpen&&stripOpen)?(int)kStripH:0)));
        setSize(w,(int)std::round(w/1280.0*(800+(advancedOpen?190:0)
                                           +((advancedOpen&&stripOpen)?(int)kStripH:0))));
        refreshStripVisibility(); resized(); repaint();
    };
    for(int i=0;i<3;++i){
        auto& b=*execBtns[i];
        b.setClickingTogglesState(true);
        addAndMakeVisible(b); stripComps.push_back(&b);
        b.onClick=[this,i]{setParam("executionMode",(float)i);syncStrip();};
    }
    execBtns[0]->setTooltip(String::fromUTF8("Voz: afinación vocal completa"));
    execBtns[1]->setTooltip(String::fromUTF8("Instrumento: analiza y guía cuerda/cents/tensión; el sonido sale seco exacto, sin tocar"));
    execBtns[2]->setTooltip(String::fromUTF8("Oído: guía suave al 25% para entrenar el oído"));
    stripForgetBtn.getProperties().set("redBtn",true);
    stripForgetBtn.setTooltip("Olvida la memoria local aprendida. "
                              "Nada sale de tu computadora");
    addAndMakeVisible(stripForgetBtn); stripComps.push_back(&stripForgetBtn);
    stripForgetBtn.onClick=[this]{proc.forgetLearn();syncStrip();};
    notebookBtn.setTooltip(String::fromUTF8("Cuaderno: por qué se eligió eso; "
                           "abre el detalle solo si quieres"));
    addAndMakeVisible(notebookBtn); stripComps.push_back(&notebookBtn);
    notebookBtn.onClick=[this]{
        notebookDetail=!notebookDetail;
        notebookBtn.setButtonText(notebookDetail?"Ocultar":"Ver / ajustar");
        refreshStripVisibility(); syncStrip();
    };
    auto stripLabel=[this](Label& l,const char* t,bool bold=false){
        l.setText(String::fromUTF8(t),dontSendNotification);
        l.setFont(Font(FontOptions(bold?15.0f:13.0f,
                                   bold?Font::bold:Font::plain)));
        l.setColour(Label::textColourId,bold?kText:kMuted);
        l.setInterceptsMouseClicks(false,false);
        addAndMakeVisible(l); stripComps.push_back(&l);
    };
    stripLabel(stripExecLabel,"Ejecución");
    stripLabel(stripGuardLabel,"Guardián");
    stripLabel(stripConfLabel,"Confianza IA - voz");
    stripLabel(stripMemLabel,"Memoria");
    stripLabel(notebookLabel,"",true);
    stripLabel(notebookDetailLabel,"");
    stripLabel(stripFormLabel,"");
    // Guardián ajustable: slider + valor real por guardián; el punto
    // pintado refleja valor y estado (ver paint).
    stripLabel(guardSilenceLabel,"Silencio");
    stripLabel(guardBreathLabel,"Respiración");
    stripLabel(guardSilenceValue,"");
    stripLabel(guardBreathValue,"");
    guardSilenceValue.setColour(Label::textColourId,kRed);
    guardBreathValue.setColour(Label::textColourId,kRed);
    auto guardSlider=[this](Slider& sl,const char* id,const char* tip){
        sl.setSliderStyle(Slider::LinearHorizontal);
        sl.setTextBoxStyle(Slider::NoTextBox,false,0,0);
        sl.setTooltip(tip);
        addAndMakeVisible(sl); stripComps.push_back(&sl);
        return std::make_unique<SliderAtt>(proc.apvts,id,sl);
    };
    guardSilenceAtt=guardSlider(guardSilenceSlider,"silenceGuard",
        "Guardián de silencio: 0 = apagado; más alto cierra el fondo "
        "antes. El punto se llena con el valor y lleva anillo blanco "
        "cuando el fondo está cerrado");
    guardBreathAtt=guardSlider(guardBreathSlider,"breathGuard",
        "Guardián de respiración: respiración y consonantes sin afinar. "
        "El punto se enciende cuando está protegiendo");
    guardSilenceSlider.onValueChange=[this]{syncStrip();};
    guardBreathSlider.onValueChange=[this]{syncStrip();};
    // Afinador de instrumentos: selector básico + lectura real
    // (nota/cuerda/cents/guía tensar-aflojar) solo dentro de Funciones.
    stripLabel(instrumentLabel,"Instrumento",true);
    stripLabel(instrumentReading,"");
    instrumentReading.setColour(Label::textColourId,kText);
    instrumentReading.setInterceptsMouseClicks(true,false); // tooltip guía
    if(auto* par=dynamic_cast<AudioParameterChoice*>(
            proc.apvts.getParameter("instrumentProfile")))
        instrumentCombo.addItemList(par->choices,1);
    instrumentCombo.setJustificationType(Justification::centred);
    instrumentCombo.setTooltip(String::fromUTF8("Perfil de instrumento para afinar: "
        "guitarra, bajo, arpa, tres cubano, cuatro puertorriqueño, "
        "ukelele, violín o cromático"));
    addAndMakeVisible(instrumentCombo); stripComps.push_back(&instrumentCombo);
    instrumentAtt=std::make_unique<ComboAtt>(proc.apvts,"instrumentProfile",
                                             instrumentCombo);
    instrumentCombo.onChange=[this]{lastInstrumentMs=0;syncStrip();};
    for(auto* c:stripComps)c->setVisible(false);
    stripToggleBtn.setVisible(false);
    auto captureAB=[this](ValueTree& st,std::array<int,12>& notes){
        st=proc.apvts.copyState();
        for(int i=0;i<12;++i)notes[(size_t)i]=proc.noteState[(size_t)i].load();
    };
    auto recallAB=[this](const ValueTree& st,const std::array<int,12>& notes){
        if(!st.isValid())return;
        proc.recallState(st.createCopy());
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
    {
        auto knobComps=[this](Knob& k,int page){
            for(auto* c:{(Component*)&k.s,(Component*)&k.name,(Component*)&k.value}){
                advancedComps.push_back(c); pageComps[page].push_back(c);
                c->setVisible(false);
            }
        };
        auto comboComps=[this](Combo& c,int page){
            for(auto* x:{(Component*)&c.c,(Component*)&c.name}){
                advancedComps.push_back(x); pageComps[page].push_back(x);
                x->setVisible(false);
            }
        };
        auto addPage=[this](Component* c,int page){
            advancedComps.push_back(c); pageComps[page].push_back(c);
            c->setVisible(false);
        };
        // Página 0 General (la de siempre)
        knobComps(amount,0); knobComps(throat,0); knobComps(empaste,0);
        knobComps(harmInterval,0); knobComps(harmMix,0); knobComps(dblAmount,0);
        knobComps(tuneMacro,0); knobComps(naturalEmotion,0);
        knobComps(naturalSlide,0);
        addPage(&doubler.b,0); addPage(&latencyMode,0);
        comboComps(detectorMode,0); comboComps(genreProfile,0);
        addPage(&abBtnA,0); addPage(&abBtnB,0); addPage(&forgetBtn,0);
        // Página 1 Coros + armonías diatónicas
        comboComps(choirMode,1);
        knobComps(choirMix,1); knobComps(choirDetune,1); knobComps(choirDelay,1);
        knobComps(choirWidth,1); knobComps(choirFormant,1); knobComps(choirTune,1);
        comboComps(harmonyVoicing,1); knobComps(harmNaturalize,1);
        addPage(&choirInfo,1);
        // Página 2 Empaste avanzado + apoyos vocales
        knobComps(empDiffusion,2); knobComps(empWidth,2); knobComps(empTail,2);
        comboComps(empPreset,2); comboComps(supportMode,2);
        knobComps(supportDelay,2); knobComps(supportDetune,2);
        knobComps(supportPan,2);
        addPage(&empInfo,2);
        // Comunes a las tres páginas
        for(auto* c:{(Component*)&latencyLabel,(Component*)&graphLabel,
                     (Component*)advPageBtns[0],(Component*)advPageBtns[1],
                     (Component*)advPageBtns[2]}){
            advancedComps.push_back(c); c->setVisible(false);
        }
    }
    latencyLabel.setFont(12.0f); graphLabel.setFont(12.0f);
    graphLabel.setText(String::fromUTF8("Graph: curva en vivo (edición por nota: en camino)"),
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
        refreshAdvancedVisibility();
        // El panel Advanced EXPANDE la ventana (no se sobrepone a perillas,
        // medidor ni teclado: ese era el solape reportado por Jorge).
        int w=getWidth();
        if(auto* c=getConstrainer())
            c->setFixedAspectRatio(1280.0/(800+(advancedOpen?190:0)+((advancedOpen&&stripOpen)?(int)kStripH:0)));
        setSize(w,(int)std::round(w/1280.0*(800+(advancedOpen?190:0)+((advancedOpen&&stripOpen)?(int)kStripH:0))));
        resized(); repaint();
    };
    preset.c.onChange=[this]{
        // El selector superior es la categoría (1-Lead Vocals, fijo como
        // en la portada); el nombre del preset va en la pantalla central.
        // Los valores los aplica el procesador al cambiar el parámetro
        // (también por automatización/estado/A/B, sin bucles).
        syncModeButtons();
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
    tracking.s.setTooltip(String::fromUTF8("Tracking: sensibilidad de detección (50 = normal)"));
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
    humanize.s.setTooltip(String::fromUTF8("Humanize: corrección más suave en notas largas (solo Modern)"));
    graphModeBtn.setTooltip(String::fromUTF8("Graph Mode: curva en vivo; edición por nota en camino"));
    harmony.b.setTooltip(String::fromUTF8("Harmony Player: armonías que siguen Key/Scale "
                         "(voicing y naturalize en Advanced > Coros)"));
    choirMode.c.setTooltip("Coro: Duo (1 voz), Trio (2) o Coro (6) desde tu voz");
    choirMix.s.setTooltip("Coro Mix: nivel del coro frente a la voz principal");
    choirDetune.s.setTooltip(String::fromUTF8("Desafinación del coro en cents entre voces (0-50)"));
    choirDelay.s.setTooltip("Retardo del coro en ms entre voces (0-40)");
    choirWidth.s.setTooltip(String::fromUTF8("Ancho estéreo del coro (0=centro, 100=abierto)"));
    choirFormant.s.setTooltip("Variacion de formante por voz del coro (cuerpos distintos)");
    choirTune.s.setTooltip(String::fromUTF8("Afinación del coro: 100 sigue la corrección, 0 suena crudo"));
    harmonyVoicing.c.setTooltip(String::fromUTF8("Armonía: tercera/quinta/octava/acorde en la escala, "
                                "o intervalo libre con la perilla Harm. Int"));
    harmNaturalize.s.setTooltip(String::fromUTF8("Naturalize: micro-variación de pitch, tiempo y "
                                "formante por armonía (menos robot)"));
    empDiffusion.s.setTooltip(String::fromUTF8("Empaste Difusión: densidad de la difusión que pega la voz"));
    empWidth.s.setTooltip(String::fromUTF8("Empaste Ancho: cruce estéreo (0=pegado, 100=abierto)"));
    empTail.s.setTooltip(String::fromUTF8("Empaste Cola: cola de difusión tras la voz (0=sin cola)"));
    empPreset.c.setTooltip(String::fromUTF8("Preset de empaste por género (Manual no toca nada)"));
    supportMode.c.setTooltip("Apoyo: Doble pegado, Apoyo con cuerpo, "
                             "Ad-Lib respuesta con retardo largo");
    supportDelay.s.setTooltip("Retardo extra del apoyo en ms (0-120)");
    supportDetune.s.setTooltip(String::fromUTF8("Desafinación del apoyo en cents (-25 a +25)"));
    supportPan.s.setTooltip("Paneo del apoyo (-100 izquierda, +100 derecha)");
    tuneMacro.s.setTooltip(String::fromUTF8("Afinación: macro simple natural->duro; mueve Retune, "
                           "Amount, Flex, Humanize, Vibrato y Deslizamiento "
                           "(valores visibles en cada perilla)"));
    naturalEmotion.s.setTooltip(String::fromUTF8("Emoción: zona muerta expresiva en cents cerca "
                                "de la nota (solo Modern)"));
    naturalSlide.s.setTooltip("Deslizamiento: protege slides y scoops "
                              "intencionales (solo Modern)");
    removeBtn.setTooltip("Keyboard Edit: activo = clic quita la nota (Remove); "
                         "inactivo = clic exime la nota (Bypass por nota)");
    bypass.b.setTooltip("Bypass global del plugin");
    latch.b.setTooltip("Latch: activo fija el estado de la tecla; inactivo, solo al pulsar");
    latencyMode.setTooltip("Recording = 12 ms (grabar/monitorear); Mix HQ = 24 ms "
                           "(mezcla, graves más precisos). Se aplica al instante");
    detectorMode.c.setTooltip(String::fromUTF8("Detector: Híbrido = YIN preciso + IA EPMO que rescata "
        "cuando duda; YIN clásico puro; IA EPMO manda (confianza abajo)"));
    empaste.s.setTooltip(String::fromUTF8("Empaste: difusión corta que pega la voz (glue) sin ensuciar; 0 = seco"));
    abBtnA.setTooltip("A/B: guarda y compara dos configuraciones completas");
    abBtnB.setTooltip("A/B: guarda y compara dos configuraciones completas");
    key.c.setTooltip(String::fromUTF8("Key: tonalidad de la canción (C, C#, D...). El teclado muestra la escala"));
    scale.c.setTooltip(String::fromUTF8("Scale: Mayor, Menor y demás escalas. Las notas fuera se atenúan en el teclado"));
    syncModeButtons();
    setResizable(true,true);
    // Tamaño manejable en Cubase (antes 1280x800, Jorge lo vio bastante grande)
    setResizeLimits(832,520,1536,1400);
    if(auto* c=getConstrainer())c->setFixedAspectRatio(1280.0/800.0);
    setSize(1024,640);
    startTimerHz(15);
}
EPMOTuneEditor::~EPMOTuneEditor(){setLookAndFeel(nullptr);}

void EPMOTuneEditor::setParam(const char* id,float v){
    if(auto* par=proc.apvts.getParameter(id))
        par->setValueNotifyingHost(par->convertTo0to1(v));
}
void EPMOTuneEditor::refreshAdvancedVisibility(){
    for(auto* c:advancedComps)c->setVisible(false);
    if(!advancedOpen){refreshStripVisibility();return;}
    for(auto* c:pageComps[advancedPage])c->setVisible(true);
    latencyLabel.setVisible(true);
    graphLabel.setVisible(false); // el texto ya va en la curva Graph
    for(int i=0;i<3;++i){
        advPageBtns[i]->setVisible(true);
        advPageBtns[i]->setToggleState(i==advancedPage,dontSendNotification);
    }
    refreshStripVisibility();
}
void EPMOTuneEditor::refreshStripVisibility(){
    // Divulgacion progresiva: al abrir, sencillo. Advanced cerrado =
    // vista inicial simple; la franja solo existe dentro de Advanced
    // y solo tras tocar Funciones. El detalle del cuaderno, un paso mas.
    bool show=advancedOpen&&stripOpen;
    for(auto* c:stripComps)c->setVisible(show);
    notebookDetailLabel.setVisible(show&&notebookDetail);
    stripToggleBtn.setVisible(advancedOpen);
    if(show)syncStrip();
}
void EPMOTuneEditor::syncStrip(){
    int mode=(int)proc.apvts.getRawParameterValue("executionMode")->load();
    for(int i=0;i<3;++i)
        execBtns[i]->setToggleState(i==mode,dontSendNotification);
    float retune=proc.apvts.getRawParameterValue("retuneSpeed")->load();
    float flex=proc.apvts.getRawParameterValue("flexTune")->load();
    float hum=proc.apvts.getRawParameterValue("humanize")->load();
    float emp=proc.apvts.getRawParameterValue("empaste")->load();
    bool classic=proc.apvts.getRawParameterValue("character")->load()>0.5f;
    String how=String::fromUTF8(classic?"cuantización clásica marcada"
               :retune<=5?"efecto duro":retune<=20?"afinación moderna"
               :retune<=50?"afinación suave":"afinación transparente");
    // OJO: String(float,0) en JUCE = precision completa (20.9789%);
    // los enteros visibles van redondeados a int (auditoria 15 dic).
    auto entero=[](float v){return String((int)std::round(v));};
    notebookLabel.setText("Cuaderno:  "+how
        +(classic?", vibrato aplanado":", vibrato protegido")
        +" - empaste "+entero(emp)+" - sin chasquidos",
        dontSendNotification);
    notebookDetailLabel.setText(
        "Detalle: Retune "+entero(retune)+" ms - Flex "
        +entero(flex)+" - Humanize "+entero(hum)
        +" - guardián silencio "
        +entero(proc.apvts.getRawParameterValue("silenceGuard")->load())
        +" / respiración "
        +entero(proc.apvts.getRawParameterValue("breathGuard")->load())
        +" - memoria local borrable, nada sale de tu computadora",
        dontSendNotification);
    stripFormLabel.setText("Tu forma: Retune "+entero(retune)
        +" - Flex "+entero(flex)
        +" - Humanize "+entero(hum),dontSendNotification);
    stripConfLabel.setText("Confianza IA - voz   "
        +String(proc.aiVoicing.load()*100.0f,1)+" %",dontSendNotification);
    // Guardián: valor real junto a cada slider (parámetro, no adorno)
    guardSilenceValue.setText(
        entero(proc.apvts.getRawParameterValue("silenceGuard")->load())+"%",
        dontSendNotification);
    guardBreathValue.setText(
        entero(proc.apvts.getRawParameterValue("breathGuard")->load())+"%",
        dontSendNotification);
    updateInstrumentReading();
}
void EPMOTuneEditor::updateInstrumentReading(){
    int mode=(int)proc.apvts.getRawParameterValue("executionMode")->load();
    if(mode!=1){
        instrumentReading.setText(String::fromUTF8(
            "Elige Instrumento arriba para afinar con guía de cuerda, "
            "cents y tensión (el sonido no se toca)."),
            dontSendNotification);
        return;
    }
    // Análisis real con InstrumentTuner (FFT) en el hilo de mensajes,
    // como mucho cada 120 ms y solo con la franja abierta.
    auto now=Time::getMillisecondCounter();
    if(now-lastInstrumentMs<120)return;
    lastInstrumentMs=now;
    auto r=proc.analyzeInstrument();
    int idx=jlimit(0,7,(int)proc.apvts.getRawParameterValue(
                        "instrumentProfile")->load());
    const auto& profile=EPMOTuneProcessor::basicInstrumentProfiles()[(size_t)idx];
    if(!r.valid||r.stringIndex<0){
        instrumentReading.setText(
            String::fromUTF8(profile.name.c_str())
            +String::fromUTF8(" - toca una cuerda al aire, fuerza "
                              "normal, y deja que suene…"),
            dontSendNotification);
        instrumentReading.setTooltip(String::fromUTF8(profile.note.c_str()));
        return;
    }
    const auto& str=profile.strings[(size_t)r.stringIndex];
    String cents=(r.cents>0?"+":"")+String((int)std::round(r.cents));
    // Guía corta visible; la guía completa de tensión va en el tooltip.
    double a=std::abs(r.cents);
    String guide=String::fromUTF8(a<=3?"Afinada, no tocar"
        :a<=5?(r.cents<0?"Tensar un pelo":"Aflojar un pelo y subir")
        :a<=15?(r.cents<0?"Tensar muy poco":"Aflojar un poco y subir")
        :a<=40?(r.cents<0?"Tensar en pasos pequeños"
                         :"Aflojar y volver subiendo")
        :a<=100?(r.cents<0?"Está baja: tensar por pasos"
                          :"Está alta: aflojar y subir")
        :"Lejos: confirma la cuerda y acércate por pasos");
    instrumentReading.setText(
        String::fromUTF8(profile.name.c_str())+" · "
        +String::fromUTF8(str.label.c_str())+" "
        +String(epmo2::instrumentos::noteName(str.midi))+" · "
        +String(r.hz,1)+" Hz · "+cents+" cents · "+guide,
        dontSendNotification);
    instrumentReading.setTooltip(
        String::fromUTF8(r.guidance.c_str())
        +String::fromUTF8(" Tensión orientativa ")
        +String(r.tensionChangePct,1)+"%. "
        +String::fromUTF8(profile.note.c_str()));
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
    for(auto* k:{&flex,&humanize,&vibrato,&formant,&transpose,&throat,
                 &naturalEmotion,&naturalSlide}){
        k->s.setEnabled(!classic);
        k->s.setAlpha(classic?0.35f:1.0f);
        k->name.setAlpha(classic?0.35f:1.0f);
        k->value.setAlpha(classic?0.35f:1.0f);
    }
    flex.s.setTooltip(String::fromUTF8(classic?"Flex Tune: no aplica en Classic (cuantización dura)"
                              :"Flex Tune: tolerancia expresiva cerca de la nota"));
    humanize.s.setTooltip(String::fromUTF8(classic?"Humanize: no aplica en Classic (cuantización dura)"
                                  :"Humanize: corrección más suave en notas largas"));
    vibrato.s.setTooltip(classic?"Natural Vibrato: no aplica en Classic (vibrato aplanado)"
                                 :"Natural Vibrato: -100 aplana, +100 preserva/exagera");
    modernBtn.setTooltip("Modern: transparente y musical; Flex, Humanize y "
                         "vibrato natural activos, formante neutro");
    classicBtn.setTooltip(String::fromUTF8("Classic: autotune clásico marcado; retune corto con "
                          "escalón, cuantización dura, formante que sigue a la "
                          "corrección y empaste propio"));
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
    String autoKeyInfo;
    if(proc.autoKeyTopKey[0].load()>=0){
        autoKeyInfo="   |   Auto Key:";
        for(int i=0;i<3;++i){
            int k=proc.autoKeyTopKey[(size_t)i].load();
            int s=proc.autoKeyTopScale[(size_t)i].load();
            float conf=proc.autoKeyTopConf[(size_t)i].load();
            if(k<0)continue;
            autoKeyInfo+=" "+String(names[k])+(s==2?" Menor ":" Mayor ")
                        +String((int)std::round(conf))+"%"+(i<2?" ·":"");
        }
    }
    scaleInfo.setFont(Font(FontOptions(
        (autoKeyInfo.isEmpty()?15.0f:12.0f)*getWidth()/1280.0f,Font::bold)));
    scaleInfo.setText("Key: "+String(names[key])+"   Scale: "+scaleName+"   Notas: "+notes.trim()
                      +(classic?"   |   Classic: Flex/Humanize/Vibrato/Formant/Transpose no aplican"
                               :"   |   Modern: todos los controles activos")
                      +autoKeyInfo,
                      dontSendNotification);
}
void EPMOTuneEditor::setupKnob(Knob& k,const char* id,const char* label){
    k.s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
    k.s.setTextBoxStyle(Slider::NoTextBox,false,0,0);
    k.s.setRotaryParameters(MathConstants<float>::pi*1.25f,
                            MathConstants<float>::pi*2.75f,true);
    k.name.setText(String::fromUTF8(label),dontSendNotification);
    k.name.setJustificationType(Justification::centred);
    k.value.setJustificationType(Justification::centred);
    k.value.setColour(Label::textColourId,kRed);
    addAndMakeVisible(k.s);addAndMakeVisible(k.name);addAndMakeVisible(k.value);
    k.att=std::make_unique<SliderAtt>(proc.apvts,id,k.s);
    k.s.onValueChange=[this,&k,id]{
        float v=proc.apvts.getRawParameterValue(id)->load();
        String sid=id;
        String t=sid=="detune"?String(v,1)+"Hz "+String((int)std::round(1200*std::log2(v/440.0)))+"c":
                 sid=="mix"||sid=="amount"?String((int)std::round(v))+"%":
                 sid=="naturalVibrato"?String(v/100.0f,1)
                                      :String((int)std::round(v));
        k.value.setText(t,dontSendNotification);
    };
    k.s.onValueChange();
    knobRegistry.push_back({&k,id});
}
void EPMOTuneEditor::syncKnobsFromParams(){
    // Perilla y etiqueta = parámetro real. El attachment normalmente
    // ya lo hace; esto garantiza la coherencia visual tras aplicar
    // preset/género/empaste diferido (automatización/estado/A/B),
    // donde la captura ui-19 mostró perillas con valores viejos.
    for(auto& entry:knobRegistry){
        Knob* k=entry.first; const char* id=entry.second;
        if(k->s.isMouseButtonDown())continue; // no pelear con el gesto
        float v=proc.apvts.getRawParameterValue(id)->load();
        if(std::abs(k->s.getValue()-v)>0.001){
            k->s.setValue(v,dontSendNotification);
            k->s.repaint();
        }
        // Etiqueta siempre desde el parámetro (la macro no: su
        // onValueChange aplica el mapeo, no solo rotula).
        if(String(id)=="tuneMacro")
            k->value.setText(String((int)std::round(v))+"%",
                             dontSendNotification);
        else if(k->s.onValueChange)
            k->s.onValueChange();
    }
    // Guardián de la franja, igual criterio.
    auto syncGuard=[this](Slider& sl,const char* id){
        if(sl.isMouseButtonDown())return;
        float v=proc.apvts.getRawParameterValue(id)->load();
        if(std::abs(sl.getValue()-v)>0.001)
            sl.setValue(v,dontSendNotification);
    };
    syncGuard(guardSilenceSlider,"silenceGuard");
    syncGuard(guardBreathSlider,"breathGuard");
}
void EPMOTuneEditor::setupCombo(Combo& c,const char* id,const char* label){
    if(auto* par=dynamic_cast<AudioParameterChoice*>(proc.apvts.getParameter(id)))
        c.c.addItemList(par->choices,1);
    c.c.setJustificationType(Justification::centred);
    c.name.setText(String::fromUTF8(label),dontSendNotification);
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
    float nameW=big?jmax(d*1.7f,190.0f):104.0f;
    k.name.setFont(Font(FontOptions((big?16.0f:12.5f)*sc)));
    k.value.setFont(Font(FontOptions((big?15.0f:12.5f)*sc)));
    k.name.setBounds(S(cx-nameW/2),S(cy-d/2-nameH-13),S(nameW),S(nameH));
    k.value.setBounds(S(cx-50),S(cy+d/2+11),S(100),S(valH));
}
void EPMOTuneEditor::timerCallback(){
    keyboard.refresh();
    syncKnobsFromParams();
    syncModeButtons(); // Key/Scale/notas siempre al día en la barra inferior
    if(proc.apvts.getRawParameterValue("mode")->load()>0.5f)repaint();
    if(advancedOpen&&stripOpen){syncStrip();repaint();}
    double ms=1000.0*proc.latencySamples()/jmax(1.0,proc.getSampleRate());
    latencyLabel.setText("Latencia: "+String(proc.latencySamples())
        +" muestras ("+String(ms,1)+" ms)"
        "  |  IA EPMO confianza "
        +String((int)std::round(proc.aiConfidence.load()*100.0f))
        +"% voz "+String((int)std::round(proc.aiVoicing.load()*100.0f))+"%"
        +(proc.learnedMeanHz.load()>0
            ? "  |  perfil ~"
              +String((int)std::round(proc.learnedMeanHz.load()))+" Hz"
            : String()),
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
    float yOff=(advancedOpen?190.0f:0.0f)+((advancedOpen&&stripOpen)?kStripH:0.0f);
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
        g.drawText(String::fromUTF8("Graph en vivo - edición por nota en camino"),
                   gr.withHeight(S(16)),Justification::centred);
    }
    // panel Advanced desplegado: franja propia 600..750 (ventana expandida),
    // no tapa perillas ni medidor
    if(advancedOpen){
        g.setColour(Colour(0xf0141618));
        g.fillRoundedRectangle(S(40),S(602),S(1200),S(186),S(10));
        g.setColour(Colour(0x33ffffff));
        g.drawRoundedRectangle(S(40),S(602),S(1200),S(186),S(10),1.0f);
    }
    // Franja de funciones (solo si Jorge la abrió): panel propio bajo
    // Advanced, presencia tal cual, nada se mueve ni se tapa.
    if(advancedOpen&&stripOpen){
        g.setColour(Colour(0xf0141618));
        g.fillRoundedRectangle(S(40),S(796),S(1200),S(152),S(10));
        g.setColour(Colour(0x33ffffff));
        g.drawRoundedRectangle(S(40),S(796),S(1200),S(152),S(10),1.0f);
        // Guardián: puntos que reflejan valor y estado reales.
        // Silencio: relleno según valor; anillo blanco si el fondo está
        // cerrado ahora (ganancia ~0). En Instrumento/Bypass el guardián
        // no toca la salida: el punto solo muestra el valor.
        float silV=proc.apvts.getRawParameterValue("silenceGuard")->load();
        float breV=proc.apvts.getRawParameterValue("breathGuard")->load();
        bool untouched=proc.apvts.getRawParameterValue("bypass")->load()>0.5f
            ||(int)proc.apvts.getRawParameterValue("executionMode")->load()==1;
        auto guardDot=[&](float cx,float cy,float value,bool active){
            if(value<=0.5f){
                g.setColour(Colour(0xff777d83));
                g.drawEllipse(S(cx-5),S(cy-5),S(10),S(10),1.2f);
                return;
            }
            float alpha=active?1.0f:0.30f+0.70f*value/100.0f;
            g.setColour(kRed.withAlpha(alpha));
            g.fillEllipse(S(cx-5),S(cy-5),S(10),S(10));
            if(active){
                g.setColour(Colours::white);
                g.drawEllipse(S(cx-7),S(cy-7),S(14),S(14),1.4f);
            }
        };
        guardDot(409,833,silV,
                 !untouched&&proc.silenceGuardGain.load()<0.5f);
        guardDot(409,855,breV,proc.breathActive.load());
        // Confianza IA: barra fina roja
        float conf=jlimit(0.0f,1.0f,proc.aiVoicing.load());
        g.setColour(Colour(0x33ffffff));
        g.fillRoundedRectangle(S(660),S(840),S(220),S(8),S(4));
        g.setColour(kRed);
        if(conf>0.01f)
            g.fillRoundedRectangle(S(660),S(840),S(220*conf),S(8),S(4));
        // Memoria local
        g.setColour(kMuted); g.setFont(13.0f*sc);
        g.drawText("local",Rectangle<float>(S(1112),S(834),S(50),S(18)),
                   Justification::centredLeft);
        g.setColour(Colour(0x22ffffff));
        g.drawLine(S(60),S(866),S(1220),S(866),0.8f);
        g.drawLine(S(60),S(902),S(1220),S(902),0.8f);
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
    // Advanced: franja expandida 602..788, todo dentro sin solapes
    float yOff=(advancedOpen?190.0f:0.0f)+((advancedOpen&&stripOpen)?kStripH:0.0f);
    advancedBtn.setBounds(B(590,604+yOff,100,26));
    if(advancedOpen){
        latencyLabel.setBounds(B(70,762,900,18));
        // Pestañas Advanced: General | Coros | Empaste (misma franja,
        // sin tapar perillas ni teclado)
        advPageBtns[0]->setBounds(B(880,606,104,24));
        advPageBtns[1]->setBounds(B(990,606,104,24));
        advPageBtns[2]->setBounds(B(1100,606,104,24));
        // Página 0 General: macro + Natural + lo de siempre, sin solapes
        placeKnob(tuneMacro,120,690,52,sc);
        placeKnob(amount,225,690,52,sc);
        placeKnob(throat,330,690,52,sc);
        placeKnob(empaste,435,690,52,sc);
        placeKnob(naturalEmotion,540,690,52,sc);
        placeKnob(naturalSlide,645,690,52,sc);
        placeKnob(harmInterval,750,690,52,sc);
        placeKnob(harmMix,855,690,52,sc);
        placeKnob(dblAmount,960,690,52,sc);
        doubler.b.setBounds(B(908,746,104,22));
        latencyMode.setBounds(B(1035,660,175,30));
        detectorMode.name.setFont(13.0f*sc);
        detectorMode.name.setBounds(B(60,608,120,18));
        detectorMode.c.setBounds(B(185,602,200,28));
        genreProfile.name.setFont(13.0f*sc);
        genreProfile.name.setBounds(B(400,608,110,18));
        genreProfile.c.setBounds(B(515,602,200,28));
        forgetBtn.setBounds(B(730,602,130,28));
        abBtnA.setBounds(B(1060,700,40,30));
        abBtnB.setBounds(B(1108,700,40,30));
        // Página 1 Coros + armonías
        choirMode.name.setFont(13.0f*sc);
        choirMode.name.setBounds(B(60,654,130,18));
        choirMode.c.setBounds(B(60,674,130,30));
        placeKnob(choirMix,265,690,52,sc);
        placeKnob(choirDetune,380,690,52,sc);
        placeKnob(choirDelay,495,690,52,sc);
        placeKnob(choirWidth,610,690,52,sc);
        placeKnob(choirFormant,725,690,52,sc);
        placeKnob(choirTune,840,690,52,sc);
        harmonyVoicing.name.setFont(13.0f*sc);
        harmonyVoicing.name.setBounds(B(915,654,170,18));
        harmonyVoicing.c.setBounds(B(915,674,170,30));
        placeKnob(harmNaturalize,1160,690,52,sc);
        choirInfo.setBounds(B(60,742,1150,18));
        // Página 2 Empaste avanzado + apoyos
        placeKnob(empDiffusion,150,690,52,sc);
        placeKnob(empWidth,270,690,52,sc);
        placeKnob(empTail,390,690,52,sc);
        empPreset.name.setFont(13.0f*sc);
        empPreset.name.setBounds(B(460,654,170,18));
        empPreset.c.setBounds(B(460,674,170,30));
        supportMode.name.setFont(13.0f*sc);
        supportMode.name.setBounds(B(650,654,195,18));
        supportMode.c.setBounds(B(650,674,195,30));
        placeKnob(supportDelay,905,690,52,sc);
        placeKnob(supportDetune,1025,690,52,sc);
        placeKnob(supportPan,1145,690,52,sc);
        empInfo.setBounds(B(60,742,1150,18));
        stripToggleBtn.setBounds(B(1080,758,130,22));
        if(stripOpen){
            // Franja 796..948: ejecución/guardián/confianza/memoria,
            // fila de instrumento y cuaderno, sin solapes.
            stripExecLabel.setBounds(B(60,804,120,18));
            execBtns[0]->setBounds(B(60,826,70,26));
            execBtns[1]->setBounds(B(132,826,110,26));
            execBtns[2]->setBounds(B(244,826,70,26));
            stripGuardLabel.setBounds(B(404,804,120,18));
            guardSilenceLabel.setBounds(B(418,824,84,18));
            guardSilenceSlider.setBounds(B(504,824,92,18));
            guardSilenceValue.setBounds(B(598,824,44,18));
            guardBreathLabel.setBounds(B(418,846,84,18));
            guardBreathSlider.setBounds(B(504,846,92,18));
            guardBreathValue.setBounds(B(598,846,44,18));
            stripConfLabel.setBounds(B(660,804,260,18));
            stripMemLabel.setBounds(B(1000,804,120,18));
            stripForgetBtn.setBounds(B(1000,826,104,26));
            instrumentLabel.setBounds(B(60,874,104,20));
            instrumentCombo.setBounds(B(166,870,196,26));
            instrumentReading.setFont(Font(FontOptions(13.5f*sc,Font::bold)));
            instrumentReading.setBounds(B(376,872,844,22));
            notebookLabel.setFont(Font(FontOptions(13.5f*sc,Font::bold)));
            notebookLabel.setBounds(B(60,908,630,20));
            notebookBtn.setBounds(B(700,906,120,24));
            stripFormLabel.setBounds(B(840,908,380,20));
            notebookDetailLabel.setBounds(B(60,928,1160,16));
            notebookDetailLabel.setFont(Font(FontOptions(11.5f*sc)));
        }
    }
    // Barra teclado + piano: botones e info sin encimarse
    bypass.b.setBounds(B(24,640+yOff,84,24));
    removeBtn.setBounds(B(120,640+yOff,92,24));
    scaleInfo.setFont(Font(FontOptions(15.0f*sc,Font::bold)));
    scaleInfo.setBounds(B(224,640+yOff,880,24));
    latch.b.setBounds(B(1128,640+yOff,76,24));
    keyboard.setBounds(B(3,673+yOff,1274,127));
}
