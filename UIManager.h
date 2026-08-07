#pragma once
//这个头文件定义了一个UIManager类，用于管理游戏的用户界面(UI)。它包含了绘制菜单、角色选择、画廊、道具栏、HUD、操作员选择、策略选择、能量条和游戏结束界面的功能，以及处理用户点击按钮的功能。UIManager类还包含一个私有成员函数DrawButton，用于绘制按钮，并根据不同状态（禁用、悬停）调整按钮的外观。
#include "Player.h"

class UIManager {
public:
    void DrawMenu() const;
    void DrawCharacterSelect(int selectingPlayer, const ProcessedImage previews[CHAR_COUNT]) const;
    void DrawGallery(const ProcessedImage previews[CHAR_COUNT]) const;
    void DrawPool() const;
    void DrawHUD(const Player players[PLAYER_COUNT], int currentPlayer, int currentTeam) const;
    void DrawOperatorSelect(const Player players[PLAYER_COUNT], int currentTeam) const;
    void DrawStrategySelect(const Player& player, int currentPlayer, int mouseX, int mouseY) const;
    void DrawPowerBar(float dragDistance) const;
    void DrawGameOver(int winner) const;

    bool IsMenuStart(int x, int y) const;
    bool IsMenuGallery(int x, int y) const;
    bool IsMenuQuit(int x, int y) const;
    int HitCharacterButton(int x, int y) const;
    int HitStrategyButton(int x, int y) const;
    bool IsStrategySkip(int x, int y) const;
    bool IsGalleryBack(int x, int y) const;
    bool IsGameOverBack(int x, int y) const;

private:
    void DrawButton(int x, int y, int width, int height, const wchar_t* text,
        COLORREF background, COLORREF foreground, bool disabled = false, bool hovered = false) const;
};
