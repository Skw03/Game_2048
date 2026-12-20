#include "GameScene.h"
#include "MenuScene.h"
#include "SaveManager.h"
#include "ChallengeLevel.h"
#include "ChallengeSelectScene.h"

#include <string>

using namespace cocos2d;

/***********************************************************
函数名称：GameScene::createScene
函数功能：创建 2048 游戏场景，支持选择“新开一局”或“读档继续”
参数说明：load_saved - 为true表示读取上次存档继续玩，为 false 表示新开一局
实现方法：手动 new 出一个 GameScene 并调用 InitWithOption(load_saved) 初始化，
        成功后交给 Cocos2d-x 自动内存池管理并返回，失败则释放内存返回空指针
***********************************************************/

Scene* GameScene::createScene(bool load_saved, int board_size){
    auto* scene = new(std::nothrow) GameScene();
    if(scene && scene->InitScene(load_saved, -1, board_size)){
      scene->autorelease();

      return scene;
    }
    delete scene;

    return nullptr;
}

/***********************************************************
函数名称：GameScene::createChallengeScene
函数功能：创建指定关卡的挑战模式游戏场景
参数说明：level - 要加载的预设挑战关卡下标（从 0 开始）
实现方法：手动 new 出一个 GameScene 并调用 InitScene(false, level) 按挑战模式初始化，
        成功后交给 Cocos2d-x 自动内存池管理并返回
***********************************************************/

Scene* GameScene::createChallengeScene(int level){
    auto* scene = new(std::nothrow) GameScene();
    if(scene && scene->InitScene(false, level)){
        scene->autorelease();
        return scene;
    }
    delete scene;
    return nullptr;
}

/***********************************************************
函数名称：GameScene::init
函数功能：初始化 2048 游戏场景
参数说明：无
实现方法：先让父类 Scene::init() 完成底层初始化，失败就返回 false；
         成功后依次搭好界面（InitUI）、绑定键盘（SetupKeyboard）并画出初始棋盘（RefreshUI）
***********************************************************/

bool GameScene::init(){
    return InitScene(false, -1);
}

/***********************************************************
函数名称：GameScene::InitScene
函数功能：统一按“经典新开 / 经典读档 / 挑战关卡”三种入口初始化游戏场景
参数说明：load_saved - 是否读取经典存档；level - 挑战关卡下标（< 0 表示经典模式）
实现方法：先初始化父类并复位状态；若 level >= 0 则加载对应预设挑战关卡并启动挑战模式，
        否则若 load_saved 为 true 则读档恢复经典模式；最后搭建界面、绑定按键并刷新画面
***********************************************************/

bool GameScene::InitScene(bool load_saved, int level, int board_size){
    if(!Scene::init()){
      return false;
    }

    score_recorded_ = false;
    level_ = level;
    challenge_name_.clear();

    if(level_ >= 0){
        const auto levels = game2048::GetPresetChallengeLevels();
        if(level_ < static_cast<int>(levels.size())){
                const auto& current_level = levels[static_cast<std::size_t>(level_)];
                challenge_name_ = current_level.name;
                board_.StartChallenge(current_level.initial_cells, current_level.target_number, current_level.max_moves, current_level.CreateSpawner());
        }
    }else if(load_saved){
        game2048::SaveManager save_manager(FileUtils::getInstance()->getWritablePath());
        game2048::SavedGameState state;

        if(save_manager.LoadClassicGame(state)){
        board_.LoadState(state.cells, state.score, state.has_reached_2048);
        }
    }else{
       board_.Reset(board_size);
    }

    has_shown_2048_popup_ = board_.HasReached2048();

    InitUI();
    SetupKeyboard();
    RefreshUI();
    return true;
}

/***********************************************************
函数名称：GameScene::SetupKeyboard
函数功能：给当前场景绑定键盘监听，响应方向键、WASD、R 键和 ESC 键
参数说明：无
实现方法：创建一个键盘监听器并设置按键回调：按上/W、下/S、左/A、右/D 时
         调用 HandleMove 移动对应方向，按 R 键时调用 RestartGame 重开，
         按 ESC 键时调用 ReturnToMenu 返回主菜单，最后把监听器注册到引擎事件分发器上
***********************************************************/

void GameScene::SetupKeyboard(){
    auto* listener = EventListenerKeyboard::create();
    listener->onKeyPressed = [this](EventKeyboard::KeyCode key_code, Event*){
        if(popup_layer_ != nullptr){
            return;
        }
        switch(key_code){
            case EventKeyboard::KeyCode::KEY_UP_ARROW:
            case EventKeyboard::KeyCode::KEY_W:
                HandleMove(game2048::Direction::kUp);
                break;

            case EventKeyboard::KeyCode::KEY_DOWN_ARROW:
            case EventKeyboard::KeyCode::KEY_S:
                HandleMove(game2048::Direction::kDown);
                break;

            case EventKeyboard::KeyCode::KEY_LEFT_ARROW:
            case EventKeyboard::KeyCode::KEY_A:
                HandleMove(game2048::Direction::kLeft);
                break;

            case EventKeyboard::KeyCode::KEY_RIGHT_ARROW:
            case EventKeyboard::KeyCode::KEY_D:
                HandleMove(game2048::Direction::kRight);
                break;

            case EventKeyboard::KeyCode::KEY_R:
                RestartGame();
                break;

            case EventKeyboard::KeyCode::KEY_ESCAPE:
                ReturnToMenu();
                break;

            default:
                break;
        }
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(listener, this);
}

/***********************************************************
函数名称：GameScene::HandleMove
函数功能：处理玩家的一次方向移动操作
参数说明：direction - 玩家想要移动的方向（上、下、左、右）
实现方法：把方向交给board_.Move()去计算；
         如果棋盘真的动了，就检查是否死局，
         刚死局且未记录过就把成绩写入排行榜并清空存档，否则自动把最新进度存盘，
         最后调用 RefreshUI()刷新画面
***********************************************************/

void GameScene::HandleMove(game2048::Direction direction){
    if(board_.Move(direction)){
        game2048::SaveManager save_manager(FileUtils::getInstance()->getWritablePath());
        if(board_.IsChallengeMode()){
            if(board_.IsChallengeWon()){
                save_manager.UnlockChallengeCount(level_ + 2);
            }
        }else{
            if(board_.IsGameOver() && !score_recorded_){
                save_manager.AddLeaderboardScore(board_.GetScore(), board_.GetMaxTile(), board_.GetBoardSize());
                save_manager.ClearSavedClassicGame();
                score_recorded_ = true;
            }else if(!board_.IsGameOver()){
                save_manager.SaveClassicGame(board_);
            }
         }
        RefreshUI();

        if(board_.IsChallengeMode()){
            if(board_.IsChallengeWon()){
                const int total_levels = static_cast<int>(game2048::GetPresetChallengeLevels().size());
                if(level_ + 1 < total_levels){
                    ShowPopup(
                        "挑战成功！",
                        "已通关 " + challenge_name_ + "（用时 " + std::to_string(board_.GetMoveCount()) + " 步）",
                        "重玩本关", [this](){RestartGame();},
                        "下一关", [this](){GoToNextChallenge();});
                }else{
                    ShowPopup(
                        "恭喜全部通关！",
                        "你已完成全部固定棋盘挑战，\n更多精彩关卡敬请期待～",
                        "重玩本关", [this](){RestartGame();},
                        "返回选关", [this](){ReturnToMenu();});
                }
            }else if(board_.IsChallengeFailed()){
                ShowPopup(
                    "挑战失败",
                    "步数已耗尽或无法继续移动，\n再试一次吧！",
                    "重新挑战", [this](){RestartGame();},
                    "返回选关", [this](){ReturnToMenu();});
            }
        }else{
            if(board_.IsGameOver()){
                ShowPopup(
                    "游戏结束",
                    "最终分数：" + std::to_string(board_.GetScore()) +
                        "\n最大方块：" + std::to_string(board_.GetMaxTile()) +
                        "（已写入排行榜）",
                    "重新开始", [this](){RestartGame();},
                    "返回菜单", [this](){ReturnToMenu();});
            }else if(board_.HasReached2048() && !has_shown_2048_popup_){
                has_shown_2048_popup_ = true;
                ShowPopup(
                    "恭喜达成 2048！",
                    "当前分数：" + std::to_string(board_.GetScore()) + "\n是否继续挑战更高分？",
                    "继续挑战", [this](){HidePopup();},
                    "结束结算", [this](){
                        if(!score_recorded_){
                            game2048::SaveManager save_manager(FileUtils::getInstance()->getWritablePath());
                            save_manager.AddLeaderboardScore(board_.GetScore(), board_.GetMaxTile(), board_.GetBoardSize());
                            save_manager.ClearSavedClassicGame();
                            score_recorded_ = true;
                        }
                        ReturnToMenu();
                    });
            }
        }
    }
}

/***********************************************************
函数名称：GameScene::RestartGame
函数功能：重新开始一局游戏
参数说明：无
实现方法：先关闭当前弹窗，再让 board_.Reset()并清空旧的本地存档，
         最后调用 RefreshUI() 把新棋盘画到屏幕上
***********************************************************/

void GameScene::RestartGame(){
    HidePopup();
    board_.Reset();
    score_recorded_ = false;
    has_shown_2048_popup_ = false;
    if(!board_.IsChallengeMode()){
        game2048::SaveManager save_manager(FileUtils::getInstance()->getWritablePath());
        save_manager.ClearSavedClassicGame();
    }
    RefreshUI();
}

/***********************************************************
函数名称：GameScene::ReturnToMenu
函数功能：从游戏界面返回主菜单
参数说明：无
实现方法：调用导演的 replaceScene()，配合 0.25 秒的淡入淡出动画切换回 MenuScene 主菜单场景
***********************************************************/

void GameScene::ReturnToMenu(){
    if(board_.IsChallengeMode()){
        Director::getInstance()->replaceScene(TransitionFade::create(0.25f, ChallengeSelectScene::CreateScene()));
        return;
    }
    Director::getInstance()->replaceScene(TransitionFade::create(0.25f, MenuScene::CreateScene()));
}

/***********************************************************
函数名称：GameScene::GoToNextChallenge
函数功能：点击通关后的“下一关”按钮，进入下一关或给出全通关敬请期待提示
参数说明：无
实现方法：查询总关卡数；如果当前不是最后一关，就淡入切换到下一关的挑战场景；
        如果已经打通全部关卡，就在提示栏显示“恭喜全部通关！更多精彩关卡敬请期待～”
***********************************************************/

void GameScene::GoToNextChallenge(){
    const int total_levels = static_cast<int>(game2048::GetPresetChallengeLevels().size());
    if(level_ + 1 < total_levels){
        Director::getInstance()->replaceScene(TransitionFade::create(0.25f, GameScene::createChallengeScene(level_ + 1)));
    }else{
        game_status_label_->setString("恭喜全部通关！更多精彩关卡敬请期待～");
    }
}

/***********************************************************
函数名称：GameScene::InitUI
函数功能：搭建游戏界面的所有静态控件，并算好棋盘和每个格子的位置
参数说明：无
实现方法：先获取窗口大小和左下角起点，铺上暖米白背景，再依次放好左上角“2048”标题、
         右上角分数牌、“返回菜单”和“重新开始”按钮、棋盘上方状态提示栏；
         接着按当前棋盘边长动态算出每个格子的像素边长，挂好画棋盘用的 DrawNode 画板，
         并在每个格子中心预先摆好空白数字文字
***********************************************************/

void GameScene::InitUI(){
    //获取屏幕窗口大小和左下角的起点坐标
    const Size visible_size = Director::getInstance()->getVisibleSize();
    const Vec2 origin = Director::getInstance()->getVisibleOrigin();

    //背景放在第0层也就是最底层
    auto* background = LayerColor::create(Color4B(30, 34, 42, 255));
    addChild(background, 0);

    //左上角主标题 2048 放在第2层
    auto* title_label = Label::createWithSystemFont("2048", "PingFang SC", 56);
    title_label->setTextColor(Color4B(229, 233, 240, 255));
    title_label->setAnchorPoint(Vec2(0.0f, 0.5f));
    title_label->setPosition(Vec2(origin.x + 30.0f, origin.y + visible_size.height - 65.0f));
    addChild(title_label, 2);

    //右上角分数牌放在第2层，靠右对齐
    score_label_ = Label::createWithSystemFont("当前分数：0", "PingFang SC", 24);
    score_label_->setTextColor(Color4B(229, 233, 240, 255));
    score_label_->setAnchorPoint(Vec2(1.0f, 0.5f));
    score_label_->setPosition(Vec2(origin.x + visible_size.width - 30.0f, origin.y + visible_size.height - 55.0f));
    addChild(score_label_, 2);

    //右上角“返回菜单”和“重新开始”两个文字按钮并排放在第2层
    auto* return_label = Label::createWithSystemFont("返回菜单", "PingFang SC", 20);
    return_label->setTextColor(Color4B(154, 165, 184, 255));

    auto* return_item = MenuItemLabel::create(return_label, [this](Ref*){
        ReturnToMenu();
    });
    return_item->setAnchorPoint(Vec2(1.0f, 0.5f));
    return_item->setPosition(Vec2(origin.x + visible_size.width - 130.0f, origin.y + visible_size.height - 95.0f));

    auto* restart_label = Label::createWithSystemFont("重新开始", "PingFang SC", 20);
    restart_label->setTextColor(Color4B(154, 165, 184, 255));

    auto* restart_item = MenuItemLabel::create(restart_label, [this](Ref*){
        RestartGame();
    });
    restart_item->setAnchorPoint(Vec2(1.0f, 0.5f));
    restart_item->setPosition(Vec2(origin.x + visible_size.width - 30.0f, origin.y + visible_size.height - 95.0f));

    auto* menu = Menu::create(return_item, restart_item, nullptr);
    menu->setPosition(Vec2::ZERO);
    addChild(menu, 2);

    //棋盘上方的状态提示文字居中放在第2层
    game_status_label_ = Label::createWithSystemFont("", "PingFang SC", 18);
    game_status_label_->setTextColor(Color4B(154, 165, 184, 255));
    game_status_label_->setPosition(Vec2(origin.x + visible_size.width * 0.5f, origin.y + visible_size.height - 150.0f));
    addChild(game_status_label_, 2);

    //按当前棋盘边长，动态算出棋盘起点坐标和每个格子的像素边长
    const int n = board_.GetBoardSize();
    board_side_length_ = 420.0f;
    cell_gap_ = (n >= 7) ? 4.0f : ((n >= 5) ? 8.0f : 10.0f);
    cell_side_length_ = (board_side_length_ - cell_gap_ * static_cast<float>(n + 1)) / static_cast<float>(n);
    board_origin_ = Vec2(origin.x + (visible_size.width - board_side_length_) * 0.5f, origin.y + 90.0f);

    //第1层放置用来画棋盘底框和彩色方块的画板
    board_draw_node_ = DrawNode::create();
    addChild(board_draw_node_, 1);

    //提前在每个格子正中心放好空白数字文字，放在第2层盖在方块上面
    const std::size_t n_size = static_cast<std::size_t>(n);
    tile_labels_.assign(n_size, std::vector<Label*>(n_size, nullptr));

    for(std::size_t row = 0; row < n_size; row++){
        for(std::size_t col = 0; col < n_size; col++){
            const float left_x = board_origin_.x + cell_gap_ + static_cast<float>(col) * (cell_side_length_ + cell_gap_);
            const float bottom_y = board_origin_.y + cell_gap_ + static_cast<float>(n_size - 1 - row) * (cell_side_length_ + cell_gap_);

            auto* cell_label = Label::createWithSystemFont("", "PingFang SC", cell_side_length_ * 0.42f);
            cell_label->setPosition(Vec2(left_x + cell_side_length_ * 0.5f, bottom_y + cell_side_length_ * 0.5f));
            addChild(cell_label, 2);
            tile_labels_[row][col] = cell_label;
        }
    }
    // 9. 挑战模式通关后显示的“下一关”按钮（默认隐藏）
    const float next_w = 180.0f;
    const float next_h = 44.0f;
    const float next_x = origin.x + visible_size.width * 0.5f;
    const float next_y = origin.y + 45.0f;

    next_level_bg_ = DrawNode::create();
    next_level_bg_->drawSolidRect(Vec2(next_x - next_w * 0.5f, next_y - next_h * 0.5f),
    Vec2(next_x + next_w * 0.5f, next_y + next_h * 0.5f),
    Color4F(54.0f / 255.0f, 179.0f / 255.0f, 126.0f / 255.0f, 1.0f));
    next_level_bg_->setVisible(false);
    addChild(next_level_bg_, 1);

    auto* next_label = Label::createWithSystemFont("下一关", "PingFang SC", 20);
    next_label->setTextColor(Color4B(249, 246, 242, 255));
    next_level_item_ = MenuItemLabel::create(next_label, [this](Ref*){GoToNextChallenge();});
    next_level_item_->setContentSize(Size(next_w, next_h));
    next_label->setAnchorPoint(Vec2(0.5f, 0.5f));
    next_label->setPosition(Vec2(next_w * 0.5f, next_h * 0.5f));
    next_level_item_->setPosition(Vec2(next_x, next_y));
    next_level_item_->setVisible(false);

    auto* next_menu = Menu::create(next_level_item_, nullptr);
    next_menu->setPosition(Vec2::ZERO);
    addChild(next_menu, 2);
}

/***********************************************************
函数名称：GameScene::RefreshUI
函数功能：根据最新棋盘数据，重画棋盘方块、更新数字、分数和中文状态提示
参数说明：无
实现方法：先清空画板并重画棋盘棕灰色大底框；再双重循环遍历每个格子，
         按数字查色画出对应彩色方块并更新居中文字（空格清空文字，
         大数字适当缩小字号防止撑出格子）；最后刷新顶部当前分数，
         并根据游戏结束或达成 2048 的状态更新提示语
***********************************************************/

void GameScene::RefreshUI(){
    const auto& cells = board_.GetCells();
    const std::size_t n = static_cast<std::size_t>(board_.GetBoardSize());

    board_draw_node_->clear();
    const Vec2 board_top_right(board_origin_.x + board_side_length_, board_origin_.y + board_side_length_);
    board_draw_node_->drawSolidRect(board_origin_, board_top_right, Color4F(44.0f / 255.0f, 50.0f / 255.0f, 61.0f / 255.0f, 1.0f));

    for(std::size_t row = 0; row < n; row++){
        for(std::size_t col = 0; col < n; col++){
            const int value = cells[row][col];
            const float left_x = board_origin_.x + cell_gap_ + static_cast<float>(col) * (cell_side_length_ + cell_gap_);
            const float bottom_y = board_origin_.y + cell_gap_ + static_cast<float>(n - 1 - row) * (cell_side_length_ + cell_gap_);

            const Vec2 bottom_left(left_x, bottom_y);
            const Vec2 top_right(left_x + cell_side_length_, bottom_y + cell_side_length_);
            board_draw_node_->drawSolidRect(bottom_left, top_right, GetCellColor(value));

            Label* cell_label = tile_labels_[row][col];
            if(value == 0){
                cell_label->setString("");
            }else{
                cell_label->setString(std::to_string(value));
                cell_label->setTextColor(GetTextColor(value));

                float font_scale = 0.42f;
                if(value >= 1000){
                    font_scale = 0.28f;
                }else if(value >= 100){
                    font_scale = 0.35f;
                }
                cell_label->setSystemFontSize(cell_side_length_ * font_scale);
            }
        }
    }
    if(board_.IsChallengeMode()){
        score_label_->setString("目标：" + std::to_string(board_.GetTargetNumber()) + "  剩余：" + std::to_string(board_.GetRemainingMoves()) + "步");

        const bool show_next = board_.IsChallengeWon();
        next_level_bg_->setVisible(show_next);
        next_level_item_->setVisible(show_next);

        if(board_.IsChallengeWon()){
            game_status_label_->setString(challenge_name_ + " 通关成功！");
        }else if(board_.IsChallengeFailed()){
            game_status_label_->setString("挑战失败！按 R 键或点“重新开始”再试");
        }else{
            game_status_label_->setString(challenge_name_ + "（方向键/WASD 移动）");
        }
    }else{
        next_level_bg_->setVisible(false);
        next_level_item_->setVisible(false);
        score_label_->setString("当前分数：" + std::to_string(board_.GetScore()));

        if(board_.IsGameOver()){
            game_status_label_->setString("游戏结束！按 R 键或点击“重新开始”再来一局");
        }else if(board_.HasReached2048()){
            game_status_label_->setString("恭喜达成 2048！可继续挑战更高分（R 键重开）");
        }else{
            game_status_label_->setString("方向键 / WASD 移动方块，按 R 键重新开始");
        }
    }
}

Color4F GameScene::GetCellColor(int value){
    switch(value){
        case 0:
            return Color4F(59.0f / 255.0f, 66.0f / 255.0f, 82.0f / 255.0f, 1.0f);
        case 2:
            return Color4F(67.0f / 255.0f, 76.0f / 255.0f, 94.0f / 255.0f, 1.0f);
        case 4:
            return Color4F(76.0f / 255.0f, 91.0f / 255.0f, 115.0f / 255.0f, 1.0f);
        case 8:
            return Color4F(59.0f / 255.0f, 130.0f / 255.0f, 196.0f / 255.0f, 1.0f);
        case 16:
            return Color4F(92.0f / 255.0f, 107.0f / 255.0f, 192.0f / 255.0f, 1.0f);
        case 32:
            return Color4F(126.0f / 255.0f, 87.0f / 255.0f, 194.0f / 255.0f, 1.0f);
        case 64:
            return Color4F(216.0f / 255.0f, 92.0f / 255.0f, 106.0f / 255.0f, 1.0f);
        case 128:
            return Color4F(230.0f / 255.0f, 149.0f / 255.0f, 76.0f / 255.0f, 1.0f);
        case 256:
            return Color4F(224.0f / 255.0f, 168.0f / 255.0f, 59.0f / 255.0f, 1.0f);
        case 512:
            return Color4F(47.0f / 255.0f, 166.0f / 255.0f, 143.0f / 255.0f, 1.0f);
        case 1024:
            return Color4F(43.0f / 255.0f, 144.0f / 255.0f, 217.0f / 255.0f, 1.0f);
        case 2048:
            return Color4F(242.0f / 255.0f, 201.0f / 255.0f, 76.0f / 255.0f, 1.0f);
        default:
            return Color4F(255.0f / 255.0f, 107.0f / 255.0f, 107.0f / 255.0f, 1.0f);
    }
}

Color4B GameScene::GetTextColor(int value){
    if(value == 2048){
        return Color4B(30, 34, 42, 255);
    }
    return Color4B(248, 250, 252, 255);
}

/***********************************************************
函数名称：GameScene::HidePopup
函数功能：关闭并销毁当前显示的通用弹窗
参数说明：无
实现方法：如果 popup_layer_ 存在，就把它从场景中移除并把指针置空
***********************************************************/

void GameScene::HidePopup(){
    if(popup_layer_ != nullptr){
        popup_layer_->removeFromParent();
        popup_layer_ = nullptr;
    }
}

/***********************************************************
函数名称：GameScene::ShowPopup
函数功能：在屏幕正中央弹出带半透明遮罩和双按钮的中文提示弹窗
参数说明：title - 弹窗标题；message - 正文提示内容；
        left_text / left_cb - 左侧按钮文字与点击回调；
        right_text / right_cb - 右侧按钮文字与点击回调
实现方法：先关闭旧弹窗，再在最顶层（第 10 层）挂一个遮罩吞掉底层点击，
        画好居中暖米白卡片、标题、正文及左右两个按钮，点击后触发对应回调
***********************************************************/

void GameScene::ShowPopup(const std::string& title, const std::string& message,
                          const std::string& left_text,
                          const std::function<void()>& left_cb,
                          const std::string& right_text,
                          const std::function<void()>& right_cb){
    HidePopup();

    const Size visible_size = Director::getInstance()->getVisibleSize();
    const Vec2 origin = Director::getInstance()->getVisibleOrigin();
    const float center_x = origin.x + visible_size.width * 0.5f;
    const float center_y = origin.y + visible_size.height * 0.5f;

    popup_layer_ = Node::create();
    addChild(popup_layer_, 10);

    auto* mask = LayerColor::create(Color4B(0, 0, 0, 140));
    popup_layer_->addChild(mask, 0);
    auto* touch_blocker = EventListenerTouchOneByOne::create();
    touch_blocker->setSwallowTouches(true);
    touch_blocker->onTouchBegan = [](Touch*, Event*){return true;};
    _eventDispatcher->addEventListenerWithSceneGraphPriority(touch_blocker, mask);

    const float card_w = 360.0f;
    const float card_h = 240.0f;
    auto* draw_node = DrawNode::create();
    draw_node->drawSolidRect(
        Vec2(center_x - card_w * 0.5f - 2.0f, center_y - card_h * 0.5f - 2.0f),
        Vec2(center_x + card_w * 0.5f + 2.0f, center_y + card_h * 0.5f + 2.0f),
        Color4F(67.0f / 255.0f, 76.0f / 255.0f, 94.0f / 255.0f, 1.0f));
    draw_node->drawSolidRect(
        Vec2(center_x - card_w * 0.5f, center_y - card_h * 0.5f),
        Vec2(center_x + card_w * 0.5f, center_y + card_h * 0.5f),
        Color4F(37.0f / 255.0f, 43.0f / 255.0f, 54.0f / 255.0f, 1.0f));
    popup_layer_->addChild(draw_node, 1);

    auto* title_label = Label::createWithSystemFont(title, "PingFang SC", 28);
    title_label->setTextColor(Color4B(229, 233, 240, 255));
    title_label->setPosition(Vec2(center_x, center_y + 72.0f));
    popup_layer_->addChild(title_label, 2);

    auto* msg_label = Label::createWithSystemFont(message, "PingFang SC", 18);
    msg_label->setAlignment(TextHAlignment::CENTER);
    msg_label->setTextColor(Color4B(154, 165, 184, 255));
    msg_label->setPosition(Vec2(center_x, center_y + 8.0f));
    popup_layer_->addChild(msg_label, 2);

    const float btn_w = 136.0f;
    const float btn_h = 46.0f;
    const float btn_y = center_y - 68.0f;
    const float left_x = center_x - 82.0f;
    const float right_x = center_x + 82.0f;

    draw_node->drawSolidRect(
        Vec2(left_x - btn_w * 0.5f, btn_y - btn_h * 0.5f),
        Vec2(left_x + btn_w * 0.5f, btn_y + btn_h * 0.5f),
        Color4F(76.0f / 255.0f, 154.0f / 255.0f, 255.0f / 255.0f, 1.0f));
    draw_node->drawSolidRect(
        Vec2(right_x - btn_w * 0.5f, btn_y - btn_h * 0.5f),
        Vec2(right_x + btn_w * 0.5f, btn_y + btn_h * 0.5f),
        Color4F(54.0f / 255.0f, 179.0f / 255.0f, 126.0f / 255.0f, 1.0f));

    auto* left_label = Label::createWithSystemFont(left_text, "PingFang SC", 19);
    left_label->setTextColor(Color4B(248, 250, 252, 255));
    auto* left_item = MenuItemLabel::create(left_label, [left_cb](Ref*){left_cb();});
    left_item->setContentSize(Size(btn_w, btn_h));
    left_label->setAnchorPoint(Vec2(0.5f, 0.5f));
    left_label->setPosition(Vec2(btn_w * 0.5f, btn_h * 0.5f));
    left_item->setPosition(Vec2(left_x, btn_y));

    auto* right_label = Label::createWithSystemFont(right_text, "PingFang SC", 19);
    right_label->setTextColor(Color4B(248, 250, 252, 255));
    auto* right_item = MenuItemLabel::create(right_label, [right_cb](Ref*){right_cb();});
    right_item->setContentSize(Size(btn_w, btn_h));
    right_label->setAnchorPoint(Vec2(0.5f, 0.5f));
    right_label->setPosition(Vec2(btn_w * 0.5f, btn_h * 0.5f));
    right_item->setPosition(Vec2(right_x, btn_y));

    auto* popup_menu = Menu::create(left_item, right_item, nullptr);
    popup_menu->setPosition(Vec2::ZERO);
    popup_layer_->addChild(popup_menu, 2);
}
