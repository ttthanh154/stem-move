#pragma once
#include "player_lock.h"
#include <array>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>

// A purely visual layer in normalized, unmirrored camera coordinates.
// The crop may extend outside the frame.
struct Silhouette {
    std::array<unsigned char,256*256> mask{};
    float left=0,top=0,width=0,height=0;
};

// The detector returns normalized camera coordinates. App::observe applies
// the screen mirror to x exactly once. The outline never drives the quiz.
struct Detection {
    static constexpr float threshold=.60f;
    float x=.5f, y=.5f, w=0, h=0, confidence=0;
    std::shared_ptr<const Silhouette> silhouette{};
    bool mirrored=false, simulated=false;
    Tracking tracking=Tracking::Idle;
    bool found() const {
        return confidence>=threshold && confidence<=1 && x>=0 && x<=1;
    }
};

// One instance per inference worker. RGB24 rows must be tightly packed.
class Detector {
public:
    Detector();
    ~Detector();
    bool init(const std::filesystem::path& assets, std::string& error);
    Detection detect(const unsigned char* rgb, int width, int height);
    // One continuous camera feed, timestamped at capture in nanoseconds.
    void select(float x=-1,float y=-1);
    Detection track(const unsigned char* rgb, int width, int height, std::uint64_t stamp);
private:
    struct State;
    std::unique_ptr<State> state;
};
