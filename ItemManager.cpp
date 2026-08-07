#include "ItemManager.h"
#include "GameConfig.h"
#include <graphics.h>
#include <math.h>
#include <stdlib.h>

ItemManager::ItemManager() {// 初始化物品管理器，设置物品、障碍物和陷阱的初始状态
    item.active = false;
    item.type = ITEM_NONE;
    item.x = item.y = item.radius = 0.0f;//
    obstacle.active = false;
    obstacle.shape = OB_NONE;
    obstacle.x = obstacle.y = obstacle.radius = obstacle.halfW = obstacle.halfH = 0.0f;
    trap.active = false;
    trap.x = trap.y = trap.radius = 0.0f;
    trap.damage = 0;
    itemCooldown = 0;
    trapCooldown = 0;
}

bool ItemManager::IsSafePosition(float x, float y, const Player players[PLAYER_COUNT]) const {//判断给定位置是否安全，避免与角色过近
    for (int i = 0; i < PLAYER_COUNT; ++i) {
        const float dx = x - players[i].x;
        const float dy = y - players[i].y;
        const float safeDistance = players[i].radius + SF(90.0f);
        if (dx * dx + dy * dy < safeDistance * safeDistance) return false;
    }
    return true;
}

void ItemManager::SpawnIfNeeded(const Player players[PLAYER_COUNT]) {//用于在需要时生成物品、障碍物和陷阱。它会检查当前是否有活动的物品、障碍物和陷阱，如果没有，则根据冷却时间和随机位置生成新的物品、障碍物或陷阱。
    // Items and obstacles are independent: at most one item and one obstacle can exist together.
    SpawnItemIfNeeded(players);
    SpawnObstacleIfNeeded(players);
    SpawnTrapIfNeeded(players);
}

void ItemManager::OnTurnEnd() {//
    if (itemCooldown > 0) --itemCooldown;
    if (trapCooldown > 0) --trapCooldown;
}

void ItemManager::SpawnItemIfNeeded(const Player players[PLAYER_COUNT]) {//这个函数用于在需要时生成物品。它会检查当前是否有活动的物品，如果没有，并且冷却时间为零，则随机选择一个物品类型，并尝试在安全位置生成该物品。如果在40次尝试后仍未找到安全位置，则将物品放置在屏幕中心。
    if (item.active) return;
    if (itemCooldown > 0) return;
    item.active = true;
    item.type = (ItemType)(rand() % 4);
    item.radius = SF(22.0f);
    for (int i = 0; i < 40; ++i) {
        const float x = (float)(SX(120) + rand() % (SCREEN_W - SX(220)));
        const float y = (float)(SY(150) + rand() % (SCREEN_H - SY(260)));
        if (IsSafePosition(x, y, players)) { item.x = x; item.y = y; return; }
    }
    item.x = SCREEN_W * 0.5f;
    item.y = SCREEN_H * 0.5f;
}

void ItemManager::SpawnObstacleIfNeeded(const Player players[PLAYER_COUNT]) {
	//函数用于在需要时生成障碍物。它会检查当前是否有活动的障碍物，如果没有，则随机选择一个障碍物形状，并尝试在安全位置生成该障碍物。如果在40次尝试后仍未找到安全位置，则将障碍物放置在屏幕上方的中心位置。
    if (obstacle.active) return;
    obstacle.active = true;
    obstacle.shape = (ObstacleShape)(rand() % 3);
    obstacle.radius = SF(34.0f);
    obstacle.halfW = SF(52.0f);
    obstacle.halfH = SF(30.0f);
    obstacle.durability = 3;
    for (int i = 0; i < 40; ++i) {
        const float x = (float)(SX(160) + rand() % (SCREEN_W - SX(300)));
        const float y = (float)(SY(170) + rand() % (SCREEN_H - SY(320)));
        if (IsSafePosition(x, y, players)) { obstacle.x = x; obstacle.y = y; return; }
    }
    obstacle.x = SCREEN_W * 0.5f;
    obstacle.y = SCREEN_H * 0.35f;
}

void ItemManager::SpawnTrapIfNeeded(const Player players[PLAYER_COUNT]) {
    //用于在需要时生成陷阱。它会检查当前是否有活动的陷阱，如果没有，并且冷却时间为零，则尝试在安全位置生成一个陷阱。如果在40次尝试后仍未找到安全位置，则将陷阱放置在屏幕下方的中心位置。
    if (trap.active) return;
    if (trapCooldown > 0) return;
    trap.active = true;
    trap.radius = SF(28.0f);
    trap.damage = 6;
    for (int i = 0; i < 40; ++i) {
        const float x = (float)(SX(160) + rand() % (SCREEN_W - SX(300)));
        const float y = (float)(SY(170) + rand() % (SCREEN_H - SY(320)));
        if (IsSafePosition(x, y, players)) { trap.x = x; trap.y = y; return; }
    }
    trap.x = SCREEN_W * 0.5f;
    trap.y = SCREEN_H * 0.68f;
}

void ItemManager::Draw() const {
	//函数用于绘制物品、陷阱和障碍物。它会根据每个元素的类型和状态设置不同的颜色和样式，并在屏幕上绘制相应的图形和文本。
    if (item.active) {
        COLORREF fill = RGB(255, 210, 60);
        const wchar_t* label = L"金";
        if (item.type == ITEM_HEAL) { fill = RGB(70, 230, 110); label = L"血"; }
        else if (item.type == ITEM_SHIELD) { fill = RGB(90, 180, 255); label = L"盾"; }
        else if (item.type == ITEM_BOOST) { fill = RGB(255, 120, 70); label = L"速"; }
        setfillcolor(fill); setlinecolor(RGB(255, 255, 255)); fillcircle((int)item.x, (int)item.y, (int)item.radius);
        setbkmode(TRANSPARENT); settextcolor(RGB(20, 40, 70)); settextstyle(SY(20), 0, L"微软雅黑");
        outtextxy((int)(item.x - textwidth(label) / 2), (int)(item.y - textheight(label) / 2), label);
    }

    if (trap.active) {
        POINT spikes[3] = {
            { (LONG)trap.x, (LONG)(trap.y - trap.radius) },
            { (LONG)(trap.x + trap.radius), (LONG)(trap.y + trap.radius) },
            { (LONG)(trap.x - trap.radius), (LONG)(trap.y + trap.radius) }
        };
        setfillcolor(RGB(200, 35, 45));
        setlinecolor(RGB(255, 230, 120));
        fillpolygon(spikes, 3);
        setbkmode(TRANSPARENT); settextcolor(WHITE); settextstyle(SY(16), 0, L"微软雅黑");
        outtextxy((int)(trap.x - textwidth(L"陷") / 2), (int)(trap.y - SY(4)), L"陷");
    }

    if (obstacle.active) {
        setfillcolor(RGB(115, 125, 145));
        setlinecolor(RGB(235, 240, 250));
        if (obstacle.shape == OB_CIRCLE) fillcircle((int)obstacle.x, (int)obstacle.y, (int)obstacle.radius);
        else if (obstacle.shape == OB_RECT) {
            fillroundrect((int)(obstacle.x - obstacle.halfW), (int)(obstacle.y - obstacle.halfH),
                (int)(obstacle.x + obstacle.halfW), (int)(obstacle.y + obstacle.halfH), SX(12), SY(12));
        }
        else if (obstacle.shape == OB_DIAMOND) {
            POINT points[4] = {
                { (LONG)obstacle.x, (LONG)(obstacle.y - obstacle.radius) },
                { (LONG)(obstacle.x + obstacle.radius), (LONG)obstacle.y },
                { (LONG)obstacle.x, (LONG)(obstacle.y + obstacle.radius) },
                { (LONG)(obstacle.x - obstacle.radius), (LONG)obstacle.y }
            };
            fillpolygon(points, 4);
        }
    }
}

void ItemManager::TryCollect(Player& player) {
    //函数
    if (!item.active) return;
    const float dx = item.x - player.x;
    const float dy = item.y - player.y;
    const float hitDistance = item.radius + player.radius;
    if (dx * dx + dy * dy > hitDistance * hitDistance) return;
    if (item.type == ITEM_GOLD) player.AddGold(2);
    else if (item.type == ITEM_HEAL) { player.hp += 5; if (player.hp > player.maxHp) player.hp = player.maxHp; }
    else if (item.type == ITEM_SHIELD) player.shield += 3;
    else if (item.type == ITEM_BOOST) { player.vx *= 1.25f; player.vy *= 1.25f; }
    item.active = false;
    item.type = ITEM_NONE;
    itemCooldown = 3;
}

void ItemManager::TryBounce(Player& player) {
	//函数用于处理玩家与障碍物的碰撞反弹。它会检查当前是否有活动的障碍物，如果有，则根据障碍物的形状调用相应的碰撞处理函数。如果发生碰撞，玩家会获得旋转效果，并减少障碍物的耐久度，当耐久度为零时，障碍物会被标记为不活动。
    if (!obstacle.active) return;
    // Obstacles are one-shot: after a successful reflection they disappear.
    bool hit = false;
    if (obstacle.shape == OB_CIRCLE) hit = ResolveCircleObstacle(player);
    else if (obstacle.shape == OB_RECT) hit = ResolveRectObstacle(player);
    else if (obstacle.shape == OB_DIAMOND) hit = ResolveDiamondObstacle(player);
    if (hit) {
        player.AddSpin(0.30f);
        --obstacle.durability;
        if (obstacle.durability <= 0) obstacle.active = false;
    }
}

void ItemManager::TryTriggerTrap(Player& player) {
	//函数用于处理玩家触发陷阱的情况。它会检查当前是否有活动的陷阱，并计算玩家与陷阱之间的距离。如果玩家进入陷阱的范围内，玩家会受到伤害，并且速度会增加，同时获得旋转效果。触发后，陷阱会被标记为不活动，并设置冷却时间。
    if (!trap.active || player.hp <= 0) return;

    const float dx = trap.x - player.x;
    const float dy = trap.y - player.y;
    const float hitDistance = trap.radius + player.radius;

    if (dx * dx + dy * dy > hitDistance * hitDistance) return;
    player.TakeDamage(trap.damage);
    player.vx *= 1.18f;
    player.vy *= 1.18f;
	//这里给玩家添加了旋转效果，增加了游戏的视觉反馈和动态感。
    // 旋转效果的数值可以根据实际需求进行调整，以达到最佳的游戏体验。
    player.AddSpin(0.35f);
    trap.active = false;
    trapCooldown = 2;
}

bool ItemManager::ResolveCircleObstacle(Player& player) {
	//函数用于处理玩家与圆形障碍物的碰撞反弹。它会计算玩家与障碍物之间的距离，并判断是否发生碰撞。如果发生碰撞，玩家会根据法向量进行速度反射，并调整位置以避免重叠。返回值表示是否发生了碰撞。
    const float dx = player.x - obstacle.x;
    const float dy = player.y - obstacle.y;
    const float distance = sqrtf(dx * dx + dy * dy);
    const float minDistance = player.radius + obstacle.radius;
    if (distance <= 0.001f || distance > minDistance) return false;
    const float nx = dx / distance, ny = dy / distance;
    const float dot = player.vx * nx + player.vy * ny;
    player.x = obstacle.x + nx * minDistance;
    player.y = obstacle.y + ny * minDistance;
    player.vx = (player.vx - 2.0f * dot * nx) * OBSTACLE_RESTITUTION;
    player.vy = (player.vy - 2.0f * dot * ny) * OBSTACLE_RESTITUTION;
    return true;
}

bool ItemManager::ResolveRectObstacle(Player& player) {
	//函数用于处理玩家与矩形障碍物的碰撞反弹。它会计算玩家与障碍物的最近点，并判断是否发生碰撞。如果发生碰撞，玩家会根据碰撞方向进行速度反射，并调整位置以避免重叠。返回值表示是否发生了碰撞。
    const float left = obstacle.x - obstacle.halfW, right = obstacle.x + obstacle.halfW;
    const float top = obstacle.y - obstacle.halfH, bottom = obstacle.y + obstacle.halfH;
    const float nearestX = player.x < left ? left : (player.x > right ? right : player.x);
    const float nearestY = player.y < top ? top : (player.y > bottom ? bottom : player.y);
    const float dx = player.x - nearestX, dy = player.y - nearestY;
    if (dx * dx + dy * dy > player.radius * player.radius) return false;
    if (fabsf(dx) > fabsf(dy)) player.vx = -player.vx * OBSTACLE_RESTITUTION;
    else player.vy = -player.vy * OBSTACLE_RESTITUTION;
    player.x += (dx >= 0 ? 1.0f : -1.0f) * SF(5.0f);
    player.y += (dy >= 0 ? 1.0f : -1.0f) * SF(5.0f);
    return true;
}
//不同障碍物的计算逻辑区分
bool ItemManager::ResolveDiamondObstacle(Player& player) {
	//函数用于处理玩家与菱形障碍物的碰撞反弹。它会计算玩家与障碍物的距离，并判断是否发生碰撞。如果发生碰撞，玩家会根据法向量进行速度反射，并调整位置以避免重叠。返回值表示是否发生了碰撞。
    const float dx = fabsf(player.x - obstacle.x);
    const float dy = fabsf(player.y - obstacle.y);
    if (dx + dy > obstacle.radius + player.radius) return false;
    const float sx = player.x >= obstacle.x ? 1.0f : -1.0f;
    const float sy = player.y >= obstacle.y ? 1.0f : -1.0f;
    const float nx = sx * 0.70710678f, ny = sy * 0.70710678f;
    const float dot = player.vx * nx + player.vy * ny;
    player.vx = (player.vx - 2.0f * dot * nx) * OBSTACLE_RESTITUTION;
    player.vy = (player.vy - 2.0f * dot * ny) * OBSTACLE_RESTITUTION;
    player.x += nx * SF(8.0f); player.y += ny * SF(8.0f);
    return true;
}
