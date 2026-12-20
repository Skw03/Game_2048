#ifndef GAME2048_CLASSES_CLASSIC_SETUP_SCENE_H_
#define GAME2048_CLASSES_CLASSIC_SETUP_SCENE_H_

#include "cocos2d.h"

class ClassicSetupScene : public cocos2d::Scene{
    public:
        static cocos2d::Scene* CreateScene();
        bool init() override;
        CREATE_FUNC(ClassicSetupScene);

    private:
        static constexpr int kMinSize = 2;
        static constexpr int kMaxSize = 10;

        void InitUI();
        void SetupKeyboard();
        void ChangeSize(int delta);
        void StartGame();
        void ReturnToMenu();

        int board_size_ = 4;
        cocos2d::Label* size_label_ = nullptr;
        cocos2d::Label* hint_label_ = nullptr;
};

#endif