#include "app.h"
#include <algorithm>
#include <cmath>

namespace { constexpr int rate=32000; }

std::vector<float> App::synth(Sound cue,int lane) {
    std::vector<float> pcm;
    // Rounded mallet attack, a bright partial that settles quickly, and a
    // short release. Pitch bends integrate frequency to avoid phase jumps.
    auto note=[&](float at,float seconds,float hz,float level,float pan=0,float bend=0) {
        int offset=int(at*rate),n=int(seconds*rate);
        if(int(pcm.size())<2*(offset+n))pcm.resize(2*(offset+n));
        float phase=0,decay=1,step=std::exp(-4.3f/n);
        for(int i=0;i<n;i++) {
            float attack=std::min(1.f,i/(.004f*rate));
            float tail=std::min(1.f,(n-1-i)/(.018f*rate));
            float s=std::sin(phase)+decay*(.31f*std::sin(phase*2.004f)+.14f*std::sin(phase*4.01f));
            float v=s*level*decay*attack*tail;
            pcm[2*(offset+i)]+=v*(1-pan);
            pcm[2*(offset+i)+1]+=v*(1+pan);
            phase+=(6.2831853f/rate)*(hz+bend*float(i)/n);
            decay*=step;
        }
    };
    switch(cue) {
        case Sound::Select:
            note(0,.109f,830.61f,.115f,0,117);break;
        case Sound::Count:
            note(0,.32f,440,.186f);
            note(.012f,.16f,880,.082f);break;
        case Sound::Go:
            note(0,.44f,880,.21f,-.14f);
            note(.072f,.54f,1318.51f,.166f,.14f);break;
        case Sound::Zone: {
            constexpr float pitch[]={440,554.37f,659.25f};
            int zone=std::clamp(lane,0,2);
            note(0,.24f,pitch[zone],.152f,(zone-1)*.57f,56);break;
        }
        case Sound::Right:
            note(0,.44f,659.25f,.193f,-.18f);
            note(.093f,.48f,880,.199f,.18f);
            note(.186f,.62f,1108.73f,.19f);
            note(.21f,.45f,1661.22f,.056f,.23f);break;
        case Sound::Wrong:
            note(0,.34f,392,.186f,0,-86);
            note(.152f,.47f,293.66f,.212f,0,-107);break;
        case Sound::Tick:
            note(0,.105f,987.77f,.095f,0,-116);break;
        case Sound::Win:
            note(0,.61f,440,.167f,-.19f);
            note(.105f,.51f,554.37f,.168f,.18f);
            note(.21f,.51f,659.25f,.16f,-.21f);
            note(.36f,.93f,880,.216f);
            note(.367f,.72f,1318.51f,.104f,.32f);
            note(.405f,.66f,1760,.082f,-.32f);break;
    }
    return pcm;
}

void App::sound(Sound cue,int lane) {
    if(!options.audio) {
        if(!testing && audio)SDL_ClearAudioStream(audio);
        return;
    }
    if(testing) {
        if(movieFrame<0)return;
        auto pcm=synth(cue,lane);
        // Match the live stream: a new cue replaces any unfinished tail.
        mix.resize(2*(size_t(movieFrame)*rate/30));
        mix.insert(mix.end(),pcm.begin(),pcm.end());
        return;
    }
    if(!triedAudio) {
        triedAudio=true;
        if(!SDL_InitSubSystem(SDL_INIT_AUDIO))return;
        SDL_AudioSpec spec{SDL_AUDIO_F32,2,rate};
        audio=SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec,nullptr,nullptr);
        if(audio)SDL_ResumeAudioStreamDevice(audio);
    }
    if(!audio)return;
    auto pcm=synth(cue,lane);
    SDL_ClearAudioStream(audio);
    SDL_PutAudioStreamData(audio,pcm.data(),int(pcm.size()*sizeof(float)));
}
