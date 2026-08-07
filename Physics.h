#pragma once
//这个头文件定义了一个Physics类，用于处理游戏中玩家的物理运动和碰撞检测。它包含了更新玩家位置、检测碰撞、应用发射力等功能。PhysicsResult结构体用于存储碰撞结果，包括是否击中敌人、是否击中左墙以及碰撞次数。
#include "Player.h"

struct PhysicsResult {
    bool hitEnemy;
    bool hitLeftWall;
    int collisionCount;
};

class Physics {
public:
    static void Update(Player& first, Player& second, PhysicsResult& result);
    static void UpdateAll(Player players[], int count, int activeIndex, PhysicsResult& result);
    static bool IsStopped(const Player& player);
    static void ApplyLaunch(Player& player, float dragX, float dragY);
    static void DrawPreview(const Player& moving, const Player& target, float dragX, float dragY);

private:
    static void CollideWall(Player& player, PhysicsResult& result);
    static void CollidePlayers(Player& first, Player& second, PhysicsResult& result);
    static void CollidePlayers(Player players[], int count, int firstIndex, int secondIndex, int activeIndex, PhysicsResult& result);
};
