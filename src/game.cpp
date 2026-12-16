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
void Quiz::cancelHold() {
    zone=-1;progress=dwell=steady=sinceSample=0;
}
void Quiz::next(const Detection& p) {
    phase=Phase::Question;
    remaining=float(seconds);
    choice=-1;time=missing=0;
    cancelHold();
    // An unchanged pose must never answer the following question.
    anchored=p.confidence>0;
    anchor=p.x;armed=!anchored;
    delay=0;
}
void Quiz::settle(int i) {
    if(phase!=Phase::Question) return;
    choice=i;
    if(correct()) points+=100;
    phase=Phase::Reveal;time=0;
    cancelHold();
}
void Quiz::update(float dt,const Detection& person,bool fresh) {
    if(dt<=0 || phase==Phase::End) return;
    time+=dt;
    bool seen=person.confidence>0;
    int laneNow=seen?lane(person.x):-1;
    if(phase==Phase::Reveal) {
        if(time>=2.35f) {
            if(index+1==int(order.size())) {phase=Phase::End;time=0;}
            else {++index;next(person);}
        }
        return;
    }
    missing=seen?0:missing+dt;
    if(phase==Phase::Align) {
        if(!seen || !fresh) { if(!seen) steady=0; }
        else if(steady==0) steady=.001f;
        if(steady>0 && seen) steady+=std::min(.1f,dt);
        if(steady>=.8f) {phase=Phase::Countdown;time=0;}
        return;
    }
    if(phase==Phase::Countdown) {
        if(missing>.32f) {phase=Phase::Align;time=0;steady=0;}
        else if(time>=3 && seen && fresh) next(person);
        return;
    }
    remaining=std::max(0.f,remaining-dt);
    if(remaining<=0) {settle(-1);return;}
    // A timer may run on display frames. Dwell can only advance with new
    // observations, so a frozen stream or a blocked UI cannot make a choice.
    sinceSample+=dt;
    if(!seen || sinceSample>.46f || laneNow<0) {
        cancelHold();
        delay=0;
        if(missing>.55f) armed=true;
        return;
    }
    if(!fresh) return;
    float step=std::min(sinceSample,.25f);
    sinceSample=0;
    if(!armed) {
        if(laneNow!=lane(anchor) || std::abs(person.x-anchor)>=.055f) delay+=step;
        else delay=0;
        if(delay<.105f) return;
        armed=true;
    }
    if(zone!=laneNow) {zone=laneNow;dwell=0;}
    else dwell+=step;
    progress=std::clamp(dwell/hold,0.f,1.f);
    if(dwell>=hold) settle(zone);
}
