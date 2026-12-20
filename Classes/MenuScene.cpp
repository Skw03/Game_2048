#include "MenuScene.h"
#include "ClassicSetupScene.h"
#include "LeaderboardScene.h"
#include "SaveManager.h"
#include "GameScene.h"
#include "ChallengeSelectScene.h"
#include <functional>
#include <string>

using namespace cocos2d;

/***********************************************************
函数名称：MenuScene::CreateScene
函数功能：创建并返回主菜单场景对象
参数说明：无
实现方法：直接调用 Cocos2d-x 宏自动生成的 MenuScene::create() 创建主菜单场景并返回
***********************************************************/

Scene* MenuScene::CreateScene(){
    return MenuScene::create();
}

/***********************************************************
函数名称：MenuScene::init
函数功能：初始化主菜单场景
参数说明：无
实现方法：先调用父类 Scene::init() 完成底层初始化，失败则返回 false；
         成功后调用 InitUI() 搭建主菜单界面并返回 true
***********************************************************/

bool MenuScene::init(){
    if(!Scene::init()){
        return false;
    }
    InitUI();
    return true;
}

/***********************************************************
函数名称：MenuScene::InitUI
函数功能：搭建主菜单界面的背景、标题、5 个功能按钮和底部提示文字
参数说明：无
实现方法：先获取窗口尺寸和左下角起点，铺上暖米白背景并居中放好“2048”大标题与副标题；
         接着定义一个小工具函数 add_button，统一画出按钮的彩色底框和居中文字，
         依次创建“开始经典模式”“继续上次对局”“固定棋盘挑战”“历史排行榜”“退出游戏”5 个按钮，
         最后把所有按钮装进 Menu 容器，并在屏幕下方放好提示文字
***********************************************************/

void MenuScene::InitUI(){
    //获取屏幕窗口大小，左下角的起点坐标以及屏幕中心x坐标
    const Size visible_size = Director::getInstance()->getVisibleSize();
    const Vec2 origin = Director::getInstance()->getVisibleOrigin();
    const float center_x = origin.x + visible_size.width * 0.5f;

    //背景放在第0层也就是最底层
    auto* background = LayerColor::create(Color4B(30, 34, 42, 255));
    addChild(background, 0);

    //大标题“2048”居中放在第二层
    auto* title_label = Label::createWithSystemFont("2048", "PingFang SC", 68);
    title_label->setTextColor(Color4B(229, 233, 240, 255));
    title_label->setPosition(Vec2(center_x, origin.y + visible_size.height - 115.0f));
    addChild(title_label, 2);

    //副标题“数字合成 · 经典与挑战”放在大标题下方，放在第二层
    auto* subtitle_label = Label::createWithSystemFont("数字合成 · 经典与挑战", "PingFang SC", 20);
    subtitle_label->setTextColor(Color4B(154, 165, 184, 255));
    subtitle_label->setPosition(Vec2(center_x, origin.y + visible_size.height - 170.0f));
    addChild(subtitle_label, 2);

    //第一层放置按钮的彩色底框
    auto* button_draw_node = DrawNode::create();
    addChild(button_draw_node, 1);

    Vector<MenuItem*> menu_items;
    //按钮宽度
    const float button_width = 260.0f;
    //按钮高度
    const float button_height = 54.0f;
    //第0个按钮的中心y坐标
    const float start_y = origin.y + visible_size.height - 255.0f;
    //相邻两个按钮的中心点间隔
    const float step_y = 72.0f;


    auto add_button = [&](const std::string& text, int index, const Color4F& bg_color, const std::function<void()>& on_click){
        const float y = start_y - static_cast<float>(index) * step_y;
        const Vec2 bottom_left(center_x - button_width * 0.5f, y - button_height * 0.5f);
        const Vec2 top_right(center_x + button_width * 0.5f, y + button_height * 0.5f);
        button_draw_node->drawSolidRect(bottom_left, top_right, bg_color);

        auto* label = Label::createWithSystemFont(text, "PingFang SC", 22);
        label->setTextColor(Color4B(248, 250, 252, 255));

        auto* item = MenuItemLabel::create(label, [on_click](Ref*){
            on_click();
        });
        item->setContentSize(Size(button_width, button_height));
        label->setAnchorPoint(Vec2(0.5f, 0.5f));
        label->setPosition(Vec2(button_width * 0.5f, button_height * 0.5f));
        item->setPosition(Vec2(center_x, y));
        menu_items.pushBack(item);
    };

    //定义按钮颜色
    const Color4F start_button_color(76.0f / 255.0f, 154.0f / 255.0f, 255.0f / 255.0f, 1.0f);
    const Color4F menu_button_color(76.0f / 255.0f, 86.0f / 255.0f, 106.0f / 255.0f, 1.0f);
    const Color4F exit_button_color(59.0f / 255.0f, 66.0f / 255.0f, 82.0f / 255.0f, 1.0f);

    add_button("开始经典模式", 0, start_button_color, [this](){
        StartClassicGame();
    });

    add_button("继续上次对局", 1, menu_button_color, [this](){
        ContinueGame();
    });

    add_button("固定棋盘挑战", 2, menu_button_color, [this](){
        OpenChallengeMode();
    });

    add_button("历史排行榜", 3, menu_button_color, [this](){
        OpenLeaderBoard();
    });

    add_button("退出游戏", 4, exit_button_color, [this](){
        ExitGame();
    });

    auto* menu = Menu::createWithArray(menu_items);
    menu->setPosition(Vec2::ZERO);
    addChild(menu, 2);

    hint_label_ = Label::createWithSystemFont("请选择模式开始游戏", "PingFang SC", 18);
    hint_label_->setTextColor(Color4B(154, 165, 184, 255));
    hint_label_->setPosition(Vec2(center_x, origin.y + 85.0f));
    addChild(hint_label_, 2);
}

/***********************************************************
函数名称：MenuScene::StartClassicGame
函数功能：点击“开始经典模式”后进入经典模式尺寸设置界面
参数说明：无
实现方法：调用导演的 replaceScene()，配合 0.25 秒的淡入淡出动画切换到 ClassicSetupScene 场景
***********************************************************/

void MenuScene::StartClassicGame(){
    Director::getInstance()->replaceScene(TransitionFade::create(0.25f, ClassicSetupScene::CreateScene()));
}

/***********************************************************
函数名称：MenuScene::ContinueGame
函数功能：点击“继续上次对局”后检查存档并恢复游戏
参数说明：无
实现方法：用SaveManager检查有没有本地存档；没有就在主菜单底部提示暂无存档，
        有就淡入切换到 GameScene::createScene(true) 恢复上次进度
***********************************************************/

void MenuScene::ContinueGame(){
    game2048::SaveManager save_manager(FileUtils::getInstance()->getWritablePath());
    if(!save_manager.HasSavedClassicGame()){
        hint_label_->setString("暂未无完成的存档，请先开始经典模式");
        return;
    }
    Director::getInstance()->replaceScene(TransitionFade::create(0.25f, GameScene::createScene(true)));
}

/***********************************************************
函数名称：MenuScene::OpenLeaderBoard
函数功能：点击“历史排行榜”后跳转到排行榜界面
参数说明：无
实现方法：调用导演的replaceScene()，0.25 秒淡入淡出动画切换到LeaderboardScene
***********************************************************/

void MenuScene::OpenLeaderBoard(){
    Director::getInstance()->replaceScene(TransitionFade::create(0.25f, LeaderboardScene::CreateScene()));
}

/***********************************************************
函数名称：MenuScene::ExitGame
函数功能：点击“退出游戏”后安全关闭程序
参数说明：无
实现方法：调用Cocos2d-x导演的end()方法正常结束游戏进程
***********************************************************/

void MenuScene::ExitGame(){
    Director::getInstance()->end();
}

/***********************************************************
函数名称：MenuScene::OpenChallengeMode
函数功能：点击主菜单“固定棋盘挑战”按钮后进入选关界面
参数说明：无
实现方法：调用导演的 replaceScene()，带 0.25 秒淡入淡出动画切换到 ChallengeSelectScene
***********************************************************/

void MenuScene::OpenChallengeMode(){
    Director::getInstance()->replaceScene(TransitionFade::create(0.25f, ChallengeSelectScene::CreateScene()));
}