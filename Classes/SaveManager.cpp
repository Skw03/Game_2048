#include "SaveManager.h"

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <sstream>

namespace game2048{

/***********************************************************
函数名称：SaveManager::SaveManager
函数功能：初始化存档管理器并记住存档所在的文件夹路径
参数说明：save_path - 用来存放存档和排行榜文件的本地文件夹路径
实现方法：把路径存进 save_path_；
        如果路径末尾没有斜杠就自动补一个 '/'，方便后面直接拼接文件名
***********************************************************/
SaveManager::SaveManager(const std::string& save_path) : save_path_(save_path){
    if(!save_path_.empty() && save_path_.back() != '/' && save_path_.back() != '\\'){
        save_path_.push_back('/');
    }
}

/***********************************************************
函数名称：SaveManager::GetClassicSavePath
函数功能：拼出经典模式存档文件的完整路径
参数说明：无
实现方法：直接把文件夹路径 save_path_ 和文件名 "classic_save.txt" 拼在一起返回
***********************************************************/

std::string SaveManager::GetClassicSavePath() const{
    return save_path_ + "classic_save.txt";
}

/***********************************************************
函数名称：SaveManager::GetLeaderboardPath
函数功能：拼出本地排行榜文件的完整路径
参数说明：无
实现方法：直接把文件夹路径 save_path_ 和文件名 "leaderboard.txt" 拼在一起返回
***********************************************************/

std::string SaveManager::GetLeaderboardPath() const{
    return save_path_ + "leaderboard.txt";
}

/***********************************************************
函数名称：SaveManager::GetCurrentTimestamp
函数功能：获取当前系统时间并格式化成易读的字符串
参数说明：无
实现方法：调用系统时间函数拿到当前本地时间，按 "年-月-日_时:分" 的格式.
        中间用下划线连接，方便文本读取,转成字符串返回
***********************************************************/

std::string SaveManager::GetCurrentTimestamp(){
    const std::time_t now = std::time(nullptr);
    std::tm local_time{};
    localtime_r(&now, &local_time);
    char buffer[32] = {};
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%d_%H:%M", &local_time);
    return std::string(buffer);
}

bool SaveManager::HasSavedClassicGame() const{
    std::ifstream in(GetClassicSavePath());
    return in.good();
}

/***********************************************************
函数名称：SaveManager::SaveClassicGame
函数功能：把当前未结束的经典模式棋盘和分数保存到本地文件
参数说明：board - 当前正在游玩的棋盘对象
实现方法：如果游戏已经结束就直接跳过；否则打开 classic_save.txt，
        前3行依次写入边长、分数、是否达成 2048，
        后面逐行把棋盘里所有格子的数字按空格隔开写进文件
***********************************************************/

bool SaveManager::SaveClassicGame(const GameBoard& board) const{
    if(board.IsGameOver()){
        return false;
    }

    std::ofstream out(GetClassicSavePath());
    if(!out.is_open()){
        return false;
    }

    const int board_size = board.GetBoardSize();
    const auto& cells = board.GetCells();

    out << board_size << "\n";
    out << board.GetScore() << "\n";
    int reached_2048_flag = 0;
    if(board.HasReached2048()){
        reached_2048_flag = 1;
    }
    out << reached_2048_flag << "\n";

    for(int row = 0; row < board_size; row++){
        for(int col = 0; col < board_size; col++){
            if(col > 0){
                out << " ";
            }
            out << cells[static_cast<std::size_t>(row)][static_cast<std::size_t>(col)];
        }
        out << "\n";
    }
    return out.good();
}

/***********************************************************
函数名称：SaveManager::LoadClassicGame
函数功能：从本地存档文件读取棋盘、分数和 2048 标记
参数说明：out_state - 用来装读出来的存档数据（引用传出）
实现方法：打开classic_save.txt，先按顺序读出边长、分数和 2048 标记并检查边长合法；
        再按边长建好二维数组，逐行读完所有格子数字，全部成功后装进 out_state 返回 true
***********************************************************/

bool SaveManager::LoadClassicGame(SavedGameState& out_state) const{
    std::ifstream in(GetClassicSavePath());
    if(!in.is_open()){
        return false;
    }

    int board_size = 0;
    int score = 0;
    int reached_flag = 0;
    if(!(in >> board_size >> score >> reached_flag)){
        return false;
    }
    if(board_size < GameBoard::kMinBoardSize){
        return false;
    }

    const auto side_length = static_cast<std::size_t>(board_size);
    GameBoard::BoardMatrix cells(side_length, std::vector<int>(side_length, 0));
    for(std::size_t row = 0; row < side_length; row++){
        for(std::size_t col = 0; col < side_length; col++){
            if(!(in >> cells[row][col])){
                return false;
            }
        }
    }

    out_state.cells = std::move(cells);
    out_state.score = score;
    out_state.has_reached_2048 = (reached_flag != 0);
    return true;
}

void SaveManager::ClearSavedClassicGame() const{
    std::remove(GetClassicSavePath().c_str());
}

/***********************************************************
函数名称：SaveManager::LoadLeaderboard
函数功能：从本地文件读取全部历史成绩并按从高到低排好序
参数说明：无
实现方法：打开 leaderboard.txt，循环读取每一行的分数、最大方块和时间放进列表；
        再用 std::sort 按分数从高到低排序,同分时最大方块更大的排前面后返回
***********************************************************/

std::vector<LeaderBoardEntry> SaveManager::LoadLeaderboard() const{
    std::vector<LeaderBoardEntry> entries;
    std::ifstream in(GetLeaderboardPath());
    if(!in.is_open()){
        return entries;
    }

    std::string line;
    while(std::getline(in, line)){
        if(line.empty()){
            continue;
        }
        std::istringstream iss(line);
        LeaderBoardEntry entry;
        int score = 0;
        int max_tile = 0;
        std::string third;
        std::string fourth;
        if(!(iss >> score >> max_tile >> third)){
            continue;
        }
        entry.score = score;
        entry.max_tile = max_tile;
        if(iss >> fourth){
            entry.board_size = std::stoi(third);
            entry.timestamp = fourth;
        }else{
            entry.board_size = 4;
            entry.timestamp = third;
        }
        entries.push_back(entry);
    }

    std::sort(entries.begin(), entries.end(), [](const LeaderBoardEntry& a, const LeaderBoardEntry& b){
            if(a.score != b.score){
                return a.score > b.score;
            }
            return a.max_tile > b.max_tile;
        });
    return entries;
}

/***********************************************************
函数名称：SaveManager::AddLeaderboardScore
函数功能：把一局刚结算的成绩加入排行榜，只保留前 10 名并写回硬盘
参数说明：score - 本局最终得分；max_tile - 本局最大方块数值；
        board_size - 本局棋盘边长（默认 4）
实现方法：先读出已有榜单，把这条带棋盘尺寸和当前时间的新记录加进去并重新从高到低排序；
        如果超过 10 条就截断只留前 10 名，最后按 4 列格式写进 leaderboard.txt
***********************************************************/

void SaveManager::AddLeaderboardScore(int score, int max_tile, int board_size) const{
    std::vector<LeaderBoardEntry> entries = LoadLeaderboard();

    LeaderBoardEntry new_entry;
    new_entry.score = score;
    new_entry.max_tile = max_tile;
    new_entry.board_size = board_size;
    new_entry.timestamp = GetCurrentTimestamp();
    entries.push_back(new_entry);

    std::sort(entries.begin(), entries.end(),
        [](const LeaderBoardEntry& a, const LeaderBoardEntry& b){
            if(a.score != b.score){
                return a.score > b.score;
            }
            return a.max_tile > b.max_tile;
        });

    if(static_cast<int>(entries.size()) > kMaxLeaderboardCount){
        entries.resize(static_cast<std::size_t>(kMaxLeaderboardCount));
    }

    std::ofstream out(GetLeaderboardPath());
    if(!out.is_open()){
        return;
    }
    for(const auto& item : entries){
        out << item.score << " " << item.max_tile << " " << item.board_size << " " << item.timestamp << "\n";
    }
}

/***********************************************************
函数名称：SaveManager::GetChallengeProgressPath
函数功能：拼出挑战关卡解锁进度文件的完整路径
参数说明：无
实现方法：把存档目录 save_path_ 和文件名 "challenge_progress.txt" 拼在一起返回
***********************************************************/

std::string SaveManager::GetChallengeProgressPath() const{
    return save_path_ + "challenge_progress.txt";
}

/***********************************************************
函数名称：SaveManager::LoadUnlockedChallengeCount
函数功能：读取当前已经解锁到第几关
参数说明：无
实现方法：尝试从 challenge_progress.txt 读出一个整数；如果文件不存在或数字小于 1，
        默认返回 1（表示开局默认解锁第 1 关）
***********************************************************/

int SaveManager::LoadUnlockedChallengeCount() const{
    std::ifstream in(GetChallengeProgressPath());
    int unlocked_count = 1;
    if(in.is_open() && (in >> unlocked_count) && unlocked_count >= 1){
        return unlocked_count;
    }

  return 1;
}

/***********************************************************
函数名称：SaveManager::UnlockChallengeCount
函数功能：保存最新的关卡解锁进度（只增不减）
参数说明：new_count - 通关后希望解锁到的关卡总数
实现方法：先读出当前已解锁数量，只有 new_count 比当前值更大时才覆盖写入文件，
        保证重玩旧关卡不会把后面已经解锁的关卡锁回去
***********************************************************/

void SaveManager::UnlockChallengeCount(int new_count) const{
    const int current = LoadUnlockedChallengeCount();
    if(new_count <= current){
        return;
    }
    std::ofstream out(GetChallengeProgressPath());
    
    if(out.is_open()){
        out << new_count << "\n";
    }
}

}
