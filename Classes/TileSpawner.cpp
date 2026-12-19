#include "TileSpawner.h"
#include <utility>

namespace game2048{
    
namespace{
    constexpr int kSpawnValue2 = 2;
    constexpr int kSpawnValue4 = 4;
    constexpr double kProbabilityOfTwo = 0.9;
}

RandomTileSpawner::RandomTileSpawner() : random_number_engine_(std::random_device{}()){}

/***********************************************************
函数名称：RandomTileSpawner::SpawnTile
函数功能：在棋盘所有空格中随机选一格，按 90% 概率放 2、10% 概率放 4
参数说明：cells - 当前棋盘的二维格子数组（引用传递，直接写入新方块）
实现方法：先扫描整个棋盘收集所有值为 0 的空格坐标；没空格就返回 false；
        否则用等概率整数抽签器挑一个空格，再用 90% 概率决定放2还是4
***********************************************************/
bool RandomTileSpawner::SpawnTile(BoardMatrix& cells){
    const std::size_t board_size = cells.size();
    std::vector<std::pair<std::size_t, std::size_t>> empty_cells;
    empty_cells.reserve(board_size * board_size);

    for(std::size_t row = 0; row < board_size; row++){
        for(std::size_t col = 0; col < cells[row].size(); col++){
            if(cells[row][col] == 0){
                empty_cells.emplace_back(row, col);
            }
        }
    }
    if(empty_cells.empty()){
        return false;
    }
    std::uniform_int_distribution<std::size_t> cell_dist(0, empty_cells.size() - 1);
    const std::size_t random_index = cell_dist(random_number_engine_);
    const std::size_t row = empty_cells[random_index].first;
    const std::size_t col = empty_cells[random_index].second;

    std::bernoulli_distribution value_dist(kProbabilityOfTwo);
    cells[row][col] = value_dist(random_number_engine_) ? kSpawnValue2 : kSpawnValue4;
    return true;
}
    
/***********************************************************
函数名称：NoTileSpawner::SpawnTile
函数功能：残局挑战专用生成器，移动后不生成任何新方块
参数说明：cells - 当前棋盘的二维格子数组
实现方法：什么都不做直接返回 false，让玩家全程只利用初始盘面上的方块解谜
***********************************************************/

bool NoTileSpawner::SpawnTile(BoardMatrix&){
    return false;
}

SequenceTileSpawner::SequenceTileSpawner(std::vector<int> spawn_sequence) : spawn_sequence_(std::move(spawn_sequence)), next_index_(0){}

/***********************************************************
函数名称：SequenceTileSpawner::SpawnTile
函数功能：按固定序列在棋盘首个空位确定性放入一个新方块
参数说明：cells - 当前棋盘的二维格子数组（引用传递）
实现方法：如果序列为空直接返回 false；否则从左上角到右下角逐格扫描，
        找到第一个等于0的空格填进 spawn_sequence_[next_index_]，
        然后把下标循环往后挪一位并返回 true
***********************************************************/

bool SequenceTileSpawner::SpawnTile(BoardMatrix& cells){
    if(spawn_sequence_.empty()){
        return false;
    }

    for(std::size_t row = 0; row < cells.size(); ++row){
        for(std::size_t col = 0; col < cells[row].size(); ++col){
            if(cells[row][col] == 0){
                cells[row][col] = spawn_sequence_[next_index_];
                next_index_ = (next_index_ + 1) % spawn_sequence_.size();
                return true;
            }
        }
    }
    return false;
}

/***********************************************************
函数名称：SequenceTileSpawner::Reset
函数功能：重开挑战关卡时把确定性补块序列恢复到开头
参数说明：无
实现方法：把 next_index_ 重新设回 0，保证玩家重玩同一关时按相同操作会得到完全一样的结果
***********************************************************/

void SequenceTileSpawner::Reset(){
    next_index_ = 0;
}

}

