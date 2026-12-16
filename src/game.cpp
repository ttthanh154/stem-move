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
int Quiz::lane(float x) {
    // Equal thirds with a small neutral strip at each boundary.
    if(!std::isfinite(x) || x<0 || x>1) return -1;
    if(std::abs(3*x-1)<.046f || std::abs(3*x-2)<.046f) return -1;
    return std::min(2,int(x*3));
}

namespace {
struct StanceInfo {
    Stance state=Stance::Missing;
    std::array<float,2> feet{};
    float x=.5f,y=.9f;
    int lane=-1;
};
bool visible(const Joint& j,float threshold=.42f) {
    return j.confidence>=threshold && j.x>.008f && j.x<.992f && j.y>.005f && j.y<.992f;
}
StanceInfo inspect(const Detection& p) {
    StanceInfo out;
    if(!(p.confidence>0)) return out;
    if(p.simulated) {
        out.x=p.x;
        out.feet={p.x,p.x};
        out.lane=Quiz::lane(p.x);
        out.state=out.lane<0?Stance::Feet:Stance::Ready;
        return out;
    }
    out.state=Stance::Partial;
    if(!p.pose || p.confidence<.35f) return out;
    auto& j=p.pose->joints;
    // MediaPipe landmarks refer to the source image. The detection box
    // may be mirrored and smoothed independently, so it never drives input.
    auto screen=[&](float x){return p.mirrored?1-x:x;};
    for(int i:{0,11,12,23,24,25,26,27,28})
        if(!visible(j[i])) return out;
    std::array<float,2> sole;
    for(int i=0;i<2;++i) {
        const auto& ankle=j[27+i];
        const auto& heel=j[29+i];
        const auto& toe=j[31+i];
        bool back=visible(heel,.32f),front=visible(toe,.32f);
        if(!back && !front) return out;
        // Either shoe marker can be obscured by the other in a frontal
        // view. Never invent a foot from a knee or the detector rectangle.
        float shoeX=back && front?(heel.x+toe.x)*.5f:(back?heel:toe).x;
        out.feet[i]=screen((ankle.x+shoeX)*.5f);
        sole[i]=back && front?std::max(heel.y,toe.y):(back?heel:toe).y;
    }
    std::sort(out.feet.begin(),out.feet.end());
    out.x=(out.feet[0]+out.feet[1])*.5f;
    out.y=(sole[0]+sole[1])*.5f;

    // The pose model reports a nose, not a crown. Leave room for the
    // upper head and keep both shoes clear of the frame edge.
    float span=out.y-j[0].y;
    float crown=j[0].y-.09f*span;
    if(crown<.13f || out.y-crown>.82f || std::max(sole[0],sole[1])>.975f) return out;
    if(span<.5f) {out.state=Stance::Far;return out;}
    out.state=Stance::Stand;
    float shoulders=(j[11].y+j[12].y)*.5f;
    float hips=(j[23].y+j[24].y)*.5f;
    float lean=std::abs(j[11].x+j[12].x-j[23].x-j[24].x)*.5f;
    if(shoulders-j[0].y<.045f*span || hips-shoulders<.19f*span ||
       lean>.19f*span || std::abs(sole[0]-sole[1])>.105f*span) return out;

    for(int i=0;i<2;++i) {
        auto hip=j[23+i],knee=j[25+i],ankle=j[27+i];
        float leg=ankle.y-hip.y;
        // Each leg must extend downwards; reject seated, lifted and deeply
        // bent knees without constraining where the player's hands are.
        if(leg<.375f*span || knee.y-hip.y<.13f*span || ankle.y-knee.y<.13f*span ||
           std::abs(knee.x-(hip.x+ankle.x)*.5f)>.24f*leg+.012f ||
           std::abs(ankle.x-hip.x)>.45f*leg+.016f ||
           sole[i]<ankle.y-.015f || sole[i]-ankle.y>.17f*span) return out;
    }
    out.state=Stance::Feet;
    if(std::min(sole[0],sole[1])<.84f || std::max(sole[0],sole[1])>.955f) return out;
    int lane=Quiz::lane(out.x);
    if(lane<0) return out;
    for(int i=0;i<2;++i) {
        if(Quiz::lane(out.feet[i])!=lane || Quiz::lane(screen(j[27+i].x))!=lane ||
           Quiz::lane(screen(j[23+i].x))!=lane) return out;
    }
    out.state=Stance::Ready;
    out.lane=lane;
    return out;
}
}

Stance stance(const Detection& d){return inspect(d).state;}
float footX(const Detection& d){return inspect(d).x;}
float footY(const Detection& d){return inspect(d).y;}
int footLane(const Detection& d){return inspect(d).lane;}

void Quiz::clearProgress() {
    zone=candidate=-1;
    dwell=progress=delay=0;
}
void Quiz::cancelHold() {
    clearProgress();
    steady=sinceSample=0;
    armed=anchored=false;
    if(phase==Phase::Countdown) {phase=Phase::Align;time=0;}
}
void Quiz::rearm(const Detection& p) {
    cancelHold();
    missing=0;
    auto body=inspect(p);
    if(body.state!=Stance::Ready) return;
    anchored=true;
    anchor=body.x;
    startFeet=body.feet;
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
    time+=dt;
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
    auto body=inspect(person);
    bool lost=body.state==Stance::Missing || body.state==Stance::Partial;
    missing=lost?missing+dt:0;
    sinceSample+=dt;
    // Motion blur can hide an ankle for two frames at 15 Hz. Retain only
    // the movement across that gap. Even one bad frame clears the hold.
    // A longer absence or frozen feed requires a new starting stance.
    if(sinceSample>.42f || missing>.17f || body.state==Stance::Far) {
        cancelHold();
        if(body.state!=Stance::Ready) return;
    }
    float step=std::min(sinceSample,.25f);
    if(fresh) sinceSample=0;
    if(body.state!=Stance::Ready) {
        // Crossing a separator breaks the hold, but retains the starting
        // lane so a continuous step out and back is possible.
        if(phase==Phase::Question) clearProgress();
        else cancelHold();
        return;
    }
    if(!fresh) return;
    if(!anchored && !(phase==Phase::Question && person.simulated)) {
        rearm(person);
        return;
    }
    if(phase==Phase::Align || phase==Phase::Countdown) {
        if(body.lane!=lane(anchor) || std::abs(body.x-anchor)>.09f) {
            rearm(person);
            return;
        }
        if(phase==Phase::Align) {
            steady+=step;
            if(steady>=.8f) {phase=Phase::Countdown;time=0;}
        } else if(time>=3) next(person);
        return;
    }

    if(!armed) {
        // Keyboard demo is armed explicitly by the selected key or button.
        if(person.simulated) return;
        float dx=body.x-anchor;
        float sign=dx<0?-1.f:1.f;
        if(body.lane==lane(anchor) || std::abs(dx)<.15f ||
           sign*(body.feet[0]-startFeet[0])<.1f || sign*(body.feet[1]-startFeet[1])<.1f) {
            clearProgress();
            return;
        }
        // Ignore a single stray detection. The next sample must confirm
        // the same destination before the visible dwell timer can start.
        if(candidate!=body.lane) {candidate=body.lane;delay=0;return;}
        delay+=step;
        if(delay<.095f) return;
        armed=true;
    }
    if(zone!=body.lane) {zone=body.lane;dwell=0;}
    else dwell+=step;
    progress=std::clamp(dwell/hold,0.f,1.f);
    if(dwell>=hold) settle(zone);
}
