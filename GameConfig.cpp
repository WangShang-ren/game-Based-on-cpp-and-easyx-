#include "GameConfig.h"

int SCREEN_W = 1920;
int SCREEN_H = 1080;
float SCALE = 1.0f;

const wchar_t* CHAR_NAMES[3] = { L"Bubble", L"Red Seal", L"Strong Seal" };
const int CHAR_HP[3] = { 50, 40, 60 };
const int CHAR_DMG[3] = { 8, 10, 6 };
const wchar_t* CHAR_BMP[3] = { L"bubble.bmp", L"red_seal.bmp", L"strong_seal.bmp" };

const StrategyDef STRATEGIES[5] = {
    {L"以逸待劳", L"回合内不撞击敌方，下回合获得护盾(抵扣3点伤害)"},
    {L"以战养战", L"撞击敌方角色后恢复自身2点血量"},
    {L"岿然不动", L"下回合获得护盾(6点)但无法移动，+2金币+5血量"},
    {L"趁胜追击", L"下回合每次撞击伤害翻倍"},
    {L"经济封锁", L"对方无法通过撞击自身获得金币，持续3回合"}
};