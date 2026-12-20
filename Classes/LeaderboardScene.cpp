#include "LeaderboardScene.h"
#include "MenuScene.h"
#include "SaveManager.h"
#include <algorithm>
#include <string>

using namespace cocos2d;

Scene* LeaderboardScene::CreateScene(){
    return LeaderboardScene::create();
}

bool LeaderboardScene::init(){
    if(!Scene::init()){
        return false;
    }
    InitUI();
    SetupKeyboard();
    return true;
}

/***********************************************************
函数名称：LeaderboardScene::InitUI
函数功能：绘制排行榜界面的深空背景、标题、5 列榜单表格和返回菜单按钮
参数说明：无
实现方法：先铺深空暗黑背景、放“历史排行榜”标题和中间深色卡片；
        再用 SaveManager 读出本地前 10 名成绩——没有记录就居中提示暂无成绩，
        有记录就按“排名、棋盘、分数、最大块、时间”5 列依次画出（把时间里的下划线换回空格）；
        最后在底部画好居中的“返回菜单”按钮
***********************************************************/

void LeaderboardScene::InitUI(){
    const Size visible_size = Director::getInstance()->getVisibleSize();
    const Vec2 origin = Director::getInstance()->getVisibleOrigin();
    const float center_x = origin.x + visible_size.width * 0.5f;

    auto* background = LayerColor::create(Color4B(30, 34, 42, 255));
    addChild(background, 0);

    auto* title_label = Label::createWithSystemFont("历史排行榜", "PingFang SC", 36);
    title_label->setTextColor(Color4B(229, 233, 240, 255));
    title_label->setPosition(Vec2(center_x, origin.y + visible_size.height - 65.0f));
    addChild(title_label, 2);

    auto* draw_node = DrawNode::create();
    addChild(draw_node, 1);

    const float panel_left = origin.x + 28.0f;
    const float panel_right = origin.x + visible_size.width - 28.0f;
    const float panel_bottom = origin.y + 130.0f;
    const float panel_top = origin.y + visible_size.height - 115.0f;
    draw_node->drawSolidRect(Vec2(panel_left, panel_bottom), Vec2(panel_right, panel_top), Color4F(44.0f / 255.0f, 50.0f / 255.0f, 61.0f / 255.0f, 1.0f));

    game2048::SaveManager save_manager(FileUtils::getInstance()->getWritablePath());
    const auto entries = save_manager.LoadLeaderboard();

    if(entries.empty()){
        auto* empty_label = Label::createWithSystemFont("暂无历史成绩\n完成一局经典模式后自动上榜", "PingFang SC", 20);
        empty_label->setAlignment(TextHAlignment::CENTER);
        empty_label->setTextColor(Color4B(154, 165, 184, 255));
        empty_label->setPosition(Vec2(center_x, (panel_bottom + panel_top) * 0.5f));
        addChild(empty_label, 2);
    }else{
        const float col_rank = panel_left + 28.0f;
        const float col_size = panel_left + 84.0f;
        const float col_score = panel_left + 150.0f;
        const float col_tile = panel_left + 225.0f;
        const float col_time = panel_left + 340.0f;
        const float header_y = panel_top - 32.0f;

        auto add_cell = [&](const std::string& text, float x, float y, float font_size, const Color4B& color){
            auto* label = Label::createWithSystemFont(text, "PingFang SC", font_size);
            label->setTextColor(color);
            label->setPosition(Vec2(x, y));
            addChild(label, 2);
        };

        const Color4B header_color(154, 165, 184, 255);
        const Color4B row_color(229, 233, 240, 255);

        add_cell("排名", col_rank, header_y, 17.0f, header_color);
        add_cell("棋盘", col_size, header_y, 17.0f, header_color);
        add_cell("分数", col_score, header_y, 17.0f, header_color);
        add_cell("最大块", col_tile, header_y, 17.0f, header_color);
        add_cell("时间", col_time, header_y, 17.0f, header_color);

        const float first_row_y = header_y - 38.0f;
        const float row_step = 40.0f;
        for(std::size_t i = 0; i < entries.size(); ++i){
            const float y = first_row_y - static_cast<float>(i) * row_step;
            std::string display_time = entries[i].timestamp;
            std::replace(display_time.begin(), display_time.end(), '_', ' ');
            const std::string size_text = std::to_string(entries[i].board_size) + "×" + std::to_string(entries[i].board_size);

            add_cell(std::to_string(i + 1), col_rank, y, 17.0f, row_color);
            add_cell(size_text, col_size, y, 16.0f, row_color);
            add_cell(std::to_string(entries[i].score), col_score, y, 17.0f, row_color);
            add_cell(std::to_string(entries[i].max_tile), col_tile, y, 17.0f, row_color);
            add_cell(display_time, col_time, y, 14.0f, row_color);
        }
    }

    // 5. 底部“返回菜单”按钮
    const float button_width = 200.0f;
    const float button_height = 50.0f;
    const float button_y = origin.y + 68.0f;
    draw_node->drawSolidRect(
        Vec2(center_x - button_width * 0.5f, button_y - button_height * 0.5f),
        Vec2(center_x + button_width * 0.5f, button_y + button_height * 0.5f),
        Color4F(76.0f / 255.0f, 86.0f / 255.0f, 106.0f / 255.0f, 1.0f));

    auto* back_label = Label::createWithSystemFont("返回菜单", "PingFang SC", 22);
    back_label->setTextColor(Color4B(248, 250, 252, 255));
    auto* back_item = MenuItemLabel::create(back_label, [this](Ref*){
        ReturnToMenu();
    });

    back_item->setContentSize(Size(button_width, button_height));
    back_label->setAnchorPoint(Vec2(0.5f, 0.5f));
    back_label->setPosition(Vec2(button_width * 0.5f, button_height * 0.5f));
    back_item->setPosition(Vec2(center_x, button_y));

    auto* menu = Menu::create(back_item, nullptr);
    menu->setPosition(Vec2::ZERO);
    addChild(menu, 2);
}

/***********************************************************
函数名称：LeaderboardScene::SetupKeyboard
函数功能：给排行榜界面绑定键盘快捷键
参数说明：无
实现方法：注册键盘监听器，玩家按下 ESC 键时直接调用 ReturnToMenu() 返回主菜单
***********************************************************/

void LeaderboardScene::SetupKeyboard(){
    auto* listener = EventListenerKeyboard::create();
    listener->onKeyPressed = [this](EventKeyboard::KeyCode key_code, Event*){
        if(key_code == EventKeyboard::KeyCode::KEY_ESCAPE){
            ReturnToMenu();
        }
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);
}

/***********************************************************
函数名称：LeaderboardScene::ReturnToMenu
函数功能：从排行榜界面切换回主菜单
参数说明：无
实现方法：调用导演的 replaceScene()，带 0.25 秒淡入淡出动画切回 MenuScene::CreateScene()
***********************************************************/

void LeaderboardScene::ReturnToMenu(){
    Director::getInstance()->replaceScene(TransitionFade::create(0.25f, MenuScene::CreateScene()));
}
