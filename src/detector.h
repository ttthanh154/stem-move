#pragma once
#include <filesystem>
#include <memory>
#include <string>

// Coordinates in the original, non-mirrored image. The box is specified
// by its centre and size. A zero confidence means no reliable detection.
struct Detection {
    float x=.5f, y=.5f, w=0, h=0, confidence=0;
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
