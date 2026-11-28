#pragma once
// Portable audio device boundary. The production Chain and control protocol
// remain in rpi/main.cpp. PortAudio uses native CoreAudio/WASAPI drivers.
#include <portaudio.h>
#include <algorithm>
#include <stdexcept>
#include <string>
#include <iostream>
#include <cerrno>
#include <cstdint>
#include <memory>
namespace desktop_audio {
inline void check(PaError e,const char* what) {
    if(e<0)throw std::runtime_error(std::string(what)+": "+Pa_GetErrorText(e));
}
struct Session {
    Session(){check(Pa_Initialize(),"PortAudio init");}
    ~Session(){Pa_Terminate();}
};
struct Stream {
    PaStream* p=nullptr;
    bool active=false;
    Stream(const std::string& device,unsigned rate,unsigned block,unsigned periods) {
        int in=Pa_GetDefaultInputDevice(),out=Pa_GetDefaultOutputDevice();
        if(device!="default") {
            auto pos=device.find(':');
            if(pos==std::string::npos)throw std::runtime_error("Device must be default or inputIndex:outputIndex");
            in=std::stoi(device.substr(0,pos));out=std::stoi(device.substr(pos+1));
        }
        auto* a=Pa_GetDeviceInfo(in);auto* b=Pa_GetDeviceInfo(out);
        if(!a||!b||a->maxInputChannels<1||b->maxOutputChannels<1)
            throw std::runtime_error("No usable audio input/output; connect an audio interface");
        // Base takes the first input channel and produces stereo output.
        input_channels=std::min(2,a->maxInputChannels);
        output_channels=std::min(2,b->maxOutputChannels);
        PaStreamParameters ip{},op{};
        ip.device=in;ip.channelCount=input_channels;ip.sampleFormat=paInt32;
        op.device=out;op.channelCount=output_channels;op.sampleFormat=paInt32;
        ip.suggestedLatency=op.suggestedLatency=double(block*periods)/rate;
        check(Pa_OpenStream(&p,&ip,&op,rate,block,paNoFlag,nullptr,nullptr),"Open 48 kHz duplex audio");
    }
    int input_channels=2,output_channels=2;
    ~Stream(){if(p){if(active)Pa_AbortStream(p);Pa_CloseStream(p);}}
    void restart(){
        if(active){auto e=Pa_AbortStream(p);if(e!=paStreamIsStopped)check(e,"Abort audio");active=false;}
        check(Pa_StartStream(p),"Start audio");active=true;
    }
    long capture(int32_t* dst,unsigned n){
        auto e=Pa_ReadStream(p,dst,n);
        if(e==paInputOverflowed)return -EPIPE;
        check(e,"Read audio");
        if(input_channels==1)for(unsigned i=n;i-->0;){dst[2*i]=dst[2*i+1]=dst[i];}
        return n;
    }
    long playback(int32_t* src,unsigned n){
        int32_t mono[512];
        if(output_channels==1)for(unsigned i=0;i<n;++i)mono[i]=static_cast<int32_t>((int64_t(src[2*i])+src[2*i+1])/2);
        auto e=Pa_WriteStream(p,output_channels==1?mono:src,n);
        if(e==paOutputUnderflowed)return -EPIPE;
        check(e,"Write audio");return n;
    }
};
inline void list_devices(){
    Session s;
    auto n=Pa_GetDeviceCount();check(n,"Enumerate devices");
    for(int i=0;i<n;++i){auto* d=Pa_GetDeviceInfo(i);auto* api=Pa_GetHostApiInfo(d->hostApi);
        std::cout<<i<<"\t"<<d->maxInputChannels<<"\t"<<d->maxOutputChannels<<"\t"<<api->name<<"\t"<<d->name<<"\n";
    }
}
}
