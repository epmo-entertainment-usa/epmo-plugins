#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// Acabado hardware EPMO: knobs metálicos con luz/sombra y escala,
// interruptores tipo toggle metálico. Paleta gris/rojo/negro/plateado.
struct MetalLookAndFeel : juce::LookAndFeel_V4 {
    void drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,
                          float pos,float startAngle,float endAngle,
                          juce::Slider&) override {
        using namespace juce;
        float diameter=(float)std::min(w,h)-14.0f;
        float cx=x+w/2.0f,cy=y+h/2.0f-4.0f,r=diameter/2.0f;
        float angle=startAngle+pos*(endAngle-startAngle);
        // escala con marcas
        g.setColour(Colour(0xff9aa0a8));
        for(int i=0;i<=10;++i){
            float a=startAngle+(endAngle-startAngle)*i/10.0f;
            float r1=r+4.0f,r2=r+(i%5==0?9.0f:6.5f);
            g.drawLine(cx+std::sin(a)*r1,cy-std::cos(a)*r1,
                       cx+std::sin(a)*r2,cy-std::cos(a)*r2,1.2f);
        }
        // sombra
        g.setColour(Colours::black.withAlpha(0.55f));
        g.fillEllipse(cx-r+2,cy-r+4,diameter,diameter);
        // cuerpo metálico con degradado
        ColourGradient grad(Colour(0xffd7dae0),cx-r,cy-r,
                            Colour(0xff3c3f45),cx+r,cy+r,false);
        grad.addColour(0.45,Colour(0xff8b9099));
        g.setGradientFill(grad);
        g.fillEllipse(cx-r,cy-r,diameter,diameter);
        // anillo interior oscuro
        g.setColour(Colour(0xff17181b));
        g.fillEllipse(cx-r*0.72f,cy-r*0.72f,diameter*0.72f,diameter*0.72f);
        ColourGradient inner(Colour(0xff4a4d54),cx-r*0.7f,cy-r*0.7f,
                             Colour(0xff101114),cx+r*0.7f,cy+r*0.7f,false);
        g.setGradientFill(inner);
        g.fillEllipse(cx-r*0.66f,cy-r*0.66f,diameter*0.66f,diameter*0.66f);
        // arco de valor rojo
        Path arc;
        arc.addCentredArc(cx,cy,r+1.5f,r+1.5f,0,startAngle,angle,true);
        g.setColour(Colour(0xffe10600));
        g.strokePath(arc,PathStrokeType(2.6f));
        // indicador
        g.setColour(Colours::white);
        g.drawLine(cx+std::sin(angle)*r*0.25f,cy-std::cos(angle)*r*0.25f,
                   cx+std::sin(angle)*r*0.62f,cy-std::cos(angle)*r*0.62f,2.6f);
        // brillo
        g.setColour(Colours::white.withAlpha(0.20f));
        g.fillEllipse(cx-r*0.55f,cy-r*0.8f,diameter*0.5f,diameter*0.28f);
    }
    void drawToggleButton(juce::Graphics& g,juce::ToggleButton& b,
                          bool highlighted,bool down) override {
        using namespace juce;
        auto bounds=b.getLocalBounds().toFloat();
        // interruptor metálico
        auto sw=Rectangle<float>(bounds.getX()+2,bounds.getCentreY()-8,30,16);
        g.setColour(Colours::black.withAlpha(0.5f));
        g.fillRoundedRectangle(sw.translated(1,2),8);
        ColourGradient grad(Colour(0xff565a62),sw.getX(),sw.getY(),
                            Colour(0xff1c1d20),sw.getX(),sw.getBottom(),false);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(sw,8);
        bool on=b.getToggleState();
        float knobX=on?sw.getRight()-14:sw.getX()+2;
        ColourGradient kg(on?Colour(0xffff4a3d):Colour(0xffd7dae0),knobX,sw.getY(),
                          on?Colour(0xff8f0400):Colour(0xff6a6e76),knobX,sw.getBottom(),false);
        g.setGradientFill(kg);
        g.fillEllipse(knobX,sw.getY()+2,12,12);
        if(highlighted||down){g.setColour(Colours::white.withAlpha(0.12f));
            g.fillRoundedRectangle(sw,8);}
        g.setColour(b.findColour(ToggleButton::textColourId));
        g.setFont(13.0f);
        g.drawText(b.getButtonText(),bounds.withTrimmedLeft(38),
                   Justification::centredLeft);
    }
};
