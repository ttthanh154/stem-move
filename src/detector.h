#pragma once
#include <array>
#include <filesystem>
#include <memory>
#include <string>

// Positions use normalized, unmirrored source coordinates and may extend
// outside the frame. MediaPipe joint order and a row-major opacity mask.
struct Joint { float x=0,y=0,confidence=0; };
struct Pose {
    std::array<Joint,33> joints{};
    std::array<unsigned char,256*256> mask{};
    float left=0,top=0,width=0,height=0;
};

// Coordinates in the original, non-mirrored image. The box is specified
// by its centre and size. A zero confidence means no reliable detection.
struct Detection {
    float x=.5f, y=.5f, w=0, h=0, confidence=0;
    std::shared_ptr<const Pose> pose{};
    bool mirrored=false, simulated=false;
};

// One instance per inference worker. RGB24 rows must be tightly packed.
class Detector {
public:
    Detector();
    ~Detector();
    bool init(const std::filesystem::path& assets, std::string& error);
    Detection detect(const unsigned char* rgb, int width, int height);
private:
    struct State;
    std::unique_ptr<State> state;
};
