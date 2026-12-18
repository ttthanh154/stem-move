#include "game.h"
#include "json.hpp"
#include <fstream>
#include <random>
using nlohmann::json;
Options readOptions(const fs::path& path) {
    Options o;
    try {
        if(!fs::is_regular_file(path) || fs::file_size(path)>4096) return o;
        std::ifstream f(path,std::ios::binary);
        auto data=json::parse(f);
        o.seconds=std::clamp(data.value("seconds",15),5,120);
        o.count=std::clamp(data.value("count",10),1,maxQuestions);
        o.hold=std::clamp(data.value("hold",2),1,3);
        o.shuffle=data.value("shuffle",false);
        o.mirror=data.value("mirror",true);
        o.audio=data.value("audio",true);
        o.sample=data.value("sample",false);
        o.camera=data.value("camera",string{});
    } catch(...) { return {}; }
    return o;
}
bool writeOptions(const fs::path& path,const Options& o) {
    try {
        json data={{"seconds",o.seconds},{"hold",o.hold},{"count",o.count},{"shuffle",o.shuffle},
                   {"mirror",o.mirror},{"audio",o.audio},{"sample",o.sample},{"camera",o.camera}};
        std::ofstream f(path,std::ios::binary);
        f<<data.dump(2,' ',false,json::error_handler_t::replace);
        f.close();return bool(f);
    } catch(...) {return false;}
}
void Quiz::begin(const Deck& deck,const Options& o) {
    *this=Quiz{};
    order=deck;
    if(o.shuffle) {
        std::mt19937 rng(std::random_device{}());
        std::shuffle(order.begin(),order.end(),rng);
    }
    if(order.size()>size_t(o.count)) order.resize(o.count);
    seconds=o.seconds;hold=o.hold;remaining=float(seconds);
}
int Quiz::lane(float x,int previous) {
    if(!(x>=0 && x<=1)) return -1;
    int i=std::min(2,int(x*3));
    // Enter a new lane only when clearly past the divider. An established
    // hold can come closer to the line, but never cross it for credit.
    float margin=(i==previous)?.004f:.020f;
    if((i>0 && x<i/3.f+margin) || (i<2 && x>(i+1)/3.f-margin)) return -1;
    return i;
}

int playerLane(const Detection& p,int previous) {
    return p.found()?Quiz::lane(p.x,previous):-1;
}

void Quiz::clearProgress() {
    zone=candidate=-1;
    dwell=progress=delay=0;
}
void Quiz::cancelHold() {
    clearProgress();
    steady=sinceSample=uncertain=missing=0;
    trackedLane=-1;
    holdPaused=armed=anchored=false;
    if(phase==Phase::Countdown) {phase=Phase::Align;time=0;}
}
void Quiz::rearm(const Detection& p) {
    cancelHold();
    trackedLane=playerLane(p);
    if(trackedLane<0) return;
    anchored=true;
    anchor=p.x;
}
void Quiz::next(const Detection& p) {
    phase=Phase::Question;
    remaining=float(seconds);
    choice=-1;time=missing=0;
    rearm(p);
}
void Quiz::settle(int i) {
    if(phase!=Phase::Question) return;
    choice=i;
    if(correct()) points+=100;
    phase=Phase::Reveal;time=0;
    cancelHold();
}
void Quiz::update(float dt,const Detection& person,bool fresh) {
    if(!(dt>0) || phase==Phase::End) return;
    if(phase!=Phase::Countdown || !holdPaused) time+=dt;
    if(phase==Phase::Reveal) {
        if(time>=2.35f) {
            if(index+1==int(order.size())) {phase=Phase::End;time=0;}
            else {++index;next(fresh?person:Detection{});}
        }
        return;
    }
    if(phase==Phase::Question) {
        remaining=std::max(0.f,remaining-dt);
        if(remaining<=0) {settle(-1);return;}
    }
    sinceSample+=dt;
    // A stalled camera must never finish an answer. Do not inspect a
    // display frame twice, even if the render rate exceeds the camera rate.
    if(sinceSample>.42f) cancelHold();
    if(!fresh) return;
    float elapsed=sinceSample;
    sinceSample=0;
    float step=std::min(elapsed,.25f);
    int here=playerLane(person,trackedLane);
    // Once a sample is clearly inside a new lane, a smaller wobble on
    // that same side should not repeatedly restart the confirmation window.
    if(here<0 && phase==Phase::Question && candidate>=0)
        here=playerLane(person,candidate);
    // Bound the grace period even when a noisy signal alternates between
    // a divider, another lane, and a missed detection.
    auto interrupt=[&] {
        holdPaused=true;
        uncertain+=elapsed;
        if(uncertain<.32f) return;
        trackedLane=-1;
        if(phase==Phase::Question) clearProgress();
        else cancelHold();
    };
    if(here<0) {
        // Crossing a divider is normal movement. Only actual loss of the
        // person can discard the starting position and require a new move.
        candidate=-1;
        delay=0;
        missing=person.found()?0:missing+elapsed;
        if(missing>=.45f) cancelHold();
        else interrupt();
        return;
    }
    bool recovering=holdPaused;
    // Do not let alternating good/bad observations perpetually renew the
    // grace period. It ends only with two consecutive reliable samples.
    if(recovering && here==trackedLane) uncertain+=elapsed;
    holdPaused=false;
    missing=0;
    if(!anchored && !(phase==Phase::Question && person.simulated)) {
        rearm(person);
        return;
    }
    if(phase==Phase::Align || phase==Phase::Countdown) {
        if(here!=lane(anchor) || std::abs(person.x-anchor)>.09f) {
            // A lone jump in the detector output is not a new starting position.
            if(candidate!=here) {candidate=here;interrupt();return;}
            rearm(person);
            return;
        }
        candidate=-1;
        if(recovering) return;
        uncertain=0;
        if(phase==Phase::Align) {
            steady+=step;
            if(steady>=.8f) {phase=Phase::Countdown;time=0;}
        } else if(time>=3) next(person);
        return;
    }

    if(!armed) {
        // Keyboard demo is armed explicitly by the selected key or button.
        if(person.simulated) return;
        // A confirmed change of lane is the motion requirement. No fixed
        // stride length, pose landmarks or contact with the floor are needed.
        if(here==lane(anchor)) {
            trackedLane=here;
            uncertain=0;
            clearProgress();
            return;
        }
    }

    if(here!=zone) {
        // Confirm a step before arming OR replacing an established hold.
        // A one-frame jump cannot steal the existing lane or its time.
        if(!person.simulated) {
            if(candidate!=here) {candidate=here;delay=0;}
            else delay+=step;
            if(delay<.095f) {
                if(zone>=0) interrupt();
                return;
            }
        }
        armed=true;
        zone=here;
        dwell=uncertain=0;
    } else if(!recovering) {
        uncertain=0;
        dwell+=step;
    }
    candidate=-1;
    trackedLane=zone;
    progress=std::clamp(dwell/hold,0.f,1.f);
    if(dwell>=hold) settle(zone);
}
