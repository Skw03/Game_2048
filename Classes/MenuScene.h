#ifndef GAME2048_CLASSES_MENU_SCENE_H_
#define GAME2048_CLASSES_MENU_SCENE_H_

#include "cocos2d.h"

class MenuScene : public cocos2d::Scene{
    public:
    static cocos2d::Scene* CreateScene();
    bool init() override;
    CREATE_FUNC(MenuScene);

    private:
    void InitUI();
    void StartClassicGame();
    void ContinueGame();
    void OpenChallengeMode();
    void OpenLeaderBoard();
    void ExitGame();

    cocos2d::Label* hint_label_ = nullptr;
};

#endif