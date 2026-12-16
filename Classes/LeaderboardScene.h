#ifndef GAME2048_CLASSES_LEADERBOARD_SCENE_H_
#define GAME2048_CLASSES_LEADERBOARD_SCENE_H_

#include "cocos2d.h"

class LeaderboardScene : public cocos2d::Scene{
public:
    static cocos2d::Scene* CreateScene();
    bool init() override;
    CREATE_FUNC(LeaderboardScene);

private:
    void InitUI();
    void SetupKeyboard();
    void ReturnToMenu();
};

#endif