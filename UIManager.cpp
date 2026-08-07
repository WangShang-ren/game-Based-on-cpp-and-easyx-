#include "UIManager.h"
#include "GameConfig.h"
#include "ResourceManager.h"
#include <math.h>
//在主文件里具体实现函数，在头文件内定义
//这个文件主要负责游戏的用户界面(UI)绘制，包括菜单、角色选择、图鉴、游戏内HUD等。
// 它使用EasyX图形库进行绘制，并提供了一些辅助函数来处理按钮点击检测和绘制逻辑。
static bool pointInRect(int px, int py, int x, int y, int width, int height) {
    return px >= x && px <= x + width && py >= y && py <= y + height;
	// 这个函数用于检测一个点(px, py)是否在一个矩形区域内。矩形由左上角坐标(x, y)和宽度(width)及高度(height)定义。如果点在矩形内，返回true；否则返回false。
}

void UIManager::DrawButton(
    int x, int y, int width, int height, const wchar_t* text,
    COLORREF background, COLORREF foreground, bool disabled, bool hovered) const 
	//这个函数用于绘制一个按钮。它根据按钮的状态（禁用、悬停）设置不同的填充颜色和边框颜色，并在按钮中心绘制文本。
{

    COLORREF fill = disabled ? RGB(110, 40, 45) : background;
    COLORREF border = disabled ? RGB(180, 70, 70) : (hovered ? RGB(140, 230, 255) : RGB(100, 170, 240));
    setfillcolor(fill); setlinecolor(border); setlinestyle(PS_SOLID, hovered ? SY(3) : SY(1));
    fillrectangle(x, y, x + width, y + height);
    settextcolor(disabled ? RGB(210, 150, 150) : foreground); setbkmode(TRANSPARENT);
    settextstyle(SY(20), 0, L"微软雅黑");
    outtextxy(x + (width - textwidth(text)) / 2, y + (height - textheight(text)) / 2, text);
    setlinestyle(PS_SOLID, 1);
}

void UIManager::DrawMenu() const {
	//这里是绘制游戏主菜单的函数。
    // 它首先清理屏幕并设置背景颜色，然后在屏幕中央绘制游戏标题和三个按钮
    // （开始游戏、图鉴、退出游戏）。按钮的样式和位置根据屏幕尺寸进行调整，以确保在不同分辨率下显示良好。
    cleardevice(); setfillcolor(RGB(12, 48, 115)); solidrectangle(0, 0, SCREEN_W, SCREEN_H);
    setbkmode(TRANSPARENT); settextcolor(RGB(255, 255, 255)); settextstyle(SY(56), 0, L"微软雅黑");
    const wchar_t* title = L"豹豹碰碰大作战 V3";
    outtextxy((SCREEN_W - textwidth(title)) / 2, SY(150), title);
    const int width = SX(360), height = SY(80), x = (SCREEN_W - width) / 2;
    DrawButton(x, SY(350), width, height, L"开始游戏", RGB(32, 120, 220), WHITE);
    DrawButton(x, SY(460), width, height, L"图   鉴", RGB(32, 120, 220), WHITE);
    DrawButton(x, SY(570), width, height, L"退出游戏", RGB(32, 120, 220), WHITE);

void UIManager::DrawCharacterSelect(int selectingPlayer, const ProcessedImage previews[CHAR_COUNT]) const {
	//这个常函数用于绘制角色选择界面。清理屏幕并设置背景颜色，然后在屏幕顶部显示当前选择角色的玩家编号。
    cleardevice(); setfillcolor(RGB(12, 48, 115)); solidrectangle(0, 0, SCREEN_W, SCREEN_H);
    setbkmode(TRANSPARENT); settextcolor(WHITE); settextstyle(SY(40), 0, L"微软雅黑");
    wchar_t title[64]; swprintf_s(title, 64, L"玩家%d 选择角色", selectingPlayer + 1);
    outtextxy((SCREEN_W - textwidth(title)) / 2, SY(40), title);
    const int cardW = SX(285), cardH = SY(390), gap = SX(28), startX = (SCREEN_W - 3 * cardW - 2 * gap) / 2;
    for (int i = 0; i < CHAR_COUNT; ++i) {
        const int row = i / 3, col = i % 3;
        const int x = startX + col * (cardW + gap), y = SY(105) + row * SY(420);
        setfillcolor(RGB(24, 83, 160)); setlinecolor(RGB(100, 180, 245)); fillrectangle(x, y, x + cardW, y + cardH);
        if (previews[i].loaded) {
            const int iw = previews[i].original.getwidth(), ih = previews[i].original.getheight();
            const float scale = SF(110.0f) / (float)(iw > ih ? iw : ih);
            const int w = (int)(iw * scale), h = (int)(ih * scale);
            ResourceManager::DrawTransparent(previews[i], x + (cardW - w) / 2, y + SY(30), w, h);
        }
        settextcolor(WHITE); settextstyle(SY(26), 0, L"微软雅黑"); outtextxy(x + (cardW - textwidth(CHAR_NAMES[i])) / 2, y + SY(160), CHAR_NAMES[i]);
        wchar_t stats[64]; settextstyle(SY(20), 0, L"微软雅黑");
        swprintf_s(stats, 64, L"血量: %d", CHAR_HP[i]); outtextxy(x + (cardW - textwidth(stats)) / 2, y + SY(205), stats);
        swprintf_s(stats, 64, L"伤害: %d/次", CHAR_DMG[i]); outtextxy(x + (cardW - textwidth(stats)) / 2, y + SY(235), stats);
        DrawButton(x + SX(35), y + SY(295), SX(215), SY(54), L"选择", RGB(35, 145, 75), WHITE);
    }
}

void UIManager::DrawGallery(const ProcessedImage previews[CHAR_COUNT]) const {
	//这个函数用于绘制游戏的图鉴界面。清理屏幕并设置背景颜色，然后在屏幕顶部显示“图鉴”标题和一个返回按钮。
    cleardevice(); 
    setfillcolor(RGB(12, 48, 115)); 
    solidrectangle(0, 0, SCREEN_W, SCREEN_H);
    //基础
    setbkmode(TRANSPARENT); settextcolor(WHITE); settextstyle(SY(40), 0, L"微软雅黑");
    outtextxy((SCREEN_W - textwidth(L"图   鉴")) / 2, SY(20), L"图   鉴");
    DrawButton(SCREEN_W - SX(180), SY(15), SX(150), SY(50), L"返回", RGB(180, 50, 50), WHITE);
    settextstyle(SY(30), 0, L"微软雅黑"); outtextxy(SX(60), SY(90), L"角色"); outtextxy(SX(800), SY(90), L"策略 (每次消耗2金币)");
    int y = SY(140);
    for (int i = 0; i < CHAR_COUNT; ++i) {
        setfillcolor(RGB(24, 83, 160)); setlinecolor(RGB(100, 180, 245)); fillrectangle(SX(60), y, SX(740), y + SY(180));
        if (previews[i].loaded) ResourceManager::DrawTransparent(previews[i], SX(80), y + SY(30), SY(120), SY(120));
        settextcolor(WHITE); settextstyle(SY(28), 0, L"微软雅黑"); outtextxy(SX(250), y + SY(20), CHAR_NAMES[i]);
        wchar_t text[64]; settextstyle(SY(22), 0, L"微软雅黑"); swprintf_s(text, 64, L"血量: %d   伤害: %d/次", CHAR_HP[i], CHAR_DMG[i]); outtextxy(SX(250), y + SY(70), text); y += SY(200);
    }
    y = SY(140);
    for (int i = 0; i < 5; ++i) {
        setfillcolor(RGB(24, 83, 160)); setlinecolor(RGB(100, 180, 245)); fillrectangle(SX(800), y, SCREEN_W - SX(60), y + SY(120));
        settextcolor(RGB(255, 220, 100)); settextstyle(SY(24), 0, L"微软雅黑"); outtextxy(SX(825), y + SY(12), STRATEGIES[i].name);
        settextcolor(RGB(220, 230, 240)); settextstyle(SY(19), 0, L"微软雅黑"); outtextxy(SX(825), y + SY(52), STRATEGIES[i].desc); y += SY(135);
    }
}

void UIManager::DrawPool() const {
	//这里绘制游戏的背景和岸边。首先清理屏幕并设置背景颜色，然后绘制水面上的网格线，最后绘制岸边的颜色和文字。
    setfillcolor(RGB(25, 105, 205)); solidrectangle(0, 0, SCREEN_W, SCREEN_H);
    for (int x = 0; x < SCREEN_W; x += SX(80)) for (int y = 0; y < SCREEN_H; y += SY(60)) { setlinecolor(RGB(50, 135, 230)); line(x, y, x + SX(20), y); }
    const int shore = SX(20); setfillcolor(RGB(180, 150, 100)); solidrectangle(0, 0, shore, SCREEN_H); setfillcolor(RGB(210, 185, 130)); solidrectangle(0, 0, shore / 2, SCREEN_H);
    settextcolor(RGB(255, 255, 200)); setbkmode(TRANSPARENT); settextstyle(SY(20), 0, L"微软雅黑"); outtextxy(SX(25), SCREEN_H / 2 - SY(12), L"岸"); outtextxy(SX(25), SCREEN_H / 2 + SY(18), L"边");
}

void UIManager::DrawHUD(const Player players[PLAYER_COUNT], int currentPlayer, int currentTeam) const {
	//这个函数用于绘制游戏的HUD（Head-Up Display，抬头显示）。它显示每个玩家的金币和护盾信息，并突出显示当前玩家。
	//为什么这些函数设置为const？因为它们不会修改UIManager对象的状态，只是绘制界面，所以将其
    setbkmode(TRANSPARENT);
    for (int i = 0; i < PLAYER_COUNT; ++i) {
        const int team = i < 2 ? 0 : 1;
        const int member = i % 2;
        const int x = team == 0 ? SX(20) : SCREEN_W - SX(420), y = SY(20) + member * SY(108), w = SX(400), h = SY(100);
        setfillcolor(RGB(35, 65, 105)); setlinecolor(i == currentPlayer ? RGB(255, 230, 90) : WHITE); fillrectangle(x, y, x + w, y + h);
        wchar_t text[128]; settextcolor(WHITE); settextstyle(SY(20), 0, L"微软雅黑"); swprintf_s(text, 128, L"P%d %s", i + 1, CHAR_NAMES[players[i].type]); outtextxy(x + SX(10), y + SY(5), text);
        settextstyle(SY(18), 0, L"微软雅黑"); swprintf_s(text, 128, L"金币: %d   护盾: %d", players[i].coins, players[i].shield); outtextxy(x + SX(10), y + SY(42), text);
    }
    wchar_t turn[64]; settextcolor(RGB(255, 255, 100)); settextstyle(SY(24), 0, L"微软雅黑"); swprintf_s(turn, 64, L"当前回合: 队伍%d", currentTeam + 1); outtextxy((SCREEN_W - textwidth(turn)) / 2, SY(10), turn);
}

void UIManager::DrawOperatorSelect(const Player players[PLAYER_COUNT], int currentTeam) const {
	//这个函数用于绘制操作员选择界面。它显示一个弹出窗口，提示当前队伍选择一个角色进行操作。
    const int popupW = SX(680), popupH = SY(150), x = (SCREEN_W - popupW) / 2, y = SY(170);
    setfillcolor(RGB(0, 28, 68)); setlinecolor(RGB(130, 220, 255)); fillroundrect(x, y, x + popupW, y + popupH, SX(24), SY(24));
    wchar_t text[80]; swprintf_s(text, 80, L"队伍%d：点击一个角色行动", currentTeam + 1);
    setbkmode(TRANSPARENT); settextcolor(WHITE); settextstyle(SY(30), 0, L"微软雅黑"); outtextxy((SCREEN_W - textwidth(text)) / 2, y + SY(28), text);
    settextstyle(SY(20), 0, L"微软雅黑"); settextcolor(RGB(220, 235, 245));
    const wchar_t* hint = L"本回合只能操作被点击的角色"; outtextxy((SCREEN_W - textwidth(hint)) / 2, y + SY(82), hint);
}

void UIManager::DrawStrategySelect(const Player& player, int currentPlayer, int mouseX, int mouseY) const {
	//这个函数用于绘制策略选择界面。它显示一个弹出窗口，提示当前玩家选择一个策略，并显示每个策略的名称、描述和金币消耗。
    const int popupW = SX(1280), popupH = SY(430);
    const int popupX = (SCREEN_W - popupW) / 2;
    const int popupY = SY(150);
    setfillcolor(RGB(0, 28, 68));
    setlinecolor(RGB(100, 190, 240));
    setlinestyle(PS_SOLID, SY(3));
    fillroundrect(popupX, popupY, popupX + popupW, popupY + popupH, SX(28), SY(28));
    setlinestyle(PS_SOLID, 1);
    setfillcolor(RGB(18, 60, 120));
    solidroundrect(popupX + SX(16), popupY + SY(16), popupX + popupW - SX(16), popupY + popupH - SY(16), SX(20), SY(20));
    setbkmode(TRANSPARENT); settextcolor(WHITE); settextstyle(SY(34), 0, L"微软雅黑"); wchar_t title[80]; swprintf_s(title, 80, L"玩家%d 选择策略  金币: %d", currentPlayer + 1, player.coins);
    outtextxy((SCREEN_W - textwidth(title)) / 2, popupY + SY(30), title);
    const int cardW = SX(235), cardH = SY(230), gap = SX(16), startX = popupX + (popupW - 5 * cardW - 4 * gap) / 2, y = popupY + SY(95);
    for (int i = 0; i < 5; ++i) {
        const int x = startX + i * (cardW + gap); const bool hover = pointInRect(mouseX, mouseY, x, y, cardW, cardH);
        const bool canBuy = player.CanBuyStrategy((StrategyType)i);
        setfillcolor(hover && canBuy ? RGB(48, 118, 205) : RGB(24, 76, 150)); setlinecolor(hover && canBuy ? RGB(155, 240, 255) : RGB(85, 165, 235)); setlinestyle(PS_SOLID, hover ? SY(3) : SY(1)); fillroundrect(x, y, x + cardW, y + cardH, SX(18), SY(18));
        settextcolor(RGB(255, 225, 105)); settextstyle(SY(29), 0, L"微软雅黑"); outtextxy(x + (cardW - textwidth(STRATEGIES[i].name)) / 2, y + SY(14), STRATEGIES[i].name);
        RECT desc = { x + SX(14), y + SY(58), x + cardW - SX(14), y + SY(158) }; settextcolor(RGB(220, 230, 240)); settextstyle(SY(18), 0, L"微软雅黑"); drawtext(STRATEGIES[i].desc, &desc, DT_WORDBREAK);
        wchar_t costText[32]; swprintf_s(costText, 32, canBuy ? L"消耗: %d金币" : L"需%d金币", STRATEGY_COSTS[i]);
        DrawButton(x + SX(24), y + SY(178), SX(187), SY(38), costText, RGB(35, 145, 75), WHITE, !canBuy, hover);
    }
    if (player.coins <= 0) { settextcolor(RGB(255, 150, 150)); settextstyle(SY(20), 0, L"微软雅黑"); const wchar_t* msg = L"金币不足，部分策略按钮已禁用"; outtextxy((SCREEN_W - textwidth(msg)) / 2, popupY + SY(315), msg); }
    DrawButton((SCREEN_W - SX(240)) / 2, popupY + SY(350), SX(240), SY(55), L"跳过(不选策略)", RGB(85, 105, 130), WHITE);
}

void UIManager::DrawPowerBar(float dragDistance) const {
	//这个函数用于绘制一个力量条，显示玩家拖动的距离与最大拖动距离的比例。
    // 它在屏幕底部绘制一个背景矩形，并根据拖动距离填充一个彩色矩形，颜色根据比例变化（绿色、黄色、红色）。
    // 同时，它在力量条上方显示当前的力度百分比。
    const int w = SX(300), h = SY(24), x = (SCREEN_W - w) / 2, y = SCREEN_H - SY(80); float ratio = dragDistance / MAX_DRAG; if (ratio > 1.0f) ratio = 1.0f;
    setfillcolor(RGB(50, 55, 70)); fillrectangle(x, y, x + w, y + h); setfillcolor(ratio < 0.4f ? RGB(30, 210, 80) : ratio < 0.7f ? RGB(255, 210, 40) : RGB(245, 70, 50)); fillrectangle(x, y, x + (int)(w * ratio), y + h);
    wchar_t text[32]; settextcolor(WHITE); setbkmode(TRANSPARENT); settextstyle(SY(18), 0, L"微软雅黑"); swprintf_s(text, 32, L"力度: %.0f%%", ratio * 100.0f); outtextxy(x, y - SY(28), text);
}

void UIManager::DrawGameOver(int winner) const {
	//这个函数用于绘制游戏结束界面，显示获胜玩家的信息。它清理屏幕并设置背景颜色，然后在屏幕中央显示获胜玩家的编号，并提供一个返回菜单的按钮。
    setfillcolor(RGB(0, 20, 50)); solidrectangle(0, 0, SCREEN_W, SCREEN_H); setbkmode(TRANSPARENT); settextcolor(RGB(255, 240, 110)); settextstyle(SY(56), 0, L"微软雅黑"); wchar_t text[64]; swprintf_s(text, 64, L"玩家%d 获胜!", winner + 1); outtextxy((SCREEN_W - textwidth(text)) / 2, SY(300), text); DrawButton((SCREEN_W - SX(260)) / 2, SY(430), SX(260), SY(70), L"返回菜单", RGB(32, 120, 220), WHITE);
}
//下列这些函数用于检测鼠标点击是否在特定按钮区域内。它们使用pointInRect函数检查给定的x和y坐标是否在按钮的矩形范围内。
//基础的按键判断函数
bool UIManager::IsMenuStart(int x, int y) const //这个函数用于检测鼠标点击是否在“开始游戏”按钮区域内。它使用pointInRect函数检查给定的x和y坐标是否在按钮的矩形范围内。
{ return pointInRect(x, y, (SCREEN_W - SX(360)) / 2, SY(350), SX(360), SY(80)); }

bool UIManager::IsMenuGallery(int x, int y) const { return pointInRect(x, y, (SCREEN_W - SX(360)) / 2, SY(460), SX(360), SY(80)); }
//这个函数用于检测鼠标点击是否在“图鉴”按钮区域内。它使用pointInRect函数检查给定的x和y坐标是否在按钮的矩形范围内。

bool UIManager::IsMenuQuit(int x, int y) const { 
    return pointInRect(x, y, (SCREEN_W - SX(360)) / 2, SY(570), SX(360), SY(80)); }
//这个函数用于检测鼠标点击是否在“退出游戏”按钮区域内。它使用pointInRect函数检查给定的x和y坐标是否在按钮的矩形范围内。
int UIManager::HitCharacterButton(int x, int y) const { const int w = SX(285), gap = SX(28), start = (SCREEN_W - 3 * w - 2 * gap) / 2; for (int i = 0; i < CHAR_COUNT; ++i) { int row = i / 3, col = i % 3; if (pointInRect(x, y, start + col * (w + gap) + SX(35), SY(105) + row * SY(420) + SY(295), SX(215), SY(54))) return i; } return -1; }
//这个函数用于检测鼠标点击是否在角色选择界面的“选择”按钮区域内。它遍历所有角色的按钮位置，使用pointInRect函数检查给定的x和y坐标是否在按钮的矩形范围内。如果点击在某个角色的按钮上，则返回该角色的索引，否则返回-1表示没有点击到任何角色按钮。
int UIManager::HitStrategyButton(int x, int y) const { const int popupW = SX(1280), popupX = (SCREEN_W - popupW) / 2, w = SX(235), gap = SX(16), start = popupX + (popupW - 5 * w - 4 * gap) / 2, cardY = SY(245); for (int i = 0; i < 5; ++i) if (pointInRect(x, y, start + i * (w + gap) + SX(24), cardY + SY(178), SX(187), SY(38))) return i; return -1; }
//这里是一个函数，用于检测鼠标点击是否在策略选择界面的“购买”按钮区域内。它遍历所有策略的按钮位置，使用pointInRect函数检查给定的x和y坐标是否在按钮的矩形范围内。如果点击在某个策略的按钮上，则返回该策略的索引，否则返回-1表示没有点击到任何策略按钮。
bool UIManager::IsStrategySkip(int x, int y) const { return pointInRect(x, y, (SCREEN_W - SX(240)) / 2, SY(500), SX(240), SY(55)); }
//检测鼠标点击是否在策略选择界面的“跳过”按钮区域内。
bool UIManager::IsGalleryBack(int x, int y) const { return pointInRect(x, y, SCREEN_W - SX(180), SY(15), SX(150), SY(50)); }
//用于检测鼠标点击是否在图鉴界面的“返回”按钮区域内。
bool UIManager::IsGameOverBack(int x, int y) const { return pointInRect(x, y, (SCREEN_W - SX(260)) / 2, SY(430), SX(260), SY(70)); }
//用于检测鼠标点击是否在游戏结束界面的“返回菜单”按钮区域内。