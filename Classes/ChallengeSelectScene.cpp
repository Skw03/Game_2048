#include "GameScene.h"
#include "MenuScene.h"
#include "SaveManager.h"
#include "ChallengeLevel.h"
#include "ChallengeSelectScene.h"

#include <string>
using namespace cocos2d;

Scene* ChallengeSelectScene::CreateScene(){
    return ChallengeSelectScene::create();
}

/***********************************************************
函数名称：ChallengeSelectScene::init
函数功能：初始化挑战选关场景
参数说明：无
实现方法：先调用父类 Scene::init()，成功后搭好选关界面（InitUI）并绑定键盘监听
***********************************************************/

bool ChallengeSelectScene::init(){
    if(!Scene::init()){
        return false;
    }
    InitUI();
    SetupKeyboard();
    return true;
}

/***********************************************************
函数名称：ChallengeSelectScene::InitUI
函数功能：绘制选关界面，按解锁进度区分“已通关 / 已解锁 / 未解锁”三种卡片状态
参数说明：无
实现方法：先铺背景和标题，读出预设关卡列表与本地解锁进度；
        逐关画出不同颜色的卡片——已解锁关卡点击直接进关，未解锁关卡灰显且点击后在底部提示需先通上一关；
        最后在底部放好“返回菜单”按钮和提示文字
***********************************************************/

void ChallengeSelectScene::InitUI(){
    const Size visible_size = Director::getInstance()->getVisibleSize();
    const Vec2 origin = Director::getInstance()->getVisibleOrigin();
    const float center_x = origin.x + visible_size.width * 0.5f;

    // 1. 暖米白背景
    auto* background = LayerColor::create(Color4B(250, 248, 239, 255));
    addChild(background, 0);

    // 2. 顶部标题与副标题
    auto* title_label = Label::createWithSystemFont("固定棋盘挑战", "PingFang SC", 36);
    title_label->setTextColor(Color4B(119, 110, 101, 255));
    title_label->setPosition(Vec2(center_x, origin.y + visible_size.height - 68.0f));
    addChild(title_label, 2);

    auto* sub_label = Label::createWithSystemFont("按顺序通关以解锁下一关卡", "PingFang SC", 17);
    sub_label->setTextColor(Color4B(143, 122, 102, 255));
    sub_label->setPosition(Vec2(center_x, origin.y + visible_size.height - 108.0f));
    addChild(sub_label, 2);

    // 3. 读取预设关卡与当前解锁进度
    const auto levels = game2048::GetPresetChallengeLevels();
    game2048::SaveManager save_manager(FileUtils::getInstance()->getWritablePath());
    const int unlocked_count = save_manager.LoadUnlockedChallengeCount();

    auto* draw_node = DrawNode::create();
    addChild(draw_node, 1);

    Vector<MenuItem*> menu_items;
    const float card_width = 380.0f;
    const float card_height = 88.0f;
    const float start_y = origin.y + visible_size.height - 200.0f;
    const float step_y = 108.0f;

    const Color4F unlocked_color(245.0f / 255.0f, 149.0f / 255.0f, 99.0f / 255.0f, 1.0f);
    const Color4F cleared_color(143.0f / 255.0f, 122.0f / 255.0f, 102.0f / 255.0f, 1.0f);
    const Color4F locked_color(205.0f / 255.0f, 193.0f / 255.0f, 180.0f / 255.0f, 1.0f);

    // 4. 逐个绘制关卡卡片
    for(std::size_t i = 0; i < levels.size(); ++i){
        const int level_index = static_cast<int>(i);
        const bool is_unlocked = (level_index < unlocked_count);
        const bool is_cleared = (level_index + 1 < unlocked_count);

        const float y = start_y - static_cast<float>(i) * step_y;
        const Vec2 bottom_left(center_x - card_width * 0.5f, y - card_height * 0.5f);
        const Vec2 top_right(center_x + card_width * 0.5f, y + card_height * 0.5f);
        Color4F bg_color = locked_color;
        if(is_cleared){
            bg_color = cleared_color;
        }else if(is_unlocked){
            bg_color = unlocked_color;
        }
        draw_node->drawSolidRect(bottom_left, top_right, bg_color);

        std::string title_text = levels[i].name;
        if(is_cleared){
            title_text += "（已通关）";
        }else if(!is_unlocked){
            title_text += "（未解锁）";
        }

        const Color4B text_color = is_unlocked ? Color4B(249, 246, 242, 255) : Color4B(119, 110, 101, 255);
        const std::string card_text = title_text + "\n" + levels[i].description;

        auto* card_label = Label::createWithSystemFont(card_text, "PingFang SC", 18);
        card_label->setAlignment(TextHAlignment::CENTER);
        card_label->setTextColor(text_color);

        auto* item = MenuItemLabel::create(card_label, [this, is_unlocked, level_index](Ref*){
            if(!is_unlocked){
                hint_label_->setString("请先通关上一关以解锁本关卡");
                return;
            }
            StartChallengeLevel(level_index);
        });
            
        item->setContentSize(Size(card_width, card_height));
        card_label->setAnchorPoint(Vec2(0.5f, 0.5f));
        card_label->setPosition(Vec2(card_width * 0.5f, card_height * 0.5f));
        item->setPosition(Vec2(center_x, y));
        menu_items.pushBack(item);
    }
    
    const float button_width = 200.0f;
    const float button_height = 50.0f;
    const float button_y = origin.y + 68.0f;
    draw_node->drawSolidRect(
        Vec2(center_x - button_width * 0.5f, button_y - button_height * 0.5f),
        Vec2(center_x + button_width * 0.5f, button_y + button_height * 0.5f),
        Color4F(143.0f / 255.0f, 122.0f / 255.0f, 102.0f / 255.0f, 1.0f));

    auto* back_label = Label::createWithSystemFont("返回菜单", "PingFang SC", 22);
    back_label->setTextColor(Color4B(249, 246, 242, 255));
    auto* back_item = MenuItemLabel::create(back_label, [this](Ref*){ReturnToMenu();});
    back_item->setContentSize(Size(button_width, button_height));
    back_label->setAnchorPoint(Vec2(0.5f, 0.5f));
    back_label->setPosition(Vec2(button_width * 0.5f, button_height * 0.5f));
    back_item->setPosition(Vec2(center_x, button_y));
    menu_items.pushBack(back_item);

    auto* menu = Menu::createWithArray(menu_items);
    menu->setPosition(Vec2::ZERO);
    addChild(menu, 2);

    hint_label_ = Label::createWithSystemFont("点击已解锁关卡开始挑战", "PingFang SC", 17);
    hint_label_->setTextColor(Color4B(119, 110, 101, 255));
    hint_label_->setPosition(Vec2(center_x, origin.y + 135.0f));
    addChild(hint_label_, 2);
}

/***********************************************************
函数名称：ChallengeSelectScene::SetupKeyboard
函数功能：给选关界面绑定键盘快捷键
参数说明：无
实现方法：注册键盘监听器，按下 ESC 键时调用 ReturnToMenu() 返回主菜单
***********************************************************/

void ChallengeSelectScene::SetupKeyboard(){
    auto* listener = EventListenerKeyboard::create();
    listener->onKeyPressed = [this](EventKeyboard::KeyCode key_code, Event*){
        if(key_code == EventKeyboard::KeyCode::KEY_ESCAPE){
            ReturnToMenu();
        }
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);
}

/***********************************************************
函数名称：ChallengeSelectScene::StartChallengeLevel
函数功能：进入玩家选中的指定挑战关卡
参数说明：level_index - 要进入的关卡下标（从 0 开始）
实现方法：调用导演的 replaceScene()，带 0.25 秒淡入淡出动画切换到对应关卡的 GameScene
***********************************************************/

void ChallengeSelectScene::StartChallengeLevel(int level_index){
  Director::getInstance()->replaceScene(
      TransitionFade::create(0.25f, GameScene::createChallengeScene(level_index)));
}

/***********************************************************
函数名称：ChallengeSelectScene::ReturnToMenu
函数功能：从选关界面切换回主菜单
参数说明：无
实现方法：调用导演的 replaceScene()，带 0.25 秒淡入淡出动画切回 MenuScene::CreateScene()
***********************************************************/

void ChallengeSelectScene::ReturnToMenu(){
  Director::getInstance()->replaceScene(
      TransitionFade::create(0.25f, MenuScene::CreateScene()));

}