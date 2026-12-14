#include "PluginEditor.h"
#include <BinaryData.h>
using namespace juce;
// Paleta EPMO: gris rack, rojo del ojo, negro profundo, plateado
static const Colour kBg{0xff050505},kPanel{0xff2b2b30},kRed{0xffe10600},
                    kWhite{0xffffffff},kGrey{0xffc9ccd1},kGreen{0xff2ecc71};

EPMOMasterEditor::EPMOMasterEditor(EPMOMasterProcessor& p)
    : AudioProcessorEditor(&p),proc(p){
    setLookAndFeel(&metalLaf);
    addSection("ENTRADA / OBJETIVO");
    addKnob("inputGain","Entrada");addCombo("target","Objetivo");
    addSection("EQ MASTERING");
    addToggle("eqOn","EQ");addKnob("hpFreq","Paso Alto");
    addKnob("lowGain","Graves");addKnob("midGain","Medios");addKnob("highGain","Agudos");
    logo=ImageCache::getFromMemory(BinaryData::epmologo_jpg,BinaryData::epmologo_jpgSize);
    addSection("CINTA");
    addToggle("tapeOn","Cinta");addKnob("tapeAmount","Cantidad");
    addSection("COMPRESOR DE BUS");
    addToggle("busOn","Bus");addCombo("busFlavor","Sabor");
    addKnob("busScFreq","Sidechain Hz");addKnob("busThresh","Umbral");addKnob("busRatio","Ratio");
    addKnob("busAttack","Ataque");addKnob("busRelease","Release");addKnob("busMakeup","Makeup");
    addSection("MULTIBANDA");
    addToggle("mbOn","Multibanda");addKnob("mbAmount","Cantidad");
    addKnob("mbLow","Graves");addKnob("mbMid","Medios");addKnob("mbHigh","Agudos");
    addSection("EXCITADOR / IMAGEN");
    addToggle("excOn","Excitador");addKnob("excAmount","Cantidad");
    addToggle("imgOn","Imagen");addKnob("width","Ancho");
    addToggle("monoBass","Mono Graves");addKnob("monoFreq","Frec Mono");
    addSection("ESPACIAL 3D");
    addToggle("spaceOn","Espacial 3D");addKnob("spaceAmount","Cantidad");
    addKnob("spaceDepth","Profundidad");
    addSection("EQ DINÁMICO / ESCUCHA");
    addToggle("dynEqOn","EQ Dinámico");addKnob("dynEqFreq","Frecuencia");
    addKnob("dynEqAmount","Cantidad");addCombo("listenCheck","Escucha");
    addKnob("refLevel","Referencia");
    addSection("LIMITADOR / SALIDA");
    addToggle("limOn","Limitador TP");addKnob("limCeil","Techo dBTP");
    addKnob("limDrive","Drive");addKnob("outputGain","Salida");

    for(auto* b:{&analyzeBtn,&resetBtn}){
        b->setColour(TextButton::buttonColourId,kRed);
        b->setColour(TextButton::textColourOffId,kWhite);
        addAndMakeVisible(*b);
    }
    status.setColour(Label::textColourId,kGrey);
    status.setFont(Font(12.0f));
    status.setText("Reproduce la mezcla y pulsa ANALIZAR para una muestra automática.",
                   dontSendNotification);
    addAndMakeVisible(status);
    analyzeBtn.onClick=[this]{status.setText(proc.analyzeAndApply(),dontSendNotification);};
    resetBtn.onClick=[this]{proc.resetMeters();};
    viewport.setViewedComponent(&content,false);
    viewport.setScrollBarsShown(true,false);
    addAndMakeVisible(viewport);
    setResizable(true,true);
    setSize(980,680);
    startTimerHz(15);
}
void EPMOMasterEditor::addSection(const String& name){
    sections.push_back({name,(int)controls.size()});
    auto l=std::make_unique<Label>("",name);
    l->setColour(Label::textColourId,kRed);l->setFont(Font(14.0f,Font::bold));
    content.addAndMakeVisible(*l);headers.push_back(std::move(l));
}
void EPMOMasterEditor::addKnob(const String& id,const String& name){
    auto c=std::make_unique<Control>();
    c->label=std::make_unique<Label>("",name);
    c->label->setJustificationType(Justification::centred);
    c->label->setColour(Label::textColourId,kGrey);c->label->setFont(Font(12.0f));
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
void EPMOMasterEditor::addCombo(const String& id,const String& name){
    auto c=std::make_unique<Control>();
    c->label=std::make_unique<Label>("",name);
    c->label->setJustificationType(Justification::centred);
    c->label->setColour(Label::textColourId,kGrey);c->label->setFont(Font(12.0f));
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
void EPMOMasterEditor::addToggle(const String& id,const String& name){
    auto c=std::make_unique<Control>();
    c->toggle=std::make_unique<ToggleButton>(name);
    c->toggle->setColour(ToggleButton::textColourId,kWhite);
    c->toggle->setColour(ToggleButton::tickColourId,kRed);
    c->toggle->setColour(ToggleButton::tickDisabledColourId,Colour(0xff444444));
    content.addAndMakeVisible(*c->toggle);
    c->bAtt=std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(proc.apvts,id,*c->toggle);
    controls.push_back(std::move(c));
}
void EPMOMasterEditor::paint(Graphics& g){
    g.fillAll(kBg);
    g.setColour(Colour(0xff232328));g.fillRect(0,0,getWidth(),118);
    g.setColour(Colour(0xff3a3a40));
    for(int y=2;y<118;y+=3)g.drawHorizontalLine(y,0,(float)getWidth());
    g.setColour(Colour(0xff8a8a8a));
    for(auto pt:{Point<int>{8,8},Point<int>{getWidth()-14,8},
                 Point<int>{8,getHeight()-14},Point<int>{getWidth()-14,getHeight()-14}}){
        g.fillEllipse((float)pt.x,(float)pt.y,7,7);
        g.setColour(Colour(0xff333333));
        g.drawLine((float)pt.x+1,(float)pt.y+3.5f,(float)pt.x+6,(float)pt.y+3.5f,1.2f);
        g.setColour(Colour(0xff8a8a8a));
    }
    if(logo.isValid())
        g.drawImage(logo,Rectangle<int>(16,2,52,52).toFloat(),RectanglePlacement::centred);
    g.setColour(kRed);g.fillRect(0,118,getWidth(),3);
    g.setColour(kWhite);g.setFont(Font(26.0f,Font::bold));
    g.drawText("EPMO MASTER",76,6,320,32,Justification::centredLeft);
    g.setColour(kGrey);g.setFont(Font(12.0f));
    g.drawText("EPMO ENTERTAINMENT USA  •  PRODUCIMOS, CREAMOS, INNOVAMOS",76,38,480,16,Justification::centredLeft);
    // medidores grandes
    struct M{String label;float value;String unit;};
    float target=proc.targetLufs();
    float integ=proc.lufsIntegrated.load();
    M meters[]={
        {"LUFS INT",integ,"LUFS"},
        {"LUFS CORTO",proc.lufsShort.load(),"LUFS"},
        {"LUFS MOM",proc.lufsMomentary.load(),"LUFS"},
        {"TRUE PEAK",proc.truePeakDb.load(),"dBTP"},
        {"PICO",proc.samplePeakDb.load(),"dB"},
        {"CREST/PSR",proc.crestDb.load(),"dB"},
        {"CORRELACIÓN",proc.correlation.load(),""},
        {"OBJETIVO",target-integ,"dB dif"},
    };
    int mw=(getWidth()-32)/8;
    for(int i=0;i<8;++i){
        int x=16+i*mw;
        g.setColour(kPanel);g.fillRect(x,58,mw-6,52);
        bool hot=(i==3&&meters[i].value>-1.0f)||(i==7&&std::abs(meters[i].value)<1.0f);
        g.setColour(hot?kRed:kWhite);g.setFont(Font(19.0f,Font::bold));
        g.drawText(String(meters[i].value,1),x,62,mw-6,24,Justification::centred);
        g.setColour(kGrey);g.setFont(Font(10.0f));
        g.drawText(meters[i].label+" "+meters[i].unit,x,90,mw-6,14,Justification::centred);
    }
    (void)kGreen;
}
void EPMOMasterEditor::resized(){
    viewport.setBounds(0,122,getWidth(),getHeight()-122-64);
    int y=getHeight()-60;
    analyzeBtn.setBounds(16,y,180,26);
    resetBtn.setBounds(204,y,180,26);
    status.setBounds(396,y,getWidth()-412,40);
    const int cellW=118,cellH=104,cols=jmax(1,(getWidth()-16)/cellW);
    int rows=((int)controls.size()+cols-1)/cols;
    content.setSize(getWidth()-14,rows*cellH+(int)sections.size()*26+16);
    int cy=8;size_t secIdx=0;
    for(size_t i=0;i<controls.size();){
        if(secIdx<sections.size()&&sections[secIdx].index==(int)i){
            if(secIdx<headers.size())headers[secIdx]->setBounds(8,cy,getWidth()-30,22);
            cy+=26;++secIdx;
        }
        int rowStart=(int)i;
        for(int col=0;col<cols&&i<controls.size();++col,++i){
            if(secIdx<sections.size()&&sections[secIdx].index==(int)i&&(int)i!=rowStart)break;
            auto& c=controls[i];int x=8+col*cellW;
            if(c->toggle)c->toggle->setBounds(x+6,cy+34,cellW-12,28);
            if(c->label)c->label->setBounds(x,cy,cellW,16);
            if(c->slider)c->slider->setBounds(x+14,cy+14,cellW-28,cellH-18);
            if(c->combo)c->combo->setBounds(x+4,cy+34,cellW-8,28);
        }
        cy+=cellH;
    }
}
