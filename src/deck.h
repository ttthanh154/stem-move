#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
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

// Source indices, never copies of the player's questions. A new cycle
// starts only after all questions in the current one have been shown.
struct DrawHistory {
    std::uint64_t deckId=0;
    int total=0;
    std::vector<int> cycle, previous;
    void record(const std::vector<int>& order,int shown);
};

namespace storage {
    void write(const fs::path&,const DrawHistory&);
    DrawHistory history(const fs::path&,const Deck&);
    string error(const Question&);
    Deck load(const fs::path&);
    void write(const fs::path&, const Deck&);
    string utf8(const fs::path&);
}
