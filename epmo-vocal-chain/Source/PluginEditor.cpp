#include "PluginEditor.h"
#include <BinaryData.h>
using namespace juce;

// Paleta EPMO: gris rack, rojo del ojo, negro profundo, plateado
static const Colour kBg{0xff050505}, kPanel{0xff2b2b30}, kRed{0xffe10600},
                    kWhite{0xffffffff}, kGrey{0xffc9ccd1};

EPMOVocalChainEditor::EPMOVocalChainEditor(EPMOVocalChainProcessor& p)
    : AudioProcessorEditor(&p), proc(p) {
    setLookAndFeel(&metalLaf);
    logo=ImageCache::getFromMemory(BinaryData::epmologo_jpg,BinaryData::epmologo_jpgSize);
    addSection("MACRO");
    addKnob("macroColor","COLOR"); addKnob("macroCompress","COMPRIMIR");
    addKnob("macroAir","AIRE"); addKnob("macroFx","FX");
    addSection("ENTRADA / PREAMP");
    addKnob("inputGain","Entrada"); addToggle("phaseInv","Fase Ø"); addToggle("pad20","Pad -20");
    addCombo("consoleFlavor","Sabor consola"); addToggle("preOn","Preamp");
    addKnob("preDrive","Drive"); addKnob("preTone","Tono"); addKnob("preOut","Salida");
    addSection("MICRÓFONO");
    addToggle("micOn","Mic"); addCombo("micType","Perfil"); addKnob("micAmount","Cantidad");
    addCombo("polarPattern","Patrón polar");
    addSection("LIMPIEZA");
    addToggle("cleanOn","Limpieza"); addCombo("humFreq","Anti-zumbido");
    addKnob("humAmount","Zumbido"); addKnob("noiseAmount","Ruido");
    addSection("PUERTA / DE-ESSER");
    addToggle("gateOn","Puerta"); addKnob("gateThresh","Umbral"); addKnob("gateRelease","Release");
    addToggle("deOn","De-Esser"); addKnob("deFreq","Frecuencia"); addKnob("deAmount","Cantidad");
    addSection("ECUALIZADOR");
    addToggle("eqOn","EQ"); addToggle("eqPreComp","EQ antes comp");
    addCombo("eqFlavor","Sabor EQ"); addKnob("hpFreq","Paso Alto");
    addKnob("lowGain","Graves"); addKnob("lowFreq","Frec Graves");
    addKnob("midGain","Medios"); addKnob("midFreq","Frec Medios"); addKnob("midQ","Q Medios");
    addKnob("highGain","Agudos"); addKnob("highFreq","Frec Agudos");
    addSection("COMPRESOR");
    addToggle("compOn","Compresor"); addCombo("compType","Tipo");
    addToggle("compAll","Todo a la vez"); addKnob("compThresh","Umbral"); addKnob("compRatio","Ratio");
    addKnob("compAttack","Ataque"); addKnob("compRelease","Release"); addKnob("compMakeup","Makeup");
    addSection("AUTOTUNE");
    addToggle("tuneOn","Autotune"); addCombo("tuneKey","Tonalidad"); addCombo("tuneScale","Escala");
    addKnob("tuneAmount","Cantidad"); addKnob("tuneSpeed","Velocidad");
    addKnob("tuneFormant","Formante");
    addSection("DOUBLER / DELAY / REVERB");
    addToggle("dblOn","Doubler"); addKnob("dblAmount","Doubler Cant.");
    addKnob("dblDetune","Detune");
    addToggle("delayOn","Delay"); addCombo("delayFlavor","Sabor delay");
    addKnob("delayTime","Tiempo");
    addKnob("delayFb","Feedback"); addKnob("delayMix","Mezcla Delay");
    addKnob("fxDuck","Ducking FX");
    addToggle("verbOn","Reverb"); addCombo("verbFlavor","Sabor reverb");
    addKnob("verbSize","Tamaño");
    addKnob("verbDamp","Damp"); addKnob("verbMix","Mezcla Reverb");
    addSection("RISER (REVERB INVERTIDA)");
    addCombo("riserLength","Longitud"); addKnob("riserBpm","BPM manual");
    addCombo("riserSource","Fuente"); addKnob("riserSize","Size");
    addKnob("riserTone","Tone"); addKnob("riserWidth","Width");
    addKnob("riserTremolo","Tremolo"); addToggle("riserLowCut","Low Cut");
    addKnob("riserOut","Output");
    addSection("STUTTER");
    addCombo("stutterDiv","División"); addKnob("stutterReps","Repeticiones");
    addKnob("stutterPitch","Pitch"); addKnob("stutterPan","Paneo alterno");
    addKnob("stutterFade","Fundido");
    addSection("SALIDA");
    addToggle("limOn","Limitador"); addKnob("limCeil","Techo"); addKnob("master","Master");

    for(auto* b:{&captureBtn,&previewBtn,&exportBtn,&dragBtn,
                 &stutterCaptureBtn,&stutterPreviewBtn,&stutterDragBtn}){
        b->setColour(TextButton::buttonColourId,kPanel);
        b->setColour(TextButton::textColourOffId,kWhite);
        b->setColour(ComboBox::outlineColourId,kRed);
        addAndMakeVisible(*b);
    }
    riserStatus.setColour(Label::textColourId,kGrey);
    riserStatus.setFont(Font(12.0f));
    riserStatus.setText("RISER: canta/reproduce, pulsa CAPTURE y luego PREVIEW o arrastra al DAW.",
                        dontSendNotification);
    addAndMakeVisible(riserStatus);
    captureBtn.onClick=[this]{
        proc.captureAndGenerateRiser();
        riserStatus.setText("RISER generado: "+String(proc.getRiserDurationSeconds(),2)
                            +" s. PREVIEW para escuchar, DRAG TO DAW para arrastrar.",
                            dontSendNotification);
        repaint();
    };
    previewBtn.onClick=[this]{ proc.startRiserPreview(); };
    exportBtn.onClick=[this]{
        chooser=std::make_unique<FileChooser>("Guardar riser",
            File::getSpecialLocation(File::userMusicDirectory).getChildFile("EPMO-Riser.wav"),"*.wav");
        chooser->launchAsync(FileBrowserComponent::saveMode|FileBrowserComponent::canSelectFiles,
            [this](const FileChooser& fc){
                auto f=fc.getResult();
                if(f!=File{}) riserStatus.setText(
                    proc.exportRiserWav(f)?"Guardado: "+f.getFullPathName():"Error al guardar.",
                    dontSendNotification);
            });
    };
    dragBtn.onClick=[this]{
        auto f=File::getSpecialLocation(File::tempDirectory).getChildFile("EPMO-Riser.wav");
        if(proc.exportRiserWav(f))
            performExternalDragDropOfFiles({f.getFullPathName()},false,this);
        else
            riserStatus.setText("Primero pulsa CAPTURE para generar el riser.",dontSendNotification);
    };
    stutterCaptureBtn.onClick=[this]{
        proc.captureAndGenerateStutter();showStutterWave=true;
        riserStatus.setText("STUTTER generado: "+String(proc.getStutterDurationSeconds(),2)
            +" s. PREVIEW o arrastra al DAW.",dontSendNotification);repaint();};
    stutterPreviewBtn.onClick=[this]{proc.startStutterPreview();};
    stutterDragBtn.onClick=[this]{
        auto f=File::getSpecialLocation(File::tempDirectory).getChildFile("EPMO-Stutter.wav");
        if(proc.exportStutterWav(f))
            performExternalDragDropOfFiles({f.getFullPathName()},false,this);
        else riserStatus.setText("Primero pulsa STUTTER CAPTURE.",dontSendNotification);};
    viewport.setViewedComponent(&content,false);
    viewport.setScrollBarsShown(true,false);
    addAndMakeVisible(viewport);
    setResizable(true,true);
    setSize(980,640);
    startTimerHz(15);
}

void EPMOVocalChainEditor::addSection(const String& name){
    sections.push_back({name,(int)controls.size()});
    auto l=std::make_unique<Label>("",name);
    l->setColour(Label::textColourId,kRed);
    l->setFont(Font(14.0f,Font::bold));
    content.addAndMakeVisible(*l);
    headers.push_back(std::move(l));
}
void EPMOVocalChainEditor::addKnob(const String& id,const String& name){
    auto c=std::make_unique<Control>();
    c->label=std::make_unique<Label>("",name);
    c->label->setJustificationType(Justification::centred);
    c->label->setColour(Label::textColourId,kGrey);
    c->label->setFont(Font(12.0f));
    content.addAndMakeVisible(*c->label);
    c->slider=std::make_unique<Slider>(Slider::RotaryHorizontalVerticalDrag,Slider::TextBoxBelow);
    c->slider->setColour(Slider::rotarySliderFillColourId,kRed);
    c->slider->setColour(Slider::rotarySliderOutlineColourId,Colour(0xff333333));
    c->slider->setColour(Slider::thumbColourId,kWhite);
    c->slider->setColour(Slider::textBoxTextColourId,kWhite);
    c->slider->setColour(Slider::textBoxBackgroundColourId,kPanel);
    c->slider->setColour(Slider::textBoxOutlineColourId,Colour(0xff333333));
    content.addAndMakeVisible(*c->slider);
    c->sAtt=std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(proc.apvts,id,*c->slider);
    controls.push_back(std::move(c));
}
void EPMOVocalChainEditor::addCombo(const String& id,const String& name){
    auto c=std::make_unique<Control>();
    c->label=std::make_unique<Label>("",name);
    c->label->setJustificationType(Justification::centred);
    c->label->setColour(Label::textColourId,kGrey);
    c->label->setFont(Font(12.0f));
    content.addAndMakeVisible(*c->label);
    c->combo=std::make_unique<ComboBox>();
    c->combo->setColour(ComboBox::backgroundColourId,kPanel);
    c->combo->setColour(ComboBox::textColourId,kWhite);
    c->combo->setColour(ComboBox::outlineColourId,kRed);
    if(auto* param=dynamic_cast<AudioParameterChoice*>(proc.apvts.getParameter(id)))
        c->combo->addItemList(param->choices,1);
    content.addAndMakeVisible(*c->combo);
    c->cAtt=std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment>(proc.apvts,id,*c->combo);
    controls.push_back(std::move(c));
}
void EPMOVocalChainEditor::addToggle(const String& id,const String& name){
    auto c=std::make_unique<Control>();
    c->toggle=std::make_unique<ToggleButton>(name);
    c->toggle->setColour(ToggleButton::textColourId,kWhite);
    c->toggle->setColour(ToggleButton::tickColourId,kRed);
    c->toggle->setColour(ToggleButton::tickDisabledColourId,Colour(0xff444444));
    content.addAndMakeVisible(*c->toggle);
    c->bAtt=std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts,id,*c->toggle);
    controls.push_back(std::move(c));
}

void EPMOVocalChainEditor::paint(Graphics& g){
    g.fillAll(kBg);
    // panel gris cepillado tipo rack
    g.setColour(Colour(0xff232328));g.fillRect(0,0,getWidth(),60);
    g.setColour(Colour(0xff3a3a40));
    for(int y=2;y<60;y+=3)g.drawHorizontalLine(y,0,(float)getWidth());
    // tornillos de rack en esquinas
    g.setColour(Colour(0xff8a8a8a));
    for(auto pt:{Point<int>{8,8},Point<int>{getWidth()-14,8},
                 Point<int>{8,getHeight()-14},Point<int>{getWidth()-14,getHeight()-14}}){
        g.fillEllipse((float)pt.x,(float)pt.y,7,7);
        g.setColour(Colour(0xff333333));
        g.drawLine((float)pt.x+1,(float)pt.y+3.5f,(float)pt.x+6,(float)pt.y+3.5f,1.2f);
        g.setColour(Colour(0xff8a8a8a));
    }
    if(logo.isValid())
        g.drawImage(logo,Rectangle<int>(16,4,54,54).toFloat(),
                    RectanglePlacement::centred);
    g.setColour(kRed); g.fillRect(0,60,getWidth(),3);
    g.setColour(kWhite); g.setFont(Font(26.0f,Font::bold));
    g.drawText("EPMO VOCAL CHAIN",78,8,420,34,Justification::centredLeft);
    g.setColour(kGrey); g.setFont(Font(12.0f));
    g.drawText("EPMO ENTERTAINMENT USA  •  PRODUCIMOS, CREAMOS, INNOVAMOS",78,40,520,16,Justification::centredLeft);
    // teclado de escala + nota detectada
    {
        float hz=proc.detectedHz.load();
        int note=hz>0?(int)std::round(69+12*std::log2(hz/440.0)):-1;
        int kx=430,kw=13;
        const bool black[12]={false,true,false,true,false,false,true,false,true,false,true,false};
        for(int i=0;i<12;++i){
            bool active=note>=0&&((note%12)+12)%12==i;
            g.setColour(active?kRed:(black[i]?Colour(0xff222222):kWhite));
            g.fillRect(kx+i*kw,10,kw-1,black[i]?22:34);
        }
        static const char* names[12]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
        g.setColour(kWhite);g.setFont(Font(16.0f,Font::bold));
        g.drawText(note>=0?names[((note%12)+12)%12]:"—",kx+12*kw+6,10,44,24,Justification::centredLeft);
    }
    // VU con aguja (salida)
    {
        int cx=getWidth()-368,cy=52;
        g.setColour(Colour(0xfff5eeda));g.fillRoundedRectangle((float)cx-34,6,68,48,4);
        float level=jlimit(0.0f,1.15f,proc.outLevel.load());
        float ang=-0.7f+level*1.4f;
        g.setColour(kRed);
        g.drawLine((float)cx,(float)cy,cx+std::sin(ang)*38,cy-std::cos(ang)*38,2.0f);
        g.setColour(Colour(0xff333333));g.setFont(Font(9.0f,Font::bold));
        g.drawText("VU",cx-20,40,40,10,Justification::centred);
    }
    // meters + pitch readout
    auto meter=[&](int x,float level,const String& txt){
        g.setColour(kPanel); g.fillRect(x,14,140,12);
        g.setColour(level>0.95f?kRed:Colour(0xff2ecc71));
        g.fillRect(x,14,(int)(140*jlimit(0.0f,1.0f,level)),12);
        g.setColour(kGrey); g.setFont(Font(10.0f));
        g.drawText(txt,x,28,140,12,Justification::centredLeft);
    };
    meter(getWidth()-320,proc.inLevel.load(),"ENTRADA");
    meter(getWidth()-160,proc.outLevel.load(),"SALIDA");
    float hz=proc.detectedHz.load();
    g.setColour(kWhite); g.setFont(Font(12.0f));
    String pitch = hz>0 ? String(hz,1)+" Hz  ("+String(proc.correctionCents.load(),0)+" cents)"
                        : String("— Hz");
    g.drawText(pitch,getWidth()-320,42,300,14,Justification::centredRight);
    // riser waveform panel
    int panelY=getHeight()-150;
    g.setColour(kPanel); g.fillRect(0,panelY,getWidth(),150);
    g.setColour(kRed); g.fillRect(0,panelY,getWidth(),2);
    auto peaks=showStutterWave?proc.getStutterPeaks(160):proc.getRiserPeaks(160);
    int waveX=16,waveW=getWidth()-32,waveY=panelY+62,waveH=44;
    g.setColour(Colour(0xff222222)); g.fillRect(waveX,waveY,waveW,waveH);
    g.setColour(kWhite);
    for(int i=0;i<(int)peaks.size();++i){
        int x=waveX+i*waveW/(int)peaks.size();
        int h=jmax(1,(int)(peaks[(size_t)i]*waveH));
        g.fillRect(x,waveY+(waveH-h)/2,2,h);
    }
}

void EPMOVocalChainEditor::resized(){
    viewport.setBounds(0,64,getWidth(),getHeight()-64-150);
    int panelY=getHeight()-150;
    int bw=(getWidth()-64)/4;
    captureBtn.setBounds(16,panelY+8,bw,22);
    previewBtn.setBounds(16+bw+8,panelY+8,bw,22);
    exportBtn.setBounds(16+2*(bw+8),panelY+8,bw,22);
    dragBtn.setBounds(16+3*(bw+8),panelY+8,bw,22);
    int bw3=(getWidth()-48)/3;
    stutterCaptureBtn.setBounds(16,panelY+34,bw3,22);
    stutterPreviewBtn.setBounds(16+bw3+8,panelY+34,bw3,22);
    stutterDragBtn.setBounds(16+2*(bw3+8),panelY+34,bw3,22);
    riserStatus.setBounds(16,panelY+112,getWidth()-32,22);
    const int cellW=118, cellH=104, cols=jmax(1,(getWidth()-16)/cellW);
    int rows=((int)controls.size()+cols-1)/cols;
    int contentH=rows*cellH+sections.size()*26+16;
    content.setSize(getWidth()-14,contentH);
    // layout with section headers
    int y=8;
    size_t secIdx=0;
    for(size_t i=0;i<controls.size();){
        if(secIdx<sections.size() && sections[secIdx].index==(int)i){
            if(secIdx<headers.size()) headers[secIdx]->setBounds(8,y,getWidth()-30,22);
            y+=26; ++secIdx;
        }
        int rowStart=(int)i;
        for(int col=0;col<cols && i<controls.size();++col,++i){
            if(secIdx<sections.size() && sections[secIdx].index==(int)i && (int)i!=rowStart) break;
            auto& c=controls[i];
            int x=8+col*cellW;
            if(c->toggle) c->toggle->setBounds(x+6,y+34,cellW-12,28);
            if(c->label) c->label->setBounds(x,y,cellW,16);
            if(c->slider) c->slider->setBounds(x+14,y+14,cellW-28,cellH-18);
            if(c->combo) c->combo->setBounds(x+4,y+34,cellW-8,28);
        }
        y+=cellH;
    }
}
