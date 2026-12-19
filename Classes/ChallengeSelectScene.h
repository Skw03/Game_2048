#ifndef GAME2048_CLASSES_CHALLENGE_SELECT_SCENE_H_
#define GAME2048_CLASSES_CHALLENGE_SELECT_SCENE_H_

#include "cocos2d.h"

class ChallengeSelectScene : public cocos2d::Scene{
    public:
        static cocos2d::Scene* CreateScene();
        bool init() override;
        CREATE_FUNC(ChallengeSelectScene);

    private:
        void InitUI();
        void SetupKeyboard();
        void StartChallengeLevel(int level_index);
        void ReturnToMenu();

  cocos2d::Label* hint_label_ = nullptr;
};

#endif