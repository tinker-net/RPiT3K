#include "Engine.h"
#include <nlohmann/json.hpp>
#include <future>
#include <optional>
#include <vector>

namespace {
using Json=nlohmann::json;
using namespace t3k;
constexpr auto ink=0xffe7e7e9, muted=0xffa6a6ad, yellow=0xfff4ed00;
class Desktop final : public juce::Component, private juce::Timer, private juce::FileBrowserListener {
    Engine engine;
    juce::AudioDeviceManager devices;
    
    juce::TimeSliceThread directoryThread{"File browser"};
    juce::WildcardFileFilter filter{"*.nam;*.wav","*","NAM captures and cabinet IRs"};
    juce::DirectoryContentsList directory{&filter,directoryThread};
    juce::FileTreeComponent tree{directory};
    juce::Component surface;
    juce::TextButton root{"Folder"}, settings{"⚙"}, audio{"Audio OFF"}, tuner{"Tuner"}, practice{"Practice"}, metro{"Metronome"}, calibration{"Calibrate"}, stomp{"ON"}, ampBypass{"Bypass amplifier"}, cabBypass{"Bypass IR"};
    juce::TextButton slots[4];
    juce::TextButton files[4], clear[4];
    juce::ComboBox quality[2];
    juce::Label title,libraryTitle,rigTitle,notice,trackName,positionLabel,tunerLabel;juce::Label stageLabels[4];
    juce::TextButton openTrack{"Open audio"}, play{"Play"}, stop{"Stop"}, loop{"Loop"}, setA{"Set A"}, setB{"Set B"};
    juce::Slider seek,speed,trackLevel,bpm,beats,metroLevel,blend;
    juce::Label speedLabel,trackLevelLabel,seekLabel,bpmLabel,beatsLabel,metroLevelLabel,blendLabel;
    struct Dial {juce::Slider slider;juce::Label label;};
    std::array<Dial,6> knobs;
    std::array<Dial,9> fx;
    juce::ToggleButton compPost{"Post compression"};
    juce::TextButton effectButtons[4];
    juce::LookAndFeel_V4 look;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Component practicePanel;
    juce::File selectedFolder=juce::File::getSpecialLocation(juce::File::userMusicDirectory);
    RigSpec desired, loaded;
    std::future<std::unique_ptr<Rig>> loading;
    std::future<std::unique_ptr<Engine::Track>> trackLoading;
    unsigned generation=0, loadingGeneration=0;
    int activeSlot=0, target=0;
    bool practiceVisible=false, loadingFailed=false, refreshing=false;
    double adc=std::numeric_limits<double>::quiet_NaN();
    std::array<Json,4> presets;
    juce::File stateDirectory=juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("TinkerNet").getChildFile("TON3K-Desktop");
    std::vector<float> waveform;
    std::array<float,4> effectMemory{.35f,.35f,.25f,.25f};
    float peakIn=0,peakOut=0;
    void button(juce::Button& b,juce::Component& parent){parent.addAndMakeVisible(b);b.setColour(juce::TextButton::buttonColourId,juce::Colour(0xff242427));b.setColour(juce::TextButton::buttonOnColourId,juce::Colour(0xff535000));}
    void label(juce::Label& l,const juce::String& s,juce::Component& parent){l.setText(s,juce::dontSendNotification);l.setColour(juce::Label::textColourId,juce::Colour(ink));parent.addAndMakeVisible(l);}
    void linear(juce::Slider& s,juce::Label& l,const juce::String& name,double lo,double hi,double step,double value,juce::Component& parent){
        label(l,name,parent);s.setSliderStyle(juce::Slider::LinearHorizontal);s.setTextBoxStyle(juce::Slider::TextBoxRight,false,66,22);s.setRange(lo,hi,step);s.setValue(value,juce::dontSendNotification);parent.addAndMakeVisible(s);
    }
    void dial(Dial& d,const juce::String& name,std::atomic<float>& value,double min,double max,double step){
        label(d.label,name,surface);d.label.setJustificationType(juce::Justification::centred);
        d.slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);d.slider.setTextBoxStyle(juce::Slider::TextBoxBelow,false,74,24);
        d.slider.setRange(min,max,step);d.slider.setValue(value.load(),juce::dontSendNotification);d.slider.onValueChange=[this,&value,&d]{if(!refreshing)value=float(d.slider.getValue());};surface.addAndMakeVisible(d.slider);
    }
    Json snapshot(){
        auto& c=engine.controls;Json j;
        for(int i=0;i<4;++i)j["files"][std::to_string(i)]=desired.files[i].getFullPathName().toStdString();
        j["quality"]=desired.quality;j["pedal"]=c.pedal.load();j["amp"]=c.amp.load();j["cab"]=c.cab.load();j["post"]=c.post.load();
        j["values"]={c.input.load(),c.output.load(),c.bass.load(),c.mid.load(),c.treble.load(),c.gate.load(),c.compressor.load(),c.chorus.load(),c.delay.load(),c.reverb.load(),c.chorusRate.load(),c.chorusDepth.load(),c.delayMs.load(),c.feedback.load(),c.decay.load(),c.blend.load()};
        return j;
    }
    void restore(const Json& j){
        if(!j.is_object())return;
        try{
            for(int i=0;i<4;++i){auto s=j.at("files").value(std::to_string(i),std::string{});desired.files[i]=s.empty()?juce::File{}:juce::File(juce::String(s));}
            desired.quality=j.value("quality",std::array<double,2>{1,1});
            auto& c=engine.controls;c.pedal=j.value("pedal",true);c.amp=j.value("amp",true);c.cab=j.value("cab",true);c.post=j.value("post",false);
            std::array<std::atomic<float>*,16> v{&c.input,&c.output,&c.bass,&c.mid,&c.treble,&c.gate,&c.compressor,&c.chorus,&c.delay,&c.reverb,&c.chorusRate,&c.chorusDepth,&c.delayMs,&c.feedback,&c.decay,&c.blend};
            const auto& values=j.at("values");for(size_t i=0;i<v.size()&&i<values.size();++i)*v[i]=values[i].get<float>();
        }catch(const std::exception& e){message(e.what());}
    }
    void save(){
        presets[activeSlot]=snapshot();stateDirectory.createDirectory();
        Json j={{"active",activeSlot},{"folder",selectedFolder.getFullPathName().toStdString()},{"presets",presets},{"adc",std::isfinite(adc)?Json(adc):Json(nullptr)}};
        stateDirectory.getChildFile("presets.json").replaceWithText(juce::String(j.dump(2)));
        if(auto xml=devices.createStateXml())xml->writeTo(stateDirectory.getChildFile("audio.xml"));
    }
    void readState(){
        auto f=stateDirectory.getChildFile("presets.json");
        if(!f.existsAsFile())return;
        try{auto j=Json::parse(f.loadFileAsString().toStdString());activeSlot=std::clamp(j.value("active",0),0,3);presets=j.at("presets").get<std::array<Json,4>>();auto p=j.value("folder",std::string{});if(!p.empty()&&juce::File(juce::String(p)).isDirectory())selectedFolder=juce::File(juce::String(p));if(j.contains("adc")&&j["adc"].is_number())adc=j["adc"].get<double>();restore(presets[activeSlot]);}
        catch(const std::exception& e){message("Saved settings: "+juce::String(e.what()));}
    }
    void message(juce::String s){notice.setText(s,juce::dontSendNotification);}
    void requestRig(){++generation;loadingFailed=false;message("Preparing rig…");startLoad();}
    void startLoad(){
        if(loading.valid())return;
        loadingGeneration=generation;auto spec=desired;
        loading=std::async(std::launch::async,[spec]{return std::make_unique<Rig>(spec);});
    }
    void assign(int i,const juce::File& f){
        if(f!=juce::File{}&&!f.hasFileExtension(i<2?"nam":"wav")){message("Select a "+juce::String(i<2?"NAM capture":"WAV impulse response"));return;}
        desired.files[i]=f;if(i==0)engine.controls.pedal=f!=juce::File{};refresh();requestRig();
    }
    void chooseFile(int i){
        auto safe=juce::Component::SafePointer<Desktop>(this);
        chooser=std::make_unique<juce::FileChooser>(i<2?"Open NAM capture":"Open cabinet IR",selectedFolder,i<2?"*.nam":"*.wav");
        chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,[safe,i](const juce::FileChooser& c){if(safe&&c.getResult().existsAsFile())safe->assign(i,c.getResult());});
    }
    void showSettings(){
        auto selector=std::make_unique<juce::AudioDeviceSelectorComponent>(devices,1,1,1,2,false,false,true,false);
        selector->setSize(520,460);
        juce::DialogWindow::LaunchOptions o;o.dialogTitle="Audio settings";o.content.setOwned(selector.release());o.dialogBackgroundColour=juce::Colour(0xff202024);o.escapeKeyTriggersCloseButton=true;o.useNativeTitleBar=true;o.resizable=true;o.componentToCentreAround=this;o.launchAsync();
    }
    void openPracticeTrack(){
        auto safe=juce::Component::SafePointer<Desktop>(this);
        chooser=std::make_unique<juce::FileChooser>("Open backing track",selectedFolder,"*.wav;*.flac;*.mp3;*.aiff;*.aif;*.ogg");
        chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,[safe](const juce::FileChooser& c){
            if(!safe||!c.getResult().existsAsFile()||safe->trackLoading.valid())return;
            auto file=c.getResult();safe->engine.playing=false;safe->trackName.setText(file.getFileName(),juce::dontSendNotification);safe->message("Reading backing track…");
            safe->trackLoading=std::async(std::launch::async,[file]{
                juce::AudioFormatManager fm;fm.registerBasicFormats();std::unique_ptr<juce::AudioFormatReader> r(fm.createReaderFor(file));
                if(!r||r->lengthInSamples<=1||r->lengthInSamples>48000LL*60*20||r->sampleRate<=0)throw std::runtime_error("Unsupported track or track exceeds memory limit");
                auto t=std::make_unique<Engine::Track>();t->sampleRate=r->sampleRate;t->data.setSize(std::min(2,int(r->numChannels)),int(r->lengthInSamples));
                if(!r->read(&t->data,0,t->data.getNumSamples(),0,true,true))throw std::runtime_error("Cannot decode track");return t;
            });
        });
    }
    void showCalibration(){
        auto* window=new juce::AlertWindow("Input calibration","Reference only: amplifier (NAM 2). Enter the full-scale ADC reference at your interface's current gain.",juce::MessageBoxIconType::NoIcon);
        window->addTextEditor("adc",std::isfinite(adc)?juce::String(adc,3):juce::String{},"ADC reference (dBu)");
        window->addButton("Apply reference",1);window->addButton("Cancel",0);
        auto safe=juce::Component::SafePointer<Desktop>(this);
        window->enterModalState(true,juce::ModalCallbackFunction::create([safe,window](int r){
            if(!safe||r!=1)return;
            auto value=window->getTextEditorContents("adc").trim();auto n=value.getDoubleValue();
            if(value.isEmpty()||!value.containsAnyOf("0123456789")||!value.containsOnly("0123456789.+-")){safe->message("Enter a numeric ADC reference");return;}
            auto result=calibrate(safe->desired.files[1],safe->desired.quality[1],n);
            if(result.valid){safe->adc=n;safe->engine.controls.input=float(result.gain);safe->refresh();}
            safe->message(result.message);
        }),true);
    }
    void refresh(){
        refreshing=true;auto& c=engine.controls;
        std::array<std::atomic<float>*,6> v{&c.input,&c.bass,&c.mid,&c.treble,&c.gate,&c.output};for(int i=0;i<6;++i)knobs[i].slider.setValue(v[i]->load(),juce::dontSendNotification);
        std::array<std::atomic<float>*,9> ev{&c.compressor,&c.chorus,&c.delay,&c.reverb,&c.chorusRate,&c.chorusDepth,&c.delayMs,&c.feedback,&c.decay};for(int i=0;i<9;++i)fx[i].slider.setValue(ev[i]->load(),juce::dontSendNotification);
        for(int i=0;i<4;++i){files[i].setButtonText(desired.files[i]==juce::File{}?"None":desired.files[i].getFileNameWithoutExtension());files[i].setTooltip(desired.files[i].getFullPathName());slots[i].setToggleState(i==activeSlot,juce::dontSendNotification);}
        for(int i=0;i<2;++i)quality[i].setSelectedId(desired.quality[i]<1?2:1,juce::dontSendNotification);
        compPost.setToggleState(c.post.load(),juce::dontSendNotification);blend.setValue(c.blend.load(),juce::dontSendNotification);
        title.setText("Preset "+juce::String(activeSlot+1)+" · "+(desired.files[1]==juce::File{}?"No amplifier":desired.files[1].getFileNameWithoutExtension()),juce::dontSendNotification);
        refreshing=false;
    }
    void selectSlot(int i){
        if(i==activeSlot)return;presets[activeSlot]=snapshot();activeSlot=i;restore(presets[i]);refresh();requestRig();
    }
    void selectionChanged() override{}
    void fileClicked(const juce::File&,const juce::MouseEvent&) override{}
    void fileDoubleClicked(const juce::File& f) override{if(f.existsAsFile()){int i=f.hasFileExtension("wav")?(target>=2?target:2):(target<2?target:0);assign(i,f);}}
    void browserRootChanged(const juce::File&) override{}
    void timerCallback() override{
        engine.collect();
        if(loading.valid()&&loading.wait_for(std::chrono::seconds(0))==std::future_status::ready){
            try{auto r=loading.get();if(loadingGeneration==generation){engine.publish(std::move(r));loaded=desired;loadingFailed=false;message("Rig ready");}}
            catch(const std::exception& e){if(loadingGeneration==generation){desired=loaded;loadingFailed=true;refresh();message("Rig rejected: "+juce::String(e.what()));}}
            if(loadingGeneration!=generation)startLoad();
        }
        if(trackLoading.valid()&&trackLoading.wait_for(std::chrono::seconds(0))==std::future_status::ready){
            try{auto t=trackLoading.get();waveform.clear();for(int i=0;i<512;++i){int a=i*t->data.getNumSamples()/512,b=(i+1)*t->data.getNumSamples()/512;waveform.push_back(t->data.getMagnitude(0,a,std::max(0,b-a)));}engine.publishTrack(std::move(t));seek.setRange(0,std::max(.01,engine.duration.load()),.01);engine.loopStart=0;engine.loopEnd=engine.duration.load();message("Backing track ready");}
            catch(const std::exception& e){message(e.what());}
        }
        audio.setButtonText(engine.enabled?"Audio ON":"Audio OFF");audio.setToggleState(engine.enabled,juce::dontSendNotification);
        stomp.setEnabled(desired.files[0]!=juce::File{});const bool on=desired.files[0]!=juce::File{}&&engine.controls.pedal.load();stomp.setButtonText(on?"ON":"OFF");stomp.setToggleState(on,juce::dontSendNotification);
        ampBypass.setToggleState(!engine.controls.amp,juce::dontSendNotification);cabBypass.setToggleState(!engine.controls.cab,juce::dontSendNotification);
        metro.setToggleState(engine.metro,juce::dontSendNotification);tuner.setToggleState(engine.tuning,juce::dontSendNotification);
        play.setButtonText(engine.playing?"Pause":"Play");loop.setToggleState(engine.loop,juce::dontSendNotification);
        if(!seek.isMouseButtonDown())seek.setValue(engine.position.load(),juce::dontSendNotification);
        positionLabel.setText(juce::String(engine.position.load(),1)+" / "+juce::String(engine.duration.load(),1)+" s",juce::dontSendNotification);
        tunerLabel.setText(engine.tuning?juce::String(engine.pitchHz.load(),1)+" Hz":"",juce::dontSendNotification);
        peakIn=engine.inputPeak.exchange(0);peakOut=engine.outputPeak.exchange(0);repaint();
    }
public:
    Desktop(){
        setLookAndFeel(&look);look.setColour(juce::Slider::rotarySliderFillColourId,juce::Colour(yellow));look.setColour(juce::Slider::thumbColourId,juce::Colour(yellow));look.setColour(juce::TreeView::backgroundColourId,juce::Colour(0xff18181a));
        addAndMakeVisible(surface);surface.addAndMakeVisible(tree);directoryThread.startThread();tree.addListener(this);
        for(auto* b:{&root,&settings,&audio,&tuner,&practice,&metro,&calibration,&stomp,&ampBypass,&cabBypass})button(*b,surface);
        label(title,"Preset 1",surface);label(libraryTitle,"LIBRARY",surface);label(rigTitle,"RIG DETAILS",surface);label(notice,"Audio OFF",surface);label(tunerLabel,"",surface);
        auto& c=engine.controls;
        dial(knobs[0],"INPUT",c.input,0,2,.000001);dial(knobs[1],"BASS",c.bass,-20,20,1);dial(knobs[2],"MID",c.mid,-15,15,1);dial(knobs[3],"TREBLE",c.treble,-10,10,1);dial(knobs[4],"GATE",c.gate,-81,-30,1);dial(knobs[5],"OUTPUT",c.output,0,1,.01);
        dial(fx[0],"COMP",c.compressor,0,1,.01);dial(fx[1],"CHORUS",c.chorus,0,1,.01);dial(fx[2],"DELAY",c.delay,0,1,.01);dial(fx[3],"REVERB",c.reverb,0,1,.01);dial(fx[4],"RATE",c.chorusRate,.1,5,.01);dial(fx[5],"DEPTH",c.chorusDepth,0,1,.01);dial(fx[6],"DELAY MS",c.delayMs,20,1000,1);dial(fx[7],"FEEDBACK",c.feedback,0,.85,.01);dial(fx[8],"DECAY",c.decay,.2,5,.01);
        surface.addAndMakeVisible(compPost);compPost.onClick=[this]{engine.controls.post=compPost.getToggleState();};
        const char* effectNames[]={"Comp","Chorus","Delay","Reverb"};
        for(int i=0;i<4;++i){button(effectButtons[i],surface);effectButtons[i].setButtonText(effectNames[i]);effectButtons[i].onClick=[this,i]{auto& s=fx[i].slider;float x=float(s.getValue());if(x>0){effectMemory[i]=x;s.setValue(0);}else s.setValue(effectMemory[i]);effectButtons[i].setToggleState(s.getValue()>0,juce::dontSendNotification);};}
        const char* stageNames[]={"Pedal","Amplifier","Cabinet IR A","Cabinet IR B"};for(int i=0;i<4;++i){label(stageLabels[i],stageNames[i],surface);button(slots[i],surface);slots[i].setButtonText(juce::String(i+1));slots[i].onClick=[this,i]{selectSlot(i);};button(files[i],surface);files[i].onClick=[this,i]{target=i;chooseFile(i);};button(clear[i],surface);clear[i].setButtonText("×");clear[i].onClick=[this,i]{assign(i,{});};}
        for(int i=0;i<2;++i){surface.addAndMakeVisible(quality[i]);quality[i].addItem("Full",1);quality[i].addItem("Lite",2);quality[i].onChange=[this,i]{if(!refreshing){desired.quality[i]=quality[i].getSelectedId()==2?0.:1.;requestRig();}};}
        linear(blend,blendLabel,"IR blend",0,1,.01,.5,surface);blend.onValueChange=[this]{engine.controls.blend=float(blend.getValue());};
        stomp.onClick=[this]{if(desired.files[0]!=juce::File{}){engine.controls.pedal=!engine.controls.pedal.load();stomp.setToggleState(engine.controls.pedal,juce::dontSendNotification);}};
        ampBypass.onClick=[this]{engine.controls.amp=!engine.controls.amp.load();};cabBypass.onClick=[this]{engine.controls.cab=!engine.controls.cab.load();};
        settings.onClick=[this]{showSettings();};audio.onClick=[this]{if(engine.enabled){engine.enabled=false;return;}if(std::abs(engine.deviceRate.load()-rate)>.1){message("Select 48 kHz in Audio settings");showSettings();return;}engine.enabled=true;};tuner.onClick=[this]{engine.tuning=!engine.tuning.load();};
        calibration.onClick=[this]{showCalibration();};metro.onClick=[this]{engine.metro=!engine.metro.load();};practice.onClick=[this]{practiceVisible=!practiceVisible;practice.setToggleState(practiceVisible,juce::dontSendNotification);practicePanel.setVisible(practiceVisible);repaint();};
        root.onClick=[this]{auto safe=juce::Component::SafePointer<Desktop>(this);chooser=std::make_unique<juce::FileChooser>("Browse local folders",selectedFolder);chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectDirectories,[safe](const juce::FileChooser& c){if(safe&&c.getResult().isDirectory()){safe->selectedFolder=c.getResult();safe->directory.setDirectory(safe->selectedFolder,true,true);}});};
        surface.addChildComponent(practicePanel);for(auto* b:{&openTrack,&play,&stop,&loop,&setA,&setB})button(*b,practicePanel);
        label(trackName,"No track selected",practicePanel);label(positionLabel,"0 / 0",practicePanel);
        linear(seek,seekLabel,"Position",0,1,.01,0,practicePanel);seek.onValueChange=[this]{engine.position=seek.getValue();};
        linear(speed,speedLabel,"Speed",.5,1.5,.05,1,practicePanel);speed.onValueChange=[this]{engine.speed=speed.getValue();};
        linear(trackLevel,trackLevelLabel,"Volume",0,1,.01,.5,practicePanel);trackLevel.onValueChange=[this]{engine.trackVolume=float(trackLevel.getValue());};
        linear(bpm,bpmLabel,"BPM",30,300,1,120,practicePanel);bpm.onValueChange=[this]{engine.bpm=float(bpm.getValue());};
        linear(beats,beatsLabel,"Beats",1,12,1,4,practicePanel);beats.onValueChange=[this]{engine.beats=int(beats.getValue());};
        linear(metroLevel,metroLevelLabel,"Click",0,.5,.01,.15,practicePanel);metroLevel.onValueChange=[this]{engine.metroVolume=float(metroLevel.getValue());};
        openTrack.onClick=[this]{openPracticeTrack();};play.onClick=[this]{if(engine.duration>0)engine.playing=!engine.playing.load();};stop.onClick=[this]{engine.playing=false;engine.position=0;};loop.onClick=[this]{engine.loop=!engine.loop.load();};setA.onClick=[this]{engine.loopStart=std::min(engine.position.load(),engine.loopEnd.load());};setB.onClick=[this]{engine.loopEnd=std::max(engine.position.load(),engine.loopStart.load());};
        presets.fill(snapshot());readState();directory.setDirectory(selectedFolder,true,true);refresh();requestRig();
        auto xml=juce::XmlDocument::parse(stateDirectory.getChildFile("audio.xml"));auto err=devices.initialise(1,2,xml.get(),true);devices.addAudioCallback(&engine);
        if(err.isNotEmpty())message(err);else if(!xml){auto setup=devices.getAudioDeviceSetup();setup.sampleRate=48000;setup.bufferSize=128;devices.setAudioDeviceSetup(setup,true);}
        setSize(1280,800);startTimerHz(20);
    }
    ~Desktop() override{stopTimer();engine.enabled=false;devices.removeAudioCallback(&engine);save();tree.removeListener(this);directoryThread.stopThread(3000);setLookAndFeel(nullptr);}
    void paint(juce::Graphics& g) override{
        g.fillAll(juce::Colour(0xff101012));
        auto scale=std::min(getWidth()/1280.f,getHeight()/800.f);g.addTransform(juce::AffineTransform::scale(scale).translated((getWidth()-1280*scale)/2,(getHeight()-800*scale)/2));
        g.setColour(juce::Colour(yellow));g.setFont(juce::Font(32.f,juce::Font::bold|juce::Font::italic));g.drawText("Ton3K",20,10,160,38,juce::Justification::centredLeft);
        g.setColour(juce::Colour(0xff343438));g.drawVerticalLine(270,76,624);g.drawVerticalLine(965,76,624);
        if(!practiceVisible){
            g.setColour(juce::Colour(0xff262528));g.fillRoundedRectangle(350,165,540,240,12);
            g.setColour(juce::Colour(0xffb0a38b));g.drawRoundedRectangle(350,165,540,240,12,3);
            g.setColour(juce::Colour(0xff171719));g.fillRoundedRectangle(367,182,506,75,4);
            g.setColour(juce::Colour(ink));g.setFont(19.f);g.drawFittedText(desired.files[1]==juce::File{}?"AMPLIFIER":desired.files[1].getFileNameWithoutExtension(),382,195,475,45,juce::Justification::centred,2);
            g.setColour(juce::Colour(0xff44423d));g.fillRect(367,265,506,125);
            for(int i=0;i<10;++i){g.setColour(juce::Colour(0xff181819));g.fillEllipse(390.f+i*48,235,18,18);}
        }else if(!waveform.empty()){
            g.setColour(juce::Colour(0xff303034));g.fillRect(320,175,590,100);g.setColour(juce::Colour(yellow));for(int i=0;i<int(waveform.size());++i){float x=320+590.f*i/waveform.size(),h=45*waveform[i];g.drawVerticalLine(int(x),225-h,225+h);}
        }
        for(int i=0;i<2;++i){float x=i?920:290;g.setColour(juce::Colour(0xff29292d));g.fillRect(x,440,12,150);g.setColour(juce::Colour(yellow));float p=std::clamp(i?peakOut:peakIn,0.f,1.f);g.fillRect(x,590-150*p,12,150*p);}
    }
    void resized() override{
        const auto scale=std::min(getWidth()/1280.f,getHeight()/800.f);
        surface.setBounds(0,0,1280,800);surface.setTransform(juce::AffineTransform::scale(scale).translated((getWidth()-1280*scale)/2,(getHeight()-800*scale)/2));
        title.setBounds(174,15,385,35);
        for(int i=0;i<4;++i)effectButtons[i].setBounds(565+i*58,15,56,34);
        practice.setBounds(805,15,65,34);metro.setBounds(872,15,88,34);tuner.setBounds(962,15,56,34);audio.setBounds(1020,15,90,34);calibration.setBounds(1112,15,90,34);settings.setBounds(1204,15,50,34);
        libraryTitle.setBounds(18,76,160,28);root.setBounds(18,112,230,32);tree.setBounds(18,152,235,462);
        rigTitle.setBounds(980,76,240,28);
        const int ys[]={128,203,278,353};for(int i=0;i<4;++i){stageLabels[i].setBounds(980,ys[i]-5,95,25);files[i].setBounds(980,ys[i]+24,i<2?178:235,40);clear[i].setBounds(1234,ys[i]+24,28,40);if(i<2)quality[i].setBounds(1161,ys[i]+24,70,40);}
        stomp.setBounds(1070,120,52,25);ampBypass.setBounds(980,490,282,35);cabBypass.setBounds(980,530,282,35);blendLabel.setBounds(980,430,100,22);blend.setBounds(980,454,282,28);
        for(int i=0;i<4;++i)slots[i].setBounds(19+i*59,622,54,30);
        for(int i=0;i<6;++i){knobs[i].label.setBounds(310+i*100,445,96,22);knobs[i].slider.setBounds(315+i*100,470,86,113);}
        for(int i=0;i<9;++i){fx[i].label.setBounds(20+i*105,663,99,20);fx[i].slider.setBounds(25+i*105,682,88,88);}
        compPost.setBounds(980,700,260,28);notice.setBounds(18,770,1240,24);tunerLabel.setBounds(470,410,270,30);
        practicePanel.setBounds(300,80,645,350);trackName.setBounds(20,6,600,30);openTrack.setBounds(20,42,120,32);play.setBounds(145,42,70,32);stop.setBounds(220,42,70,32);loop.setBounds(295,42,70,32);setA.setBounds(370,42,65,32);setB.setBounds(440,42,65,32);
        seekLabel.setBounds(20,199,65,23);seek.setBounds(90,199,440,25);positionLabel.setBounds(535,199,105,25);speedLabel.setBounds(20,232,60,24);speed.setBounds(85,232,200,25);trackLevelLabel.setBounds(295,232,65,25);trackLevel.setBounds(365,232,245,25);
        bpmLabel.setBounds(20,270,55,25);bpm.setBounds(75,270,165,25);beatsLabel.setBounds(245,270,55,25);beats.setBounds(300,270,140,25);metroLevelLabel.setBounds(445,270,50,25);metroLevel.setBounds(495,270,145,25);
    }
};
class Window final:public juce::DocumentWindow {
public:
    Window():DocumentWindow("TON3K Standalone",juce::Colour(0xff101012),allButtons){
        setUsingNativeTitleBar(true);setContentOwned(new Desktop(),true);setResizable(true,true);setResizeLimits(960,600,2560,1600);centreWithSize(1280,800);setVisible(true);
    }
    void closeButtonPressed() override{juce::JUCEApplicationBase::quit();}
};
class App final:public juce::JUCEApplication {
    std::unique_ptr<Window> window;
public:
    const juce::String getApplicationName() override{return "TON3K Standalone";}
    const juce::String getApplicationVersion() override{return "1.0.0-development";}
    bool moreThanOneInstanceAllowed() override{return false;}
    void initialise(const juce::String&) override{if(juce::RuntimePermissions::isRequired(juce::RuntimePermissions::recordAudio)&&!juce::RuntimePermissions::isGranted(juce::RuntimePermissions::recordAudio)){juce::RuntimePermissions::request(juce::RuntimePermissions::recordAudio,[this](bool){window=std::make_unique<Window>();});}else window=std::make_unique<Window>();}
    void shutdown() override{window.reset();}
};
}
START_JUCE_APPLICATION(App)
