#pragma once

#include <cstddef>
#include <string>
#include <vector>

struct ScoreEntry {
    int score = 0;
    int level = 1;
    std::string date;  // YYYY-MM-DD
};

// The best scores, kept in a small text file next to the game.
class HighScoreTable {
public:
    static constexpr std::size_t MaxEntries = 10;

    explicit HighScoreTable(std::string filePath);

    void load();
    bool save() const;

    // Adds a score, keeps the table sorted and trimmed, saves it.
    // Returns the rank (1 = best) or 0 if the score did not make the table.
    int add(int score, int level, const std::string& date);

    const std::vector<ScoreEntry>& entries() const { return list; }

private:
    void sortAndTrim();

    std::string path;
    std::vector<ScoreEntry> list;
};

// Today's date as YYYY-MM-DD.
std::string todayString();
