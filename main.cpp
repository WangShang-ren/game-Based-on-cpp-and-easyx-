
#include <graphics.h>
#include <windows.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>
#include <mmsystem.h>
//这个头文件包含了Windows多媒体系统的函数和常量定义，用于处理音频、视频、计时器等多媒体功能。它提供了对多媒体设备的访问和控制接口，使得程序可以播放音频文件、控制音量、设置定时器等。


#pragma comment(lib, "winmm.lib")//这里是一个编译指令，告诉编译器在链接阶段需要链接winmm.lib库，这个库提供了Windows多媒体API的实现，包括音频播放、计时器等功能。
//这个代码片段是一个C++游戏的主程序文件，包含了游戏的主要逻辑和循环。它使用了EasyX图形库和Windows API来创建图形界面和处理用户输入。代码中定义了游戏的各种状态、角色属性、策略和被动技能，并实现了游戏的主循环，包括处理鼠标和键盘事件、更新物理状态、碰撞检测以及渲染游戏界面。
#include "GameConfig.h"
#include "Physics.h"
#include "ResourceManager.h"
#include "UIManager.h"
#include "ItemManager.h"

int SCREEN_W = 0;
int SCREEN_H = 0;
float SCALE = 1.0f;
//基本常量
const wchar_t* CHAR_NAMES[CHAR_COUNT] = { L"Bubble", L"Red Seal", L"Strong Seal", L"Tran", L"Yell", L"Double" };
const int CHAR_HP[CHAR_COUNT] = { 50, 40, 60, 45, 55, 42 };
const int CHAR_DMG[CHAR_COUNT] = { 8, 10, 6, 9, 7, 12 };
const CharPassive CHAR_PASSIVE[CHAR_COUNT] = { PASSIVE_SHIELD_REDUCE, PASSIVE_DOUBLE_DAMAGE_STOP, PASSIVE_ALLY_HEAL, PASSIVE_PENETRATE, PASSIVE_KNOCKBACK, PASSIVE_DOUBLE_SHOT };
const wchar_t* CHAR_BMP[CHAR_COUNT] = { L"bubble.bmp", L"red_seal.bmp", L"strong_seal.bmp", L"tran.bmp", L"yell.bmp", L"double.bmp" };
const int STRATEGY_COSTS[5] = { 1, 2, 3, 3, 4 };
const StrategyDef STRATEGIES[5] = {
    {L"以逸待劳", L"回合内不撞击敌方，下回合获得不可叠加的3点护盾"},
    {L"以战养战", L"撞击敌方角色后恢复自身2点血量"},
    {L"岿然不动", L"下回合获得6点护盾且无法移动，+2金币、+5血量"},
    {L"趁胜追击", L"下回合每次撞击伤害翻倍"},
    {L"经济封锁", L"对方撞击自身不能获得金币，持续3回合"}
};

static bool IsPointOnPlayer(int x, int y, const Player& player) {
	// 判断给定的点是否在玩家的范围内。通过计算点与玩家中心的距离平方，判断是否小于等于玩家半径加上一个偏移值的平方，从而确定点是否在玩家的范围内。
    const float dx = x - player.x;
    const float dy = y - player.y;
    const float hitRadius = player.radius + SF(20.0f);
    return dx * dx + dy * dy <= hitRadius * hitRadius;
}

// Team 0 uses slots 0-1, team 1 uses slots 2-3.
//这里定义了一个函数，用于根据团队编号返回该团队的起始索引。团队0使用索引0和1，团队1使用索引2和3。
static int TeamStart(int team) { return team == 0 ? 0 : 2; }
static bool IsTeamAlive(const Player players[PLAYER_COUNT], int team) { return players[TeamStart(team)].hp > 0 || players[TeamStart(team) + 1].hp > 0; }
static int FirstAliveEnemy(const Player players[PLAYER_COUNT], int team) { int start = TeamStart(1 - team); return players[start].hp > 0 ? start : start + 1; }

int main() {
//
    SCREEN_W = GetSystemMetrics(SM_CXSCREEN);
    SCREEN_H = GetSystemMetrics(SM_CYSCREEN);
    SCALE = (SCREEN_W / 1920.0f + SCREEN_H / 1080.0f) * 0.5f;
    initgraph(SCREEN_W, SCREEN_H);
    SetStretchBltMode(GetImageHDC(NULL), HALFTONE);
    srand((unsigned)time(NULL));
    mciSendString(L"open \"bk_music.mp3\" alias bgm", NULL, 0, NULL);
    mciSendString(L"play bgm repeat", NULL, 0, NULL);
    BeginBatchDraw();

    UIManager ui;
    ItemManager itemManager;
    ProcessedImage previews[CHAR_COUNT];
    Player players[PLAYER_COUNT];
    PhysicsResult physicsResult = {};
    GameState state = MENU;
    int currentPlayer = 0;
    int currentTeam = 0;
    int selectedCount[2] = { 0, 0 };
    int winner = -1;
    bool firstTurn = true;
    bool aiming = false;
    bool mouseDown = false;
    bool launched = false;
    int stillFrames = 0;
    float aimX = 0, aimY = 0;
    float dragX = 0, dragY = 0;
    int mouseX = 0, mouseY = 0;
    
    while (true) {
		//这里是游戏的主循环，处理用户输入、游戏逻辑更新和渲染。
        // 根据当前的游戏状态，处理鼠标点击、移动和释放事件，以及键盘按键事件。根据不同的状态，执行相应的操作，如角色选择、策略选择、瞄准发射等。
        // 同时，更新物理状态、碰撞检测和游戏胜负判断。最后，清除屏幕并绘制当前游戏状态的图形界面。
        ExMessage message;
        while (peekmessage(&message, EX_MOUSE | EX_KEY)) {
			//这里是处理鼠标和键盘事件的逻辑。
            //根据不同的游戏状态，处理鼠标点击、移动和释放事件，以及键盘按键事件。根据不同的状态，执行相应的操作，如角色选择、策略选择、瞄准发射等。
            mouseX = message.x; mouseY = message.y;
            if (message.message == WM_LBUTTONDOWN) {
                mouseDown = true;
                if (state == MENU) {
					//根据鼠标点击的位置，判断用户是否点击了开始游戏、查看画廊或退出游戏的按钮，并执行相应的操作。
                    if (ui.IsMenuStart(mouseX, mouseY)) { for (int i = 0; i < CHAR_COUNT; ++i) ResourceManager::LoadTransparentBmp(previews[i], CHAR_BMP[i]); selectedCount[0] = selectedCount[1] = 0; state = CHAR_SELECT_P1; }
                    else if (ui.IsMenuGallery(mouseX, mouseY)) { for (int i = 0; i < CHAR_COUNT; ++i) ResourceManager::LoadTransparentBmp(previews[i], CHAR_BMP[i]); state = GALLERY; }
                    else if (ui.IsMenuQuit(mouseX, mouseY)) { mciSendString(L"close bgm", NULL, 0, NULL); EndBatchDraw(); closegraph(); return 0; }
                }
                else if (state == CHAR_SELECT_P1 || state == CHAR_SELECT_P2) {
					//这里是处理角色选择的逻辑。根据鼠标点击的位置，判断用户是否选择了一个角色，并将其初始化到相应的玩家槽中。
                    // 如果当前团队已经选择了两个角色，则切换到下一个团队的角色选择状态。
                    int character = ui.HitCharacterButton(mouseX, mouseY);
                    if (character >= 0) {
                        if (state == CHAR_SELECT_P1) {
                            int slot = selectedCount[0]++;
                            players[slot].Initialize((CharType)character, SCREEN_W * 0.25f, SCREEN_H * (slot == 0 ? 0.40f : 0.62f));
                            if (selectedCount[0] >= 2) state = CHAR_SELECT_P2;
                        }
                        else {
                            int slot = 2 + selectedCount[1]++;
                            players[slot].Initialize((CharType)character, SCREEN_W * 0.70f, SCREEN_H * (slot == 2 ? 0.40f : 0.62f));
                            if (selectedCount[1] >= 2) { currentTeam = 0; currentPlayer = 0; firstTurn = true; itemManager.SpawnIfNeeded(players); state = OPERATOR_SELECT; }
                        }
                    }
                }
                else if (state == GALLERY) { if (ui.IsGalleryBack(mouseX, mouseY)) state = MENU; }
				//这里是处理操作员选择、策略选择和瞄准发射的逻辑。根据鼠标点击的位置，判断用户是否选择了操作员、策略或开始瞄准发射，并执行相应的操作。
                else if (state == OPERATOR_SELECT) {
                    int start = TeamStart(currentTeam);
                    for (int i = start; i < start + 2; ++i) if (players[i].hp > 0 && IsPointOnPlayer(mouseX, mouseY, players[i])) { currentPlayer = i; players[currentPlayer].ApplyTurnStartEffects(); state = players[currentPlayer].cannotMove ? MOVING : (firstTurn ? AIMING : STRATEGY_SELECT); if (firstTurn) firstTurn = false; }
                }
                else if (state == STRATEGY_SELECT) {
                    int strategy = ui.HitStrategyButton(mouseX, mouseY);
                    if (strategy >= 0 && players[currentPlayer].CanBuyStrategy((StrategyType)strategy)) { players[currentPlayer].ApplyStrategy((StrategyType)strategy); state = players[currentPlayer].cannotMove ? MOVING : AIMING; }
                    else if (ui.IsStrategySkip(mouseX, mouseY)) state = players[currentPlayer].cannotMove ? MOVING : AIMING;
                }
                else if (state == AIMING && IsPointOnPlayer(mouseX, mouseY, players[currentPlayer])) { aiming = true; aimX = (float)mouseX; aimY = (float)mouseY; dragX = dragY = 0.0f; }
                else if (state == GAME_OVER && ui.IsGameOverBack(mouseX, mouseY)) { state = MENU; winner = -1; }
            }
            else if (message.message == WM_MOUSEMOVE && aiming && mouseDown) { dragX = message.x - aimX; dragY = message.y - aimY; }
            else if (message.message == WM_LBUTTONUP) {
                mouseDown = false;
                if (state == AIMING && aiming) {
                    if (sqrtf(dragX * dragX + dragY * dragY) > SF(5.0f)) { Physics::ApplyLaunch(players[currentPlayer], dragX, dragY); players[currentPlayer].ConsumeShot(); launched = true; stillFrames = 0; state = MOVING; }
                    aiming = false;
                }
            }
            else if (message.message == WM_KEYDOWN && message.vkcode == VK_ESCAPE && state == GALLERY) state = MENU;
        }

        if (state == MOVING) {
			//这里是处理角色移动和碰撞检测的逻辑。当角色无法移动且尚未发射时，设置发射状态为true，并重置静止帧计数器。
            // 否则，如果已经发射，则更新所有角色的物理状态，并尝试收集物品、反弹和触发陷阱。检查所有角色是否停止移动，如果全部停止，则增加静止帧计数器，否则重置为0。
            if (players[currentPlayer].cannotMove && !launched) {
                launched = true;
                stillFrames = STOP_FRAMES;
            }
            else if (launched) {
				//这里是处理角色移动和碰撞检测的逻辑。当角色无法移动且尚未发射时，设置发射状态为true，并重置静止帧计数器。
                Physics::UpdateAll(players, PLAYER_COUNT, currentPlayer, physicsResult);
                for (int i = 0; i < PLAYER_COUNT; ++i) { itemManager.TryCollect(players[i]); itemManager.TryBounce(players[i]); itemManager.TryTriggerTrap(players[i]); }
                bool allStopped = true;
                for (int i = 0; i < PLAYER_COUNT; ++i) {
                    if (players[i].hp > 0 && !Physics::IsStopped(players[i])) allStopped = false;
                }
                if (allStopped) ++stillFrames; else stillFrames = 0;
            }
            if (launched && stillFrames >= STOP_FRAMES) {
				//这里是处理回合结束和胜负判断的逻辑。当角色发射后且静止帧计数器达到停止帧数时，处理当前玩家的回合结束效果，增加金币，并检查是否有团队获胜。
                // 如果有团队获胜，则设置游戏状态为GAME_OVER，否则切换到下一个团队的操作员选择状态。
                Player& active = players[currentPlayer];
                if (active.HasShotsRemaining()) {
                    launched = false;
                    stillFrames = 0;
                    state = AIMING;
                    continue;
                }
                active.ResolveTurnEnd(physicsResult.hitEnemy);
                if (active.coins < INTEREST_GOLD_LIMIT) active.AddGold(1);
                const int enemyStart = TeamStart(1 - currentTeam);
                const bool blockedByEnemy = players[enemyStart].economicBlockadeActive || players[enemyStart + 1].economicBlockadeActive;
                if (physicsResult.collisionCount > 1 && !blockedByEnemy) active.AddGold(physicsResult.collisionCount - 1);
                if (physicsResult.collisionCount >= 2) active.AddGold(1);
                if (physicsResult.hitLeftWall) active.AddGold(1);
                itemManager.OnTurnEnd();
                if (!IsTeamAlive(players, 0) || !IsTeamAlive(players, 1)) { winner = IsTeamAlive(players, 0) ? 0 : 1; state = GAME_OVER; }
				//这里是处理回合结束和胜负判断的逻辑。
                // 当角色发射后且静止帧计数器达到停止帧数时，处理当前玩家的回合结束效果，增加金币，并检查是否有团队获胜。
                else { currentTeam = 1 - currentTeam; launched = false; stillFrames = 0; physicsResult = {}; itemManager.SpawnIfNeeded(players); state = OPERATOR_SELECT; }
            }
        }

        cleardevice();
		//清理屏幕并绘制当前游戏状态的图形界面。
        // 根据不同的游戏状态，调用相应的UI绘制函数，如菜单、角色选择、画廊、游戏池、HUD等。同时，更新每个玩家的旋转角度，并绘制玩家的团队环和角色图像。
        for (int i = 0; i < PLAYER_COUNT; ++i) players[i].UpdateRotation();
        if (state == MENU) ui.DrawMenu();
        else if (state == CHAR_SELECT_P1) ui.DrawCharacterSelect(0, previews);
        else if (state == CHAR_SELECT_P2) ui.DrawCharacterSelect(1, previews);
        else if (state == GALLERY) ui.DrawGallery(previews);
        else {
            ui.DrawPool(); itemManager.Draw(); for (int i = 0; i < PLAYER_COUNT; ++i) players[i].DrawTeamRing(i < 2 ? 0 : 1); for (int i = 0; i < PLAYER_COUNT; ++i) players[i].Draw(); ui.DrawHUD(players, currentPlayer, currentTeam);
            if (state == OPERATOR_SELECT) ui.DrawOperatorSelect(players, currentTeam);
            if (state == STRATEGY_SELECT) ui.DrawStrategySelect(players[currentPlayer], currentPlayer, mouseX, mouseY);
            else if (state == AIMING) {
                if (aiming) { setlinecolor(WHITE); line((int)players[currentPlayer].x, (int)players[currentPlayer].y, (int)aimX, (int)aimY); Physics::DrawPreview(players[currentPlayer], players[FirstAliveEnemy(players, currentTeam)], dragX, dragY); ui.DrawPowerBar(sqrtf(dragX * dragX + dragY * dragY)); }
                else { setbkmode(TRANSPARENT); settextcolor(RGB(255, 255, 200)); settextstyle(SY(24), 0, L"微软雅黑"); const wchar_t* hint = L"点击你的海豹并拖拽来瞄准发射"; outtextxy((SCREEN_W - textwidth(hint)) / 2, SCREEN_H - SY(60), hint); }
            }
            else if (state == GAME_OVER) ui.DrawGameOver(winner);
        }
        FlushBatchDraw();
        Sleep(16);
    }
}
