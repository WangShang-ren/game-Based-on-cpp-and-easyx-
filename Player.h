#pragma once
#include "GameConfig.h"
#include "ResourceManager.h"
//这个头文件定义了一个Player类，用于表示游戏中的玩家角色。它包含了玩家的属性（如位置、速度、生命值、金币等）、状态标志（如是否无法移动、是否有双倍伤害等）以及相关的成员函数，用于处理玩家的初始化、伤害处理、金币管理、策略应用、回合开始和结束效果、旋转更新等逻辑。
class Player {
public:
    float x, y, vx, vy, radius;
    int hp, maxHp, damage, coins, shield;
    CharType type;
    StrategyType activeStrategy;
    ProcessedImage image;
    bool cannotMove;
    bool doubleDamage;
    bool healOnHit;
    bool waitAndStrikeReady;
    bool standFirmActive;
    bool standFirmNextTurn;
    bool waitAndStrikeUsed;
    bool pursuitNextTurn;
    bool economicBlockadeActive;
    int economicBlockadeTimer;
    int pursuitTurns;
    int bleedTurns;
    int shotsRemaining;
    int penetrateSkipsRemaining;
    float rotationAngle;
    float rotationSpeed;

    Player();
    void Initialize(CharType character, float startX, float startY);
    void TakeDamage(int amount);
    void AddGold(int amount);
    bool CanBuyStrategy(StrategyType strategy) const;
    void ApplyStrategy(StrategyType strategy);
    void ApplyTurnStartEffects();
    void ResolveTurnEnd(bool hitEnemyThisTurn);
    void AddSpin(float amount);
    void UpdateRotation();
    void ApplyPassiveTurnStart();
    CharPassive Passive() const;
    void Heal(int amount);
    bool HasShotsRemaining() const;
    void ConsumeShot();
    void DrawTeamRing(int team) const;
    void Draw() const;
};
