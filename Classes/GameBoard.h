#ifndef GAME2048_CLASSES_GAME_BOARD_H_
#define GAME2048_CLASSES_GAME_BOARD_H_

#include <random>
#include <vector>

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

private:
    static bool SlideAndMergeLine(std::vector<int>& line, int& gained_score);
    bool AddRandomTile();
    void UpdateWinStatus();

    int board_size_;
    BoardMatrix cells_;
    int score_;
    bool is_game_over_;
    bool has_reached_2048_;
    std::mt19937 random_number_engine_;
};

}

#endif
