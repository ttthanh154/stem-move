#pragma once
#include "deck.h"
#include "detector.h"
#include <cstdint>

struct Options {
    int seconds=15, count=10, hold=2;
    bool shuffle=false, mirror=true, audio=true, sample=false, phone=false;
    string camera;
    // Deliberately not persisted: the endpoint can contain private LAN information.
    string endpoint;
};
Options readOptions(const fs::path&);
bool writeOptions(const fs::path&,const Options&);
enum class Phase { Align, Countdown, Question, Reveal, End };
enum class Stance { Missing, Partial, Far, Stand, Feet, Ready };

// Normalized display coordinates. Only footLane() validates a selection.
Stance stance(const Detection&);
float footX(const Detection&);
float footY(const Detection&);
int footLane(const Detection&);

struct Quiz {
    Deck order;
    Phase phase=Phase::Align;
    int index=0, points=0, choice=-1, zone=-1;
    float time=0, remaining=0, progress=0, missing=0, delay=0;
    int seconds=15, hold=2;
    bool armed=false, anchored=false;
    float anchor=.5f;
    bool correct() const {return choice==order.at(index).key;}
    const Question& q() const {return order.at(index);}
    void begin(const Deck&,const Options&);
    void next(const Detection&);
    void update(float dt,const Detection& person,bool fresh);
    void cancelHold();
    void rearm(const Detection&);
    static int lane(float x);
private:
    float dwell=0,steady=0,sinceSample=0;
    std::array<float,2> startFeet{};
    int candidate=-1;
    void clearProgress();
    void settle(int);
};
