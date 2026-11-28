#include "Engine.h"
#include <iostream>
int main(){
    using namespace t3k;
    auto root=juce::File::getSpecialLocation(juce::File::tempDirectory).getNonexistentChildFile("ton3k-test","");
    root.createDirectory();
    auto a=root.getChildFile("pedal.nam"), b=root.getChildFile("amp.nam");
    auto model=[](float gain){return juce::String("{\"version\":\"0.5.4\",\"architecture\":\"Linear\",\"config\":{\"receptive_field\":1,\"bias\":false},\"weights\":[")+juce::String(gain)+ "],\"sample_rate\":48000,\"metadata\":{\"input_level_dbu\":-10}}";};
    a.replaceWithText(model(.5));b.replaceWithText(model(.25));
    int code=0;
    try {
        RigSpec s;s.files[0]=a;s.files[1]=b;Rig rig(s);Controls c;c.output=1;
        float x[64],y[64];std::fill_n(x,64,.5f);
        auto render=[&]{for(int i=0;i<200;++i)rig.process(x,y,64,c);return y[63];};
        auto check=[](float actual,float expected){if(std::abs(actual-expected)>1e-4f)throw std::runtime_error("Signal assertion failed: "+std::to_string(actual)+" vs "+std::to_string(expected));};
        check(render(),.0625f);c.pedal=false;check(render(),.125f);c.pedal=true;check(render(),.0625f);c.amp=false;check(render(),.25f);
        auto result=calibrate(b,1,-10);if(!result.valid||std::abs(result.gain-1)>1e-9)throw std::runtime_error("Calibration mismatch");
        if(calibrate({},1,-10).valid)throw std::runtime_error("Empty amp accepted");
        std::cout<<"Independent pedal and amplifier signal test PASS\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';code=1;}
    root.deleteRecursively();return code;
}
