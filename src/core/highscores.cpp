#include "highscores.hpp"

#include <algorithm>
#include <ctime>
#include <fstream>
#include <sstream>
#include <utility>

namespace {

// Higher score first; on a tie the higher level, then the older date.
bool ranksHigher(const ScoreEntry& a, const ScoreEntry& b) {
    if (a.score != b.score) return a.score > b.score;
    if (a.level != b.level) return a.level > b.level;
    return a.date < b.date;
}

}  // namespace

HighScoreTable::HighScoreTable(std::string filePath)
    : path(std::move(filePath)) {}

void HighScoreTable::load() {
    list.clear();
    std::ifstream file(path);
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream parts(line);
        ScoreEntry entry;
        if (parts >> entry.score >> entry.level >> entry.date && entry.score >= 0) {
            list.push_back(entry);
        }
    }
    sortAndTrim();
}

bool HighScoreTable::save() const {
    std::ofstream file(path);
    for (const ScoreEntry& entry : list) {
        file << entry.score << ' ' << entry.level << ' ' << entry.date << '\n';
    }
    return static_cast<bool>(file);
}

// ALGORITHM: sorting with std::sort, O(n log n).
void HighScoreTable::sortAndTrim() {
    std::sort(list.begin(), list.end(), ranksHigher);
    if (list.size() > MaxEntries) {
        list.resize(MaxEntries);
    }
}

int HighScoreTable::add(int score, int level, const std::string& date) {
    ScoreEntry entry{score, level, date};

    // The rank is 1 + the number of entries that stay above the new one.
    std::size_t above = 0;
    for (const ScoreEntry& other : list) {
        if (!ranksHigher(entry, other)) above++;
    }

    list.push_back(entry);
    sortAndTrim();
    save();
    return above < MaxEntries ? static_cast<int>(above) + 1 : 0;
}

std::string todayString() {
    std::time_t now = std::time(nullptr);
    char text[16] = "";
    std::strftime(text, sizeof(text), "%Y-%m-%d", std::localtime(&now));
    return text;
}
