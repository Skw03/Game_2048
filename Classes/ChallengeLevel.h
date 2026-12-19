#ifndef GAME2048_CLASSES_CHALLENGE_LEVEL_H_
#define GAME2048_CLASSES_CHALLENGE_LEVEL_H_

#include <memory>
#include <string>
#include <vector>

#include "GameBoard.h"
#include "TileSpawner.h"

namespace game2048{
    struct ChallengeLevel{

        std::string name;
        std::string description;
        GameBoard::BoardMatrix initial_cells;
        int target_number = 0;
        int max_moves = 0;

        std::vector<int> spawn_sequence;
        std::unique_ptr<TileSpawner> CreateSpawner() const;
    };

    std::vector<ChallengeLevel> GetPresetChallengeLevels();
}

#endif