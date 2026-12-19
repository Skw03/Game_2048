#ifndef GAME2048_CLASSES_TILE_SPAWNER_H_
#define GAME2048_CLASSES_TILE_SPAWNER_H_

#include <cstddef>
#include <random>
#include <vector>

namespace game2048{
    
class TileSpawner{
    public:
        using BoardMatrix = std::vector<std::vector<int>>;
        virtual ~TileSpawner() = default;
        virtual bool SpawnTile(BoardMatrix& cells) = 0;
        virtual void Reset(){
        }
};

class RandomTileSpawner : public TileSpawner{
    public:
        RandomTileSpawner();
        bool SpawnTile(BoardMatrix& cells) override;

    private:
        std::mt19937 random_number_engine_;
};

class NoTileSpawner : public TileSpawner{
    public:
        bool SpawnTile(BoardMatrix& cells) override;
};

class SequenceTileSpawner : public TileSpawner{
    public:
        explicit SequenceTileSpawner(std::vector<int> spawn_sequence);
        bool SpawnTile(BoardMatrix& cells) override;
        void Reset() override;

    private:
        std::vector<int> spawn_sequence_;
        std::size_t next_index_ = 0;
};

}

#endif