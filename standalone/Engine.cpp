#include "Engine.h"
#include <fstream>
#include <algorithm>
#include <filesystem>
#include <nlohmann/json.hpp>
namespace t3k {
using Json=nlohmann::json;
static std::filesystem::path path(const juce::File& f){return std::filesystem::u8path(f.getFullPathName().toStdString());}
static std::unique_ptr<nam::DSP> load(const juce::File& f,double q,bool ir){
    if(f==juce::File{})return {};
    if(!f.existsAsFile())throw std::runtime_error("File does not exist: "+f.getFullPathName().toStdString());
    if(!f.hasFileExtension(ir?"wav":"nam"))throw std::runtime_error("Wrong file type for stage");
    auto m=nam::get_dsp(path(f));
    if(m->NumInputChannels()!=1||m->NumOutputChannels()!=1)throw std::runtime_error("Mono capture/IR required");
    if(!ir) {
        if(auto* slim=dynamic_cast<nam::SlimmableModel*>(m.get()))slim->SetSlimmableSize(q);
        const auto sr=m->GetExpectedSampleRate();
        if(sr>0&&std::abs(sr-rate)>.1)throw std::runtime_error("Capture is not a 48 kHz model");
    }
    m->Reset(rate,quantum);
    return m;
}
Calibration calibrate(const juce::File& amplifier,double q,double adc){
    Calibration r;
    try{
        if(!amplifier.existsAsFile()||!amplifier.hasFileExtension("nam"))throw std::runtime_error("Select amplifier (NAM 2); pedal is ignored");
        std::ifstream f(path(amplifier));Json j;f>>j;
        auto level=[](const Json& x)->double{
            if(!x.is_object()||!x.contains("metadata")||!x["metadata"].is_object())return NAN;
            const auto n=x["metadata"].value("input_level_dbu",Json(nullptr));
            if(!n.is_number())return NAN;
            auto v=n.get<double>();return std::isfinite(v)&&v>=-60&&v<=60?v:NAN;
        };
        auto l=level(j);
        if(j.value("architecture",std::string{})=="SlimmableContainer"){
            auto& subs=j.at("config").at("submodels");
            if(subs.is_array()&&!subs.empty()){
                auto* selected=&subs.back();
                for(auto& sub:subs)if(q<sub.value("max_value",1.0)){selected=&sub;break;}
                if(selected->contains("model")){auto v=level((*selected)["model"]);if(std::isfinite(v))l=v;}
            }
        }
        if(!std::isfinite(l))throw std::runtime_error("Amplifier has no input-level metadata");
        if(!std::isfinite(adc)||adc< -60||adc>30)throw std::runtime_error("Enter a valid ADC reference in dBu");
        r.db=adc-l;r.gain=std::pow(10.,r.db/20.);
        if(r.gain<.000001||r.gain>2)throw std::runtime_error("Gain outside available range");
        r.valid=true;r.message="Amplifier "+juce::String(l,2)+" dBu; correction "+juce::String(r.db,2)+" dB";
    }catch(const std::exception& e){r.message=e.what();}
    return r;
}
Rig::Rig(const RigSpec& s){
    for(int i=0;i<4;++i)stages[i]=load(s.files[i],i<2?s.quality[i]:1.,i>=2);
    juce::dsp::ProcessSpec spec{rate,quantum,1};
    low.prepare(spec);mid.prepare(spec);high.prepare(spec);
    low.coefficients=new juce::dsp::IIR::Coefficients<float>(1,0,0,1,0,0);
    mid.coefficients=new juce::dsp::IIR::Coefficients<float>(1,0,0,1,0,0);
    high.coefficients=new juce::dsp::IIR::Coefficients<float>(1,0,0,1,0,0);
    pre.prepare(spec);post.prepare(spec);
    for(auto* f:{&pre,&post}){f->setAttack(5);f->setRelease(150);}
    chorus.prepare(spec);chorus.setCentreDelay(12);chorus.setFeedback(0);
    reverb.setSampleRate(rate);
}
void Rig::updateEQ(float b,float m,float t){
    using F=juce::dsp::IIR::ArrayCoefficients<float>;
    if(b!=oldBass){*low.coefficients=F::makeLowShelf(rate,120,.707f,juce::Decibels::decibelsToGain(b));oldBass=b;}
    if(m!=oldMid){*mid.coefficients=F::makePeakFilter(rate,750,.707f,juce::Decibels::decibelsToGain(m));oldMid=m;}
    if(t!=oldTreble){*high.coefficients=F::makeHighShelf(rate,3500,.707f,juce::Decibels::decibelsToGain(t));oldTreble=t;}
}
void Rig::run(nam::DSP* m,float* src,float* dst,int n){
    if(m){NAM_SAMPLE* x=src;NAM_SAMPLE* y=dst;m->process(&x,&y,n);}
    else std::copy_n(src,n,dst);
}
static float approach(float x,float target){return x+std::clamp(target-x,-1.f/480,1.f/480);}
void Rig::process(const float* src,float* dst,int n,const Controls& ctl){
    jassert(n<=quantum);
    const float amount=ctl.compressor.load(),ch=ctl.chorus.load(),dl=ctl.delay.load(),rv=ctl.reverb.load();
    const bool postComp=ctl.post.load();
    for(auto* f:{&pre,&post}){f->setThreshold(-12-24*amount);f->setRatio(1+5*amount);}
    updateEQ(ctl.bass.load(),ctl.mid.load(),ctl.treble.load());
    chorus.setRate(ctl.chorusRate.load());chorus.setDepth(ctl.chorusDepth.load());chorus.setMix(.5f*ch);
    juce::Reverb::Parameters rp;rp.roomSize=std::clamp(ctl.decay.load()/5.f,.04f,1.f);rp.wetLevel=rv;rp.dryLevel=1-rv;rp.width=0;reverb.setParameters(rp);
    float gates[quantum];
    for(int i=0;i<n;++i){
        const auto x=std::isfinite(src[i])?src[i]:0.f;
        inputGain+=.0020811647f*(ctl.input.load()-inputGain);
        const auto g=ctl.gate.load();
        const auto db=juce::Decibels::gainToDecibels(std::abs(x),-100.f);
        float target=g<=-81?1.f:juce::Decibels::decibelsToGain(std::min(0.f,(db-g)*2));
        gateGain+=(target>gateGain?.008f:.00006f)*(target-gateGain);gates[i]=g<=-81?1.f:gateGain;
        a[i]=amount>0&&!postComp?pre.processSample(0,x*inputGain):x*inputGain;
    }
    run(stages[0].get(),a.data(),b.data(),n);
    for(int i=0;i<n;++i){pedalMix=approach(pedalMix,ctl.pedal.load()?1.f:0.f);b[i]=a[i]+pedalMix*(b[i]-a[i]);}
    run(stages[1].get(),b.data(),c.data(),n);
    for(int i=0;i<n;++i){ampMix=approach(ampMix,ctl.amp.load()?1.f:0.f);c[i]=b[i]+ampMix*(c[i]-b[i]);}
    run(stages[2].get(),c.data(),a.data(),n);run(stages[3].get(),c.data(),b.data(),n);
    const auto blend=ctl.blend.load();
    for(int i=0;i<n;++i){
        const float wet=stages[2]&&stages[3]?a[i]+blend*(b[i]-a[i]):stages[2]?a[i]:stages[3]?b[i]:c[i];
        cabMix=approach(cabMix,ctl.cab.load()?1.f:0.f);
        d[i]=high.processSample(mid.processSample(low.processSample(c[i]+cabMix*(wet-c[i]))))*gates[i];
        if(amount>0&&postComp)d[i]=post.processSample(0,d[i]);
    }
    // Chorus operates on the mono block; effect state is local to this rig.
    if(ch>0){float* ptr=d.data();juce::dsp::AudioBlock<float> block(&ptr,1,n);juce::dsp::ProcessContextReplacing<float> ctx(block);chorus.process(ctx);}
    const auto lag=static_cast<size_t>(std::clamp(ctl.delayMs.load()*48.f,1.f,48000.f));
    for(int i=0;i<n;++i){const auto echo=delayLine[(delayPos+delayLine.size()-lag)%delayLine.size()];delayLine[delayPos]=d[i]+echo*ctl.feedback.load();delayPos=(delayPos+1)%delayLine.size();d[i]+=dl*echo;}
    if(rv>0)reverb.processMono(d.data(),n);
    for(int i=0;i<n;++i){outputGain+=.0020811647f*(ctl.output.load()-outputGain);const float y=d[i]*outputGain;dst[i]=std::isfinite(y)?std::clamp(y,-1.f,1.f):0.f;}
}
Engine::Engine(){active=new Rig(RigSpec{});}
Engine::~Engine(){delete active;delete pending.exchange(nullptr);delete retired.exchange(nullptr);delete track;delete nextTrack.exchange(nullptr);delete oldTrack.exchange(nullptr);}
void Engine::publish(std::unique_ptr<Rig> p){delete pending.exchange(p.release());}
void Engine::publishTrack(std::unique_ptr<Track> p){playing=false;position=0;duration=p?p->data.getNumSamples()/p->sampleRate:0;delete nextTrack.exchange(p.release());}
void Engine::collect(){delete retired.exchange(nullptr);delete oldTrack.exchange(nullptr);}
void Engine::audioDeviceAboutToStart(juce::AudioIODevice* d){deviceRate=d->getCurrentSampleRate();bufferSize=d->getCurrentBufferSizeSamples();enabled=false;clickPhase=0;clickAge=1000;}
void Engine::audioDeviceStopped(){enabled=false;deviceRate=0;bufferSize=0;}
void Engine::audioDeviceIOCallbackWithContext(const float* const* inputs,int ni,float* const* outputs,int no,int n,const juce::AudioIODeviceCallbackContext&){
    juce::ScopedNoDenormals guard;
    for(int c=0;c<no;++c)if(outputs[c])juce::FloatVectorOperations::clear(outputs[c],n);
    if(!retired.load())if(auto* p=pending.exchange(nullptr)){retired.store(active);active=p;}
    if(!oldTrack.load())if(auto* p=nextTrack.exchange(nullptr)){oldTrack.store(track);track=p;}
    const float* src=nullptr;for(int c=0;c<ni;++c)if(inputs[c]){src=inputs[c];break;}
    const double sr=deviceRate.load();if(sr<=0)return;
    const bool guitar=enabled.load()&&std::abs(sr-rate)<.1, tune=tuning.load();
    float ip=0,op=0;
    for(int offset=0;offset<n;offset+=quantum){
        const int count=std::min(quantum,n-offset);
        for(int i=0;i<count;++i){
            in[i]=src?src[offset+i]:0;
            ip=std::max(ip,std::abs(in[i]));
            if(tune&&guitar){++sampleCounter;if(previous<0&&in[i]>=0&&ip>.001f){const auto interval=sampleCounter-lastCrossing;lastCrossing=sampleCounter;if(interval>sr/1500&&interval<sr/40){const auto hz=float(sr/interval);pitchSmooth=pitchSmooth==0?hz:.8f*pitchSmooth+.2f*hz;pitchHz=pitchSmooth;}}previous=in[i];}
        }
        if(guitar&&!tune)active->process(in.data(),out.data(),count,controls);else std::fill_n(out.data(),count,0.f);
        for(int i=0;i<count;++i){
            float y=out[i];
            if(!tune&&metro.load()){
                if(clickPhase>=1){clickPhase-=1;clickAge=0;beat=(beat+1)%std::max(1,beats.load());}
                clickPhase+=bpm.load()/(60*sr);clickAge+=1/sr;
                if(clickAge<.04)y+=metroVolume.load()*float(std::sin(clickAge*juce::MathConstants<double>::twoPi*(beat==0?1400:950))*std::exp(-clickAge*110));
            }
            float l=y,r=y;
            if(!tune&&playing.load()&&track){
                auto pos=position.load();auto end=loop.load()?loopEnd.load():duration.load();
                if(pos>=end){if(loop.load()&&end>loopStart.load())pos=loopStart.load();else playing=false;}
                const auto k=pos*track->sampleRate;const int j=int(k);
                if(playing.load()&&j>=0&&j+1<track->data.getNumSamples()){
                    const auto frac=float(k-j);auto sample=[&](int c){auto* p=track->data.getReadPointer(c);return (p[j]+frac*(p[j+1]-p[j]))*trackVolume.load();};
                    l+=sample(0);r+=sample(std::min(1,track->data.getNumChannels()-1));position.store(pos+speed.load()/sr);
                }
            }
            l=std::clamp(l,-1.f,1.f);r=std::clamp(r,-1.f,1.f);op=std::max(op,std::max(std::abs(l),std::abs(r)));
            int channel=0;for(int c=0;c<no;++c)if(outputs[c])outputs[c][offset+i]=channel++==0?l:r;
        }
    }
    inputPeak.store(ip);outputPeak.store(op);
}
}
