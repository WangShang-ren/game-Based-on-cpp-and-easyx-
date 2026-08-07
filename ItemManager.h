#pragma once
#include "Player.h"
//这个头文件定义了一个ItemManager类，用于管理游戏中的物品、障碍物和陷阱。它包含
class ItemManager {
public:
    FieldItem item;
    FieldObstacle obstacle;
    FieldTrap trap;
    int itemCooldown;
    int trapCooldown;

    ItemManager();
    void SpawnIfNeeded(const Player players[PLAYER_COUNT]);
    void OnTurnEnd();
    void Draw() const;
    void TryCollect(Player& player);
    void TryBounce(Player& player);
    void TryTriggerTrap(Player& player);

private:
    bool IsSafePosition(float x, float y, const Player players[PLAYER_COUNT]) const;
    void SpawnItemIfNeeded(const Player players[PLAYER_COUNT]);
    void SpawnObstacleIfNeeded(const Player players[PLAYER_COUNT]);
    void SpawnTrapIfNeeded(const Player players[PLAYER_COUNT]);
    bool ResolveCircleObstacle(Player& player);
    bool ResolveRectObstacle(Player& player);
    bool ResolveDiamondObstacle(Player& player);
};
