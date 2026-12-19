#include "GameBoard.h"

#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <utility>

namespace game2048{

    namespace{
        constexpr int kStartTiles = 2;
    }

    /***********************************************************
    函数名称：GameBoard::GameBoard
    函数功能：创建 2048 棋盘并做好开局准备
    参数说明：size - 棋盘边长（不传时默认是 4，也就是 4×4）
    实现方法：先把边长、分数、游戏状态设成初始值，准备好随机数引擎然后直接
             调用 Reset(size) 把棋盘清空并放上2个开局方块
    ***********************************************************/

    GameBoard::GameBoard(int size) : board_size_(size), score_(0), is_game_over_(false), has_reached_2048_(false){Reset(size);}

    /***********************************************************
    函数名称：GameBoard::Reset (无参)
    函数功能：按当前模式重新开始本局（经典模式重开随机盘，挑战模式还原初始固定盘）
    参数说明：无
    实现方法：如果是挑战模式，就把棋盘还原成 challenge_initial_cells_、清零分数和步数、
            重置生成器状态并重新判定胜负后直接返回；否则调用带参 Reset(board_size_) 重开经典模式
    ***********************************************************/

    void GameBoard::Reset(){
        if(is_challenge_mode_){
            cells_ = challenge_initial_cells_;
            board_size_ = static_cast<int>(cells_.size());
            score_ = 0;
            move_count_ = 0;
            has_reached_2048_ = false;
            if(tile_spawner_){
                tile_spawner_->Reset();
            }
            is_challenge_won_ = (GetMaxTile() >= target_number_);
            is_challenge_failed_ = (!is_challenge_won_ && !CanMove());
            is_game_over_ = (is_challenge_won_ || is_challenge_failed_);
			return;
        }
        Reset(board_size_);
    }

    /***********************************************************
    函数名称：GameBoard::Reset (带参)
    函数功能：按新的边长重新摆好一副空棋盘，清空分数并生成开局方块
    参数说明：size - 新的棋盘边长（必须至少是 2，太小就报错）
    实现方法：先检查边长合不合法；接着把棋盘重新画成size×size的全0空表格，
             分数清零、输赢标记全部归位；然后连续两次随机放上方块；最后
             检查一下是不是刚开局就动不了了
    ***********************************************************/

    void GameBoard::Reset(int size){
        if(size < kMinBoardSize){
            throw std::invalid_argument("棋盘边长至少为2.");
        }
        is_challenge_mode_ = false;
        is_challenge_won_ = false;
        is_challenge_failed_ = false;
        move_count_ = 0;
        max_moves_ = 0;
        target_number_ = kWinNumber;
        tile_spawner_ = std::make_unique<RandomTileSpawner>();

        board_size_ = size;
        //先做一行全是0的格子，再按棋盘边长复制出同样多的行，
        //用这些新行替换原来的棋盘。0表示这个格子是空的。
        const auto side_length = static_cast<std::size_t>(board_size_);
        const std::vector<int> empty_row(side_length, 0);
        cells_.assign(side_length, empty_row);

        score_ = 0;
        is_game_over_ = false;
        has_reached_2048_ = false;

        for(int i = 0; i < kStartTiles; i++){
            tile_spawner_->SpawnTile(cells_);
        }
        is_game_over_ = !CanMove();
    }

    /***********************************************************
    函数名称：GameBoard::Move
    函数功能：沿指定方向滑动并合并方块，同时兼容经典模式和挑战模式的结算逻辑
    参数说明：direction - 玩家按的方向（上、下、左、右）
    实现方法：先用统一向左合并算法处理四个方向；没动就直接返回 false；
            有效移动后累加分数与步数：挑战模式下优先判断是否达到目标数字（通关），
            未达标则调用多态生成器补块，再检查步数耗尽或死局（失败）；
            经典模式下检查 2048 达标、随机补块并更新死局状态
    ***********************************************************/

    bool GameBoard::Move(Direction direction){
        if(is_game_over_){
            return false;
        }

        const std::size_t n = static_cast<std::size_t>(board_size_);
        bool moved = false;
        int gained_score = 0;
        std::vector<int> line(n, 0);

        for(std::size_t i = 0; i < n; ++i){
            switch(direction){
                case Direction::kLeft:
                    line = cells_[i];
                    if(SlideAndMergeLine(line, gained_score)){
                        cells_[i] = line;
                        moved = true;
                    }
                    break;

                case Direction::kRight:
                    line = cells_[i];
                    std::reverse(line.begin(), line.end());
                    if(SlideAndMergeLine(line, gained_score)){
                        std::reverse(line.begin(), line.end());
                        cells_[i] = line;
                        moved = true;
                    }
                    break;

                case Direction::kUp:
                    for(std::size_t r = 0; r < n; ++r){
                        line[r] = cells_[r][i];
                    }
                    if(SlideAndMergeLine(line, gained_score)){
                        for(std::size_t r = 0; r < n; ++r){
                            cells_[r][i] = line[r];
                        }
                        moved = true;
                    }
                    break;

                case Direction::kDown:
                    for(std::size_t r = 0; r < n; ++r){
                        line[r] = cells_[n - 1 - r][i];
                    }
                    if(SlideAndMergeLine(line, gained_score)){
                        for(std::size_t r = 0; r < n; ++r){
                            cells_[n - 1 - r][i] = line[r];
                        }
                        moved = true;
                    }
                    break;
            }
        }

        if(!moved){
            return false;
        }

        score_ += gained_score;
		move_count_++;

		if(is_challenge_mode_){
			if(GetMaxTile() >= target_number_){
				is_challenge_won_ = true;
				is_game_over_ = true;
				return true;
			}
			if(tile_spawner_){
				tile_spawner_->SpawnTile(cells_);
			}
			if(GetMaxTile() >= target_number_){
				is_challenge_won_ = true;
				is_game_over_ = true;
				return true;
			}
			if(move_count_ >= max_moves_ || !CanMove()){
				is_challenge_failed_ = true;
				is_game_over_ = true;
			}
			return true;
		}
		UpdateWinStatus();
		if(tile_spawner_){
			tile_spawner_->SpawnTile(cells_);
		}
		is_game_over_ = !CanMove();
		return true;
    }

    /***********************************************************
    函数名称：GameBoard::CanMove
    函数功能：检查现在棋盘还能不能继续走
    参数说明：无
    实现方法：从左上角到右下角一格一格扫过去，只要看见有空格（0），或者某个
             格子跟它右边、下边的数字一模一样，就说明还能动，立刻返回 true。
             全都扫完都没找到，那就是彻底死局，返回 false
    ***********************************************************/

    bool GameBoard::CanMove() const{
        const std::size_t n = static_cast<std::size_t>(board_size_);
        for(std::size_t r = 0; r < n; r++){
            for(std::size_t c = 0; c < n; c++){
                const int value = cells_[r][c];
                if(value == 0){
                    return true;
                }
                if(r + 1 < n && value == cells_[r + 1][c]){
                    return true;
                }
                if(c + 1 < n && value == cells_[r][c + 1]){
                    return true;
                }
            }
        }
        return false;
    }

    /***********************************************************
    函数名称：GameBoard::SlideAndMergeLine
    函数功能：把一行或一列数字全往最左边挤、合并相邻相同的数，并算出这行得了多少分
    参数说明：line - 要处理的那一行/列数字
             gained_score - 用来累加这一步赚到的总分
    实现方法：1. 把所有的0扔掉，剩下的数字排成一队
             2. 从左往右两两对比，一样的就合体翻倍、加分，并且直接跳过已经
                合掉的下一格（防止同一个方块一步里连合两次）
             3. 右边补0凑回原来的长度，和原来的对比一下，变了就覆盖回去并
                返回 true，没变就返回 false。
    ***********************************************************/

    bool GameBoard::SlideAndMergeLine(std::vector<int>& line, int& gained_score){
        //把所有的0扔掉
        std::vector<int> compacted;
        compacted.reserve(line.size());
        //从头到尾读line，把遇到的非零数字都放进compacted数组里
        for(int value : line){
            if(value != 0){
                compacted.push_back(value);
            }
        }

        //从左往右比较，相同就合并加分
        std::vector<int> merged;
        merged.reserve(line.size());
        for(std::size_t i = 0; i < compacted.size();){
            if(i + 1 < compacted.size() && compacted[i] == compacted[i + 1]){
                const int merged_value = compacted[i] * 2;
                merged.push_back(merged_value);
                gained_score += merged_value;
                i += 2;
            }else{
                merged.push_back(compacted[i]);
                ++i;
            }
        }
        //右边补0，比较前后有没有变化
        merged.resize(line.size(), 0);

        if(merged == line){
            return false;
        }
        line = std::move(merged);
        return true;
    }

    /***********************************************************
    函数名称：GameBoard::StartChallenge
    函数功能：启动一局固定棋盘挑战模式
    参数说明：initial_cells - 固定初始盘面；target_number - 目标数字；
            max_moves - 有效步数上限；spawner - 本关使用的方块生成策略
    实现方法：先校验初始盘面是不是合法正方形且目标值、步数上限大于0；
            接着打开挑战模式开关，保存初始盘面、目标值、步数上限和生成策略（为空时默认不补块），
            最后调用 Reset() 完成开局摆盘
    ***********************************************************/

    void GameBoard::StartChallenge(const BoardMatrix& initial_cells, int target_number, int max_moves, std::unique_ptr<TileSpawner> spawner){
        const int size = static_cast<int>(initial_cells.size());
        if(size < kMinBoardSize){
            throw std::invalid_argument("挑战棋盘边长至少为 2。");
        }
        for(const auto& row : initial_cells){
            if(static_cast<int>(row.size()) != size){
                throw std::invalid_argument("挑战棋盘必须为正方形。");
            }
        }
        if(target_number <= 0 || max_moves <= 0){
            throw std::invalid_argument("目标数字和步数上限必须大于 0。");
        }

        is_challenge_mode_ = true;
        challenge_initial_cells_ = initial_cells;
        target_number_ = target_number;
        max_moves_ = max_moves;
        if(spawner){
            tile_spawner_ = std::move(spawner);
        }else{
            tile_spawner_ = std::make_unique<NoTileSpawner>();
        }
        Reset();
    }

    /***********************************************************
    函数名称：GameBoard::UpdateWinStatus
    函数功能：看看棋盘里是不是已经合出 2048 了
    参数说明：无
    实现方法：如果之前已经提示过达成2048，就直接跳过
             否则把棋盘每个格子扫一遍，只要发现有大于等于2048的数字，
             就把达标标记改成 true 然后结束检查
    ***********************************************************/

    void GameBoard::UpdateWinStatus(){
        if(has_reached_2048_){
            return;
        }
        for(const auto& row : cells_){
            for(int value : row){
                if(value >= kWinNumber){
                    has_reached_2048_ = true;
                    return;
                }
            }
        }
    }

    /***********************************************************
    函数名称：GameBoard::LoadState
    函数功能：从存档数据直接恢复棋盘格子、分数和游戏状态
    参数说明：cells - 存档里的二维棋盘数字；
             score - 存档里的分数；
             has_reached_2048 - 存档里是否已合成过 2048
    实现方法：先检查存档棋盘是不是合法的正方形且边长至少为 2（不合法就抛异常）；
             然后把边长、棋盘数字、分数和 2048 标记直接覆盖进当前棋盘，
             最后重新检查一遍是否达标以及是否死局
    ***********************************************************/

    void GameBoard::LoadState(const BoardMatrix& cells, int score, bool has_reached_2048){
        const int size = static_cast<int>(cells.size());
        if(size < kMinBoardSize){
            throw std::invalid_argument("存档棋盘尺寸无效。");
        }
        for(const auto& row : cells){
            if(static_cast<int>(row.size()) != size){
                throw std::invalid_argument("存档棋盘数据格式错误。");
            }
        }

        board_size_ = size;
        cells_ = cells;
        score_ = score;
        has_reached_2048_ = has_reached_2048;
        UpdateWinStatus();
        is_game_over_ = !CanMove();
		
		is_challenge_mode_ = false;
  		is_challenge_won_ = false;
  		is_challenge_failed_ = false;
  		move_count_ = 0;
  		max_moves_ = 0;
  		target_number_ = kWinNumber;
  		tile_spawner_ = std::make_unique<RandomTileSpawner>();
    }

    /***********************************************************
    函数名称：GameBoard::GetMaxTile
    函数功能：找出当前棋盘上数值最大的方块
    参数说明：无
    实现方法：把棋盘里每个格子挨个扫一遍，不断更新遇到的最大值并返回，
             供排行榜记录本局最高合成方块
    ***********************************************************/

    int GameBoard::GetMaxTile() const{
        int max_value = 0;
        for(const auto& row : cells_){
            for(int value : row){
                if(value > max_value){
                    max_value = value;
                }
            }
        }
        return max_value;
    }

}
