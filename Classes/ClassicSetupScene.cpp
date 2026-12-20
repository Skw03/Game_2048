#include "ClassicSetupScene.h"
#include "GameScene.h"
#include "MenuScene.h"

#include <string>

using namespace cocos2d;

/***********************************************************
函数名称：ClassicSetupScene::CreateScene
函数功能：创建并返回经典模式尺寸设置场景对象
参数说明：无
实现方法：调用 Cocos2d-x 宏自动生成的 ClassicSetupScene::create() 创建场景并返回
***********************************************************/

Scene* ClassicSetupScene::CreateScene(){
    return ClassicSetupScene::create();
}

/***********************************************************
函数名称：ClassicSetupScene::init
函数功能：初始化经典模式尺寸设置场景
参数说明：无
实现方法：先调用父类 Scene::init() 完成底层初始化，成功后搭好界面（InitUI）
        并绑定键盘监听（SetupKeyboard）
***********************************************************/

bool ClassicSetupScene::init(){
    if(!Scene::init()){
    return false;
    }
    
    InitUI();
    SetupKeyboard();
    return true;
}

/***********************************************************
函数名称：ClassicSetupScene::InitUI
函数功能：绘制经典模式尺寸设置界面的标题、尺寸调节器、提示文字及开始/返回按钮
参数说明：无
实现方法：先铺深空暗黑背景并居中放好标题与副标题；再在屏幕中间画出显示框及左右
        “- / +”调节按钮；最后在底部放好“开始游戏”和“返回菜单”按钮
***********************************************************/

void ClassicSetupScene::InitUI(){
    const Size visible_size = Director::getInstance()->getVisibleSize();
    const Vec2 origin = Director::getInstance()->getVisibleOrigin();
    const float center_x = origin.x + visible_size.width * 0.5f;

    // 1. 深空暗黑背景
    auto* background = LayerColor::create(Color4B(30, 34, 42, 255));
    addChild(background, 0);

    // 2. 顶部标题与副标题
    auto* title_label = Label::createWithSystemFont("经典模式", "PingFang SC", 40);
    title_label->setTextColor(Color4B(229, 233, 240, 255));
    title_label->setPosition(Vec2(center_x, origin.y + visible_size.height - 110.0f));
    addChild(title_label, 2);

    auto* sub_label = Label::createWithSystemFont("请选择棋盘尺寸", "PingFang SC", 20);
    sub_label->setTextColor(Color4B(154, 165, 184, 255));
    sub_label->setPosition(Vec2(center_x, origin.y + visible_size.height - 165.0f));
    addChild(sub_label, 2);

    
    auto* draw_node = DrawNode::create();
    addChild(draw_node, 1);

    const float selector_y = origin.y + visible_size.height * 0.5f + 40.0f;
    const float box_w = 150.0f;
    const float box_h = 64.0f;
    const float step_btn_size = 56.0f;
    const float step_offset = box_w * 0.5f + 18.0f + step_btn_size * 0.5f;

    // 中间显示框底色
    draw_node->drawSolidRect(
        Vec2(center_x - box_w * 0.5f, selector_y - box_h * 0.5f),
        Vec2(center_x + box_w * 0.5f, selector_y + box_h * 0.5f),
        Color4F(44.0f / 255.0f, 50.0f / 255.0f, 61.0f / 255.0f, 1.0f));

    size_label_ = Label::createWithSystemFont("4 × 4", "PingFang SC", 30);
    size_label_->setTextColor(Color4B(229, 233, 240, 255));
    size_label_->setPosition(Vec2(center_x, selector_y));
    addChild(size_label_, 2);

    Vector<MenuItem*> menu_items;
    const Color4F step_color(76.0f / 255.0f, 86.0f / 255.0f, 106.0f / 255.0f, 1.0f);

    // 左侧“−”按钮
    const float minus_x = center_x - step_offset;
    draw_node->drawSolidRect(
        Vec2(minus_x - step_btn_size * 0.5f, selector_y - step_btn_size * 0.5f),
        Vec2(minus_x + step_btn_size * 0.5f, selector_y + step_btn_size * 0.5f), step_color);
    auto* minus_label = Label::createWithSystemFont("-", "PingFang SC", 34);
    minus_label->setTextColor(Color4B(249, 246, 242, 255));
    auto* minus_item =MenuItemLabel::create(minus_label, [this](Ref*){ChangeSize(-1);});
    minus_item->setContentSize(Size(step_btn_size, step_btn_size));
    minus_label->setAnchorPoint(Vec2(0.5f, 0.5f));
    minus_label->setPosition(Vec2(step_btn_size * 0.5f, step_btn_size * 0.5f));
    minus_item->setPosition(Vec2(minus_x, selector_y));
    menu_items.pushBack(minus_item);

    // 右侧“+”按钮
    const float plus_x = center_x + step_offset;
    draw_node->drawSolidRect(
        Vec2(plus_x - step_btn_size * 0.5f, selector_y - step_btn_size * 0.5f),
        Vec2(plus_x + step_btn_size * 0.5f, selector_y + step_btn_size * 0.5f),
        step_color);
    auto* plus_label = Label::createWithSystemFont("+", "PingFang SC", 34);
    plus_label->setTextColor(Color4B(249, 246, 242, 255));
    auto* plus_item = MenuItemLabel::create(plus_label, [this](Ref*){ChangeSize(1);});
    plus_item->setContentSize(Size(step_btn_size, step_btn_size));
    plus_label->setAnchorPoint(Vec2(0.5f, 0.5f));
    plus_label->setPosition(Vec2(step_btn_size * 0.5f, step_btn_size * 0.5f));
    plus_item->setPosition(Vec2(plus_x, selector_y));
    menu_items.pushBack(plus_item);

    // 4. 提示文字（显示支持范围）
    hint_label_ = Label::createWithSystemFont("可调节范围：2×2 ~ 10×10", "PingFang SC", 17);
    hint_label_->setTextColor(Color4B(154, 165, 184, 255));
    hint_label_->setPosition(Vec2(center_x, selector_y - 75.0f));
    addChild(hint_label_, 2);

    // 5. 底部“开始游戏”和“返回菜单”按钮
    const float btn_w = 240.0f;
    const float btn_h = 54.0f;

    const float start_y = origin.y + 185.0f;
    draw_node->drawSolidRect(
        Vec2(center_x - btn_w * 0.5f, start_y - btn_h * 0.5f),
        Vec2(center_x + btn_w * 0.5f, start_y + btn_h * 0.5f),
        Color4F(76.0f / 255.0f, 154.0f / 255.0f, 255.0f / 255.0f, 1.0f));
    auto* start_label = Label::createWithSystemFont("开始游戏", "PingFang SC", 22);
    start_label->setTextColor(Color4B(248, 250, 252, 255));
    auto* start_item = MenuItemLabel::create(start_label, [this](Ref*){StartGame();});
    start_item->setContentSize(Size(btn_w, btn_h));
    start_label->setAnchorPoint(Vec2(0.5f, 0.5f));
    start_label->setPosition(Vec2(btn_w * 0.5f, btn_h * 0.5f));
    start_item->setPosition(Vec2(center_x, start_y));
    menu_items.pushBack(start_item);

    const float back_y = origin.y + 110.0f;
    draw_node->drawSolidRect(
        Vec2(center_x - btn_w * 0.5f, back_y - btn_h * 0.5f),
        Vec2(center_x + btn_w * 0.5f, back_y + btn_h * 0.5f),
        Color4F(76.0f / 255.0f, 86.0f / 255.0f, 106.0f / 255.0f, 1.0f));
    auto* back_label = Label::createWithSystemFont("返回菜单", "PingFang SC", 22);
    back_label->setTextColor(Color4B(248, 250, 252, 255));
    auto* back_item = MenuItemLabel::create(back_label, [this](Ref*){ReturnToMenu();});
    back_item->setContentSize(Size(btn_w, btn_h));
    back_label->setAnchorPoint(Vec2(0.5f, 0.5f));
    back_label->setPosition(Vec2(btn_w * 0.5f, btn_h * 0.5f));
    back_item->setPosition(Vec2(center_x, back_y));
    menu_items.pushBack(back_item);

    auto* menu = Menu::createWithArray(menu_items);
    menu->setPosition(Vec2::ZERO);
    addChild(menu, 2);
}

/***********************************************************
函数名称：ClassicSetupScene::SetupKeyboard
函数功能：给尺寸设置界面绑定键盘快捷键
参数说明：无
实现方法：注册键盘监听器，按下 ESC 键时调用 ReturnToMenu() 返回主菜单
***********************************************************/

void ClassicSetupScene::SetupKeyboard(){
    auto* listener = EventListenerKeyboard::create();
    listener->onKeyPressed = [this](EventKeyboard::KeyCode key_code, Event*){
        if(key_code == EventKeyboard::KeyCode::KEY_ESCAPE){
            ReturnToMenu();
        }
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);
}

/***********************************************************
函数名称：ClassicSetupScene::ChangeSize
函数功能：按点击“- / +”的变化量调节棋盘边长并限制在合法范围内
参数说明：delta - 边长变化量（-1 表示减 1，+1 表示加 1）
实现方法：算出新边长后检查是否超出 2~10 范围——超界就在底部给出中文边界提示，
        合法就更新 board_size_ 并刷新中间的“N × N”文字
***********************************************************/

void ClassicSetupScene::ChangeSize(int delta){
    const int next_size = board_size_ + delta;
    if(next_size < kMinSize){
        hint_label_->setString("最小支持 2×2 棋盘");
        return;
    }
    if(next_size > kMaxSize){
        hint_label_->setString("最大支持 10×10 棋盘");
        return;
    }
    
    board_size_ = next_size;
    size_label_->setString(std::to_string(board_size_) + " × " + std::to_string(board_size_));
    hint_label_->setString("可调节范围：2×2 ~ 10×10");
}

/***********************************************************
函数名称：ClassicSetupScene::StartGame
函数功能：按当前选好的棋盘边长正式开始一局经典模式
参数说明：无
实现方法：调用导演的 replaceScene()，带 0.25 秒淡入淡出动画进入 GameScene::createScene(false, board_size_)
***********************************************************/

void ClassicSetupScene::StartGame(){
    Director::getInstance()->replaceScene(TransitionFade::create(0.25f, GameScene::createScene(false, board_size_)));
}

/***********************************************************
函数名称：ClassicSetupScene::ReturnToMenu
函数功能：从经典模式尺寸设置界面返回主菜单
参数说明：无
实现方法：调用导演的 replaceScene()，带 0.25 秒淡入淡出动画切回 MenuScene::CreateScene()
***********************************************************/

void ClassicSetupScene::ReturnToMenu(){
    Director::getInstance()->replaceScene(TransitionFade::create(0.25f, MenuScene::CreateScene()));
}