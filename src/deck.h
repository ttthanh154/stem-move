#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <string>
#include <vector>

using std::string;
namespace fs = std::filesystem;

struct Question {
    string text;
    std::array<string,3> answers{};
    int key = 0;
    bool operator==(const Question&) const = default;
};
using Deck = std::vector<Question>;
constexpr int maxQuestions = 200;

namespace storage {
    string error(const Question&);
    Deck load(const fs::path&);
    void write(const fs::path&, const Deck&);
    string utf8(const fs::path&);
}
