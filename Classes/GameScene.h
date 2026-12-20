#ifndef GAME2048_CLASSES_GAME_SCENE_H_
#define GAME2048_CLASSES_GAME_SCENE_H_

#include <functional>
#include <vector>
#include <string>
#include "GameBoard.h"
#include "cocos2d.h"

class GameScene : public cocos2d::Scene{
public:
    static cocos2d::Scene* createScene(bool load_saved = false, int board_size = game2048::GameBoard::kDefaultBoardSize);
    static cocos2d::Scene* createChallengeScene(int level);
    bool init() override;
    CREATE_FUNC(GameScene);

private:
    void InitUI();
    void SetupKeyboard();
    void RefreshUI();
    void HandleMove(game2048::Direction direction);
    void RestartGame();
    void ReturnToMenu();

    static cocos2d::Color4F GetCellColor(int value);
    static cocos2d::Color4B GetTextColor(int value);
    bool InitScene(bool load_saved, int level, int board_size = game2048::GameBoard::kDefaultBoardSize);
    void GoToNextChallenge();
    void ShowPopup(const std::string& title, const std::string& message,
                   const std::string& left_text,
                   const std::function<void()>& left_cb,
                   const std::string& right_text,
                   const std::function<void()>& right_cb);
    void HidePopup();

    game2048::GameBoard board_;
    cocos2d::DrawNode* board_draw_node_ = nullptr;
    std::vector<std::vector<cocos2d::Label*>> tile_labels_;
    cocos2d::Label* score_label_ = nullptr;
    cocos2d::Label* game_status_label_ = nullptr;
    cocos2d::Vec2 board_origin_;
    float board_side_length_ = 0.0f;
    float cell_gap_ = 0.0f;
    float cell_side_length_ = 0.0f;
    bool score_recorded_ = false;
    int level_ = -1;
    std::string challenge_name_;
    cocos2d::DrawNode* next_level_bg_ = nullptr;
    cocos2d::MenuItemLabel* next_level_item_ = nullptr;
    cocos2d::Node* popup_layer_ = nullptr;
    bool has_shown_2048_popup_ = false;
};

#endif
