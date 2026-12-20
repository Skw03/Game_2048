#ifndef GAME2048_CLASSES_SAVE_MANAGER_H_
#define GAME2048_CLASSES_SAVE_MANAGER_H_

#include <string>
#include <vector>

#include "GameBoard.h"

namespace game2048{

struct SavedGameState{
    GameBoard::BoardMatrix cells;
    int score = 0;
    bool has_reached_2048 = false;
};

struct LeaderBoardEntry{
    int score = 0;
    int max_tile = 0;
    int board_size = 4;
    std::string timestamp;
};

class SaveManager{
public:
    static const int kMaxLeaderboardCount = 10;

    explicit SaveManager(const std::string& save_path);

    bool HasSavedClassicGame() const;
    bool SaveClassicGame(const GameBoard& board) const;
    bool LoadClassicGame(SavedGameState& out_state) const;
    void ClearSavedClassicGame() const;

    std::vector<LeaderBoardEntry> LoadLeaderboard() const;
    void AddLeaderboardScore(int score, int max_tile, int board_size = 4) const;

    int LoadUnlockedChallengeCount() const;
    void UnlockChallengeCount(int new_count) const;

private:
    std::string GetClassicSavePath() const;
    std::string GetLeaderboardPath() const;
    std::string GetChallengeProgressPath() const;
    static std::string GetCurrentTimestamp();

    std::string save_path_;
};

}

#endif
