#ifndef GAME2048_CLASSES_GAME_BOARD_H_
#define GAME2048_CLASSES_GAME_BOARD_H_

#include <memory>
#include <vector>
#include "TileSpawner.h"

namespace game2048{
  enum class Direction{
    kUp,
    kDown,
    kLeft,
    kRight,
};

class GameBoard{
public:
    using BoardMatrix = std::vector<std::vector<int>>;

    static constexpr int kDefaultBoardSize = 4;
    static constexpr int kMinBoardSize = 2;
    static constexpr int kWinNumber = 2048;

    explicit GameBoard(int size = kDefaultBoardSize);

    void Reset();
    void Reset(int size);
    bool Move(Direction direction);
    bool CanMove() const;
    int GetBoardSize() const{return board_size_;}
    const BoardMatrix& GetCells() const{return cells_;}
    int GetScore() const{return score_;}
    bool IsGameOver() const{return is_game_over_;}
    bool HasReached2048() const{return has_reached_2048_;}
    void LoadState(const BoardMatrix& cells, int score, bool has_reached_2048);
    int GetMaxTile() const;

    void StartChallenge(const BoardMatrix& initial_cells, int target_number, int max_moves, std::unique_ptr<TileSpawner> spawner);
    bool IsChallengeMode() const{return is_challenge_mode_;}
    bool IsChallengeWon() const{return is_challenge_won_;}
    bool IsChallengeFailed() const{return is_challenge_failed_;}
    int GetMoveCount() const{return move_count_;}
    int GetMaxMoves()const {return max_moves_;}
    int GetRemainingMoves() const{return max_moves_ - move_count_;}
    int GetTargetNumber() const{return target_number_;}

private:
    static bool SlideAndMergeLine(std::vector<int>& line, int& gained_score);
    
    void UpdateWinStatus();

    int board_size_;
    BoardMatrix cells_;
    int score_;
    bool is_game_over_;
    bool has_reached_2048_;
    std::unique_ptr<TileSpawner> tile_spawner_;
    bool is_challenge_mode_ = false;

    bool is_challenge_won_ = false;
    bool is_challenge_failed_ = false;
    int move_count_ = 0;
    int max_moves_ = 0;
    int target_number_ = kWinNumber;
    BoardMatrix challenge_initial_cells_;
};

}

#endif
