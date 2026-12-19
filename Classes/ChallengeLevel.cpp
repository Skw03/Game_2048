#include "ChallengeLevel.h"

namespace game2048{

    /***********************************************************
    函数名称：ChallengeLevel::CreateSpawner
    函数功能：根据当前关卡的配置自动创建对应的方块生成器
    参数说明：无
    实现方法：如果 spawn_sequence 为空，就创建并返回 NoTileSpawner（不生成新块）；
            否则创建并返回带该序列的 SequenceTileSpawner（确定性补块）
    ***********************************************************/

    std::unique_ptr<TileSpawner> ChallengeLevel::CreateSpawner() const{
        if(spawn_sequence.empty()){
            return std::make_unique<NoTileSpawner>();
        }
        return std::make_unique<SequenceTileSpawner>(spawn_sequence);
    }

    /***********************************************************
    函数名称：GetPresetChallengeLevels
    函数功能：返回内置的全部预设挑战关卡列表
    参数说明：无
    实现方法：依次构造关卡 1、关卡 2、关卡 3
            的初始盘面、目标数字、步数上限和补块序列，装进 vector 返回
***********************************************************/

    std::vector<ChallengeLevel> GetPresetChallengeLevels(){
        std::vector<ChallengeLevel> levels;

        //Lvl 1: 入门残局（全程不生成新方块，最少三步过关）
        ChallengeLevel level1;
        level1.name = "关卡 1";
        level1.description = "目标 32 | 上限 4 步 | 不生成新方块";
        level1.target_number = 32;
        level1.max_moves = 4;
        level1.initial_cells = {
            {4, 4, 8, 0},
            {0, 0, 0, 0},
            {0, 0, 0, 0},
            {0, 0, 0, 16},
        };
        levels.push_back(level1);

        //Lvl 2: 补块(每步按2，4顺序在首个空位生成并合成64过关)
        ChallengeLevel level2;
        level2.name = "关卡 2";
        level2.description = "目标 64 | 上限 8 步 | 首个空位依次补 2、4";
        level2.target_number = 64;
        level2.max_moves = 8;
        level2.spawn_sequence = {2, 4};
        level2.initial_cells = {
            {2, 0, 4, 8},
            {0, 0, 0, 16},
            {0, 0, 0, 32},
            {0, 0, 0, 0},
        };
        levels.push_back(level2);

        //Lvl 3: 高阶残局（仅用限定步数合成128）
        ChallengeLevel level3;
        level3.name = "关卡 3";
        level3.description = "目标 128 | 上限 5 步 | 不生成新方块";
        level3.target_number = 128;
        level3.max_moves = 5;
        level3.initial_cells = {
            {16, 8, 8, 0},
            {32, 0, 0, 0},
            {0, 64, 0, 0},
            {0, 0, 0, 0},
        };
        levels.push_back(level3);

        return levels;
    }
}