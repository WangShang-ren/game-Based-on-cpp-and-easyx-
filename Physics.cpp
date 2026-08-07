#include "Physics.h"
#include "GameConfig.h"
#include <math.h>
//这个文件主要处理游戏中角色的物理运动和碰撞检测，包括角色与墙壁、角色与角色之间的碰撞，以及发射和移动的逻辑。它还包含了一些辅助函数，用于计算团队、射线投射等。
struct HitPoint { float x, y; int wall; };

static int TeamOf(int index) { return index < 2 ? 0 : 1; }

static void PushEnemiesInRange(Player players[], int count, int sourceIndex, float nx, float ny) {
	//这个函数用于将源角色周围的敌方角色推开。它会遍历所有角色，计算与源角色的距离，如果敌方角色在指定范围内，则根据法向量将其速度进行调整，从而实现推开效果。
    const float range = SF(180.0f);
    const int sourceTeam = TeamOf(sourceIndex);
    for (int i = 0; i < count; ++i) {
        if (i == sourceIndex || players[i].hp <= 0 || TeamOf(i) == sourceTeam) continue;
        const float dx = players[i].x - players[sourceIndex].x;
        const float dy = players[i].y - players[sourceIndex].y;
        const float dist = sqrtf(dx * dx + dy * dy);
        if (dist > range || dist < 0.001f) continue;
        players[i].vx += (dx / dist + nx) * SF(3.0f);
        players[i].vy += (dy / dist + ny) * SF(3.0f);
    }
}

static HitPoint CastRay(float sx, float sy, float dx, float dy, const Player& target) {
	//这里是一个用于射线投射的函数。它计算从起点(sx, sy)沿着方向(dx, dy)发射的射线与屏幕边界和目标角色的碰撞点。
    // 函数返回一个HitPoint结构体，包含碰撞点的坐标和碰撞类型（墙壁或目标）。如果射线与目标相交，则返回最近的碰撞点，否则返回与屏幕边界的碰撞点。
    HitPoint point = { sx, sy, -1 };
    float minT = 1e10f;
    if (dx > 0.001f) { float t = (SCREEN_W - sx) / dx; if (t > 0.001f && t < minT) { minT = t; point.wall = 0; } }
    else if (dx < -0.001f) { float t = -sx / dx; if (t > 0.001f && t < minT) { minT = t; point.wall = 1; } }
    if (dy > 0.001f) { float t = (SCREEN_H - sy) / dy; if (t > 0.001f && t < minT) { minT = t; point.wall = 2; } }
    else if (dy < -0.001f) { float t = -sy / dy; if (t > 0.001f && t < minT) { minT = t; point.wall = 3; } }
    const float a = dx * dx + dy * dy;
    const float b = 2.0f * (dx * (sx - target.x) + dy * (sy - target.y));
    const float c = (sx - target.x) * (sx - target.x) + (sy - target.y) * (sy - target.y)
        - (target.radius * 2.0f) * (target.radius * 2.0f);
    const float disc = b * b - 4.0f * a * c;
    if (disc >= 0.0f) {
        const float t = (-b - sqrtf(disc)) / (2.0f * a);
        if (t > 0.001f && t < minT) { minT = t; point.wall = 4; }
    }
    point.x = sx + dx * minT;
    point.y = sy + dy * minT;
    return point;
}

bool Physics::IsStopped(const Player& player) {
	// 这个函数用于判断玩家是否停止移动。
    // 它通过检查玩家的水平速度(vx)和垂直速度(vy)的绝对值是否都小于预定义的停止阈值(STOP_THRESHOLD)来确定玩家是否处于静止状态。如果两者都小于阈值，则返回true，表示玩家已停止移动；否则返回false，表示玩家仍在移动。
    return fabsf(player.vx) < STOP_THRESHOLD && fabsf(player.vy) < STOP_THRESHOLD;
}

void Physics::ApplyLaunch(Player& player, float dragX, float dragY) {
	//这个函数用于根据拖拽距离计算玩家的发射速度。它首先计算拖拽向量的长度，如果长度小于等于5.0f，则不进行发射。
    // 否则，根据拖拽长度和预定义的最大拖拽距离(MAX_DRAG)以及最大初速度(MAX_POWER)计算发射的初速度，并应用全局基础速度倍率(BASE_SPEED_COEFFICIENT)。最后，将计算得到的速度分量赋值给玩家的水平速度(vx)和垂直速度(vy)，并根据追击回合数设置双倍伤害标志。
    const float dragLength = sqrtf(dragX * dragX + dragY * dragY);
    if (dragLength <= 5.0f) return;
    // [可调参数] MAX_DRAG 控制拖多远达到满力度，MAX_POWER 控制满力度初速度上限。
    float power = dragLength / MAX_DRAG * MAX_POWER;
    if (power > MAX_POWER) power = MAX_POWER;
    // [可调参数] BASE_SPEED_COEFFICIENT 是全局基础速度倍率，提升该值会让所有发射更快。
    power *= BASE_SPEED_COEFFICIENT / 0.15f;
    player.vx = -dragX / dragLength * power;
    player.vy = -dragY / dragLength * power;
    if (player.pursuitTurns > 0) player.doubleDamage = true;
}

void Physics::CollideWall(Player& player, PhysicsResult& result) {
	//这个函数用于处理玩家与墙壁的碰撞。
    // 它检查玩家的位置是否超出屏幕边界，如果超出，则将玩家的位置调整到边界内，并根据碰撞方向反转速度分量，同时应用墙壁弹性系数(WALL_RESTITUTION)。
    if (player.x - player.radius < 0.0f) {
        player.x = player.radius;
        player.vx = fabsf(player.vx) * WALL_RESTITUTION;
        player.AddSpin(0.16f);
        result.hitLeftWall = true;
    }
    if (player.x + player.radius > SCREEN_W) { player.x = (float)SCREEN_W - player.radius; player.vx = -fabsf(player.vx) * WALL_RESTITUTION; player.AddSpin(-0.16f); }
    if (player.y - player.radius < 0.0f) { player.y = player.radius; player.vy = fabsf(player.vy) * WALL_RESTITUTION; player.AddSpin(0.16f); }
    if (player.y + player.radius > SCREEN_H) { player.y = (float)SCREEN_H - player.radius; player.vy = -fabsf(player.vy) * WALL_RESTITUTION; player.AddSpin(-0.16f); }
}

void Physics::CollidePlayers(Player& first, Player& second, PhysicsResult& result) {
	//这个函数用于处理两个玩家之间的碰撞。它首先计算两个玩家之间的距离，如果距离小于两者半径之和，则发生碰撞。
    float dx = second.x - first.x;
    float dy = second.y - first.y;
    float distance = sqrtf(dx * dx + dy * dy);
    const float minDistance = first.radius + second.radius;
    if (distance >= minDistance || distance < 0.001f) return;

    const float firstImpactSpeed = sqrtf(first.vx * first.vx + first.vy * first.vy);
    const float secondImpactSpeed = sqrtf(second.vx * second.vx + second.vy * second.vy);
    const float nx = dx / distance;
    const float ny = dy / distance;
    const float overlap = minDistance - distance;
    first.x -= nx * overlap * 0.5f; first.y -= ny * overlap * 0.5f;
    second.x += nx * overlap * 0.5f; second.y += ny * overlap * 0.5f;

    const float relativeVelocity = (first.vx - second.vx) * nx + (first.vy - second.vy) * ny;
    if (relativeVelocity <= 0.0f) return;
    first.vx = (first.vx - relativeVelocity * nx) * PLAYER_RESTITUTION;
    first.vy = (first.vy - relativeVelocity * ny) * PLAYER_RESTITUTION;
    second.vx = (second.vx + relativeVelocity * nx) * PLAYER_RESTITUTION;
    second.vy = (second.vy + relativeVelocity * ny) * PLAYER_RESTITUTION;
    first.AddSpin(0.24f);
    second.AddSpin(-0.24f);

    ++result.collisionCount;
    result.hitEnemy = true;
    const bool firstActive = firstImpactSpeed > SNAP_THRESHOLD;
    const bool secondActive = secondImpactSpeed > SNAP_THRESHOLD;
    int firstDamage = first.damage * (first.doubleDamage ? 2 : 1);
    int secondDamage = second.damage * (second.doubleDamage ? 2 : 1);
    if (first.Passive() == PASSIVE_DOUBLE_DAMAGE_STOP) firstDamage *= 2;
    if (second.Passive() == PASSIVE_DOUBLE_DAMAGE_STOP) secondDamage *= 2;
    if (first.Passive() == PASSIVE_DOUBLE_SHOT) firstDamage /= 2;
    if (second.Passive() == PASSIVE_DOUBLE_SHOT) secondDamage /= 2;

    // 主动撞击静止目标时，仅目标受伤；双方对撞时双方受伤。
    if (firstActive && !secondActive) second.TakeDamage(firstDamage);
    else if (!firstActive && secondActive) first.TakeDamage(secondDamage);
    else { first.TakeDamage(secondDamage); second.TakeDamage(firstDamage); }
    if (first.healOnHit) { first.hp += 2; if (first.hp > first.maxHp) first.hp = first.maxHp; }
    if (second.healOnHit) { second.hp += 2; if (second.hp > second.maxHp) second.hp = second.maxHp; }
    if (first.Passive() == PASSIVE_KNOCKBACK) { second.vx += nx * SF(4.0f); second.vy += ny * SF(4.0f); }
    if (second.Passive() == PASSIVE_KNOCKBACK) { first.vx -= nx * SF(4.0f); first.vy -= ny * SF(4.0f); }
    if (first.Passive() == PASSIVE_DOUBLE_DAMAGE_STOP) first.vx = first.vy = 0.0f;
    if (second.Passive() == PASSIVE_DOUBLE_DAMAGE_STOP) second.vx = second.vy = 0.0f;
}

void Physics::CollidePlayers(Player players[], int count, int firstIndex, int secondIndex, int activeIndex, PhysicsResult& result) {
	//这个函数用于处理两个玩家之间的碰撞，考虑了团队关系和被动技能的影响。它首先获取两个玩家的引用，然后计算它们之间的距离。如果距离小于两者半径之和，则发生碰撞。
    Player& first = players[firstIndex];
    Player& second = players[secondIndex];
    float dx = second.x - first.x;
    float dy = second.y - first.y;
    float distance = sqrtf(dx * dx + dy * dy);
    const float minDistance = first.radius + second.radius;
    if (distance >= minDistance || distance < 0.001f) return;

    const bool sameTeam = TeamOf(firstIndex) == TeamOf(secondIndex);
    if (sameTeam) {
        if (first.Passive() == PASSIVE_ALLY_HEAL) first.Heal(4);
        if (second.Passive() == PASSIVE_ALLY_HEAL) second.Heal(4);
    }

    const bool activeFirst = firstIndex == activeIndex;
    const bool activeSecond = secondIndex == activeIndex;
    Player& active = activeFirst ? first : second;
    if (!sameTeam && (activeFirst || activeSecond) && active.Passive() == PASSIVE_PENETRATE && active.penetrateSkipsRemaining > 0) {
        --active.penetrateSkipsRemaining;
        const float nx = dx / distance;
        const float ny = dy / distance;
        const float overlap = minDistance - distance;
        if (activeFirst) { first.x += nx * overlap; first.y += ny * overlap; }
        else { second.x -= nx * overlap; second.y -= ny * overlap; }
        return;
    }

    CollidePlayers(first, second, result);
    dx = second.x - first.x;
    dy = second.y - first.y;
    distance = sqrtf(dx * dx + dy * dy);
    const float nx = distance > 0.001f ? dx / distance : 1.0f;
    const float ny = distance > 0.001f ? dy / distance : 0.0f;
    if (first.Passive() == PASSIVE_KNOCKBACK) PushEnemiesInRange(players, count, firstIndex, nx, ny);
    if (second.Passive() == PASSIVE_KNOCKBACK) PushEnemiesInRange(players, count, secondIndex, -nx, -ny);
}

void Physics::Update(Player& first, Player& second, PhysicsResult& result) {
	//这个函数用于更新两个玩家的物理状态，包括位置、速度和碰撞检测。它首先计算两个玩家的速度，并根据最大速度决定子步数(subSteps)以减少穿墙或穿过其他角色的情况。
    const float firstSpeed = sqrtf(first.vx * first.vx + first.vy * first.vy);
    const float secondSpeed = sqrtf(second.vx * second.vx + second.vy * second.vy);
    const float maximumSpeed = firstSpeed > secondSpeed ? firstSpeed : secondSpeed;
    const int subSteps = maximumSpeed > SF(20.0f) ? 3 : (maximumSpeed > SF(10.0f) ? 2 : 1);
    const float step = 1.0f / subSteps;
    for (int i = 0; i < subSteps; ++i) {
        first.x += first.vx * step; first.y += first.vy * step;
        second.x += second.vx * step; second.y += second.vy * step;
        const float speedA = sqrtf(first.vx * first.vx + first.vy * first.vy);
        const float speedB = sqrtf(second.vx * second.vx + second.vy * second.vy);
        // [可调参数] 低于 FRICTION_THRESHOLD 后使用强摩擦，低于 SNAP_THRESHOLD 直接停住。
        if (speedA < SNAP_THRESHOLD) first.vx = first.vy = 0.0f;
        else { const float f = speedA < FRICTION_THRESHOLD ? FRICTION_HIGH : FRICTION_NORMAL; first.vx *= f; first.vy *= f; }
        if (speedB < SNAP_THRESHOLD) second.vx = second.vy = 0.0f;
        else { const float f = speedB < FRICTION_THRESHOLD ? FRICTION_HIGH : FRICTION_NORMAL; second.vx *= f; second.vy *= f; }
        CollideWall(first, result); CollideWall(second, result);
        CollidePlayers(first, second, result);
        CollideWall(first, result); CollideWall(second, result);
    }
}

void Physics::UpdateAll(Player players[], int count, int activeIndex, PhysicsResult& result) {
	//函数用于更新所有玩家的物理状态，包括位置、速度和碰撞检测。
    // 它首先计算所有玩家的最大速度，并根据最大速度决定子步数(subSteps)以减少穿墙或穿过其他角色的情况。
    //动态子步进
    // 找出所有角色中最快的速度
    float maximumSpeed = 0.0f;
    for (int i = 0; i < count; ++i) {
        const float speed = sqrtf(players[i].vx * players[i].vx + players[i].vy * players[i].vy);
        if (speed > maximumSpeed) maximumSpeed = speed;
    }

	//快速的角色会使用更小的子步进，以减少穿墙或穿过其他角色的情况。
    const int subSteps = maximumSpeed > SF(20.0f) ? 3 : (maximumSpeed > SF(10.0f) ? 2 : 1);
    //按最高速度决定子步数，越快步越多
    const float step = 1.0f / subSteps;
    for (int stepIndex = 0; stepIndex < subSteps; ++stepIndex) {
        //1.所有角色移动一小步：位置 += 速度 *step
        for (int i = 0; i < count; ++i) {
            if (players[i].hp <= 0) continue;
            players[i].x += players[i].vx * step;
            players[i].y += players[i].vy * step;
            // 摩擦力衰减
            const float speed = sqrtf(players[i].vx * players[i].vx + players[i].vy * players[i].vy);
            if (speed < SNAP_THRESHOLD) players[i].vx = players[i].vy = 0.0f;
            else { const float f = speed < FRICTION_THRESHOLD ? FRICTION_HIGH : FRICTION_NORMAL; players[i].vx *= f; players[i].vy *= f; }
            // 墙壁反弹
            CollideWall(players[i], result);
        }
        
        //2.全部移动完后，统一做两两碰撞结算（防结算顺序偏差）
        for (int i = 0; i < count; ++i) {
            for (int j = i + 1; j < count; ++j) {
                if (players[i].hp > 0 && players[j].hp > 0) CollidePlayers(players, count, i, j, activeIndex, result);
            }
        }
        //3.再修正一次墙壁（防止碰撞后又被推出边界）
        for (int i = 0; i < count; ++i) if (players[i].hp > 0) CollideWall(players[i], result);
    }
}

void Physics::DrawPreview(const Player& moving, const Player& target, float dragX, float dragY) {
	//这个函数用于绘制发射预览线和碰撞点。它首先计算拖拽向量的长度，如果长度小于1.0f，则不进行绘制。
    float dx = -dragX;
    float dy = -dragY;
    const float len = sqrtf(dx * dx + dy * dy);
    if (len < 1.0f) return;
    dx /= len; dy /= len;
    HitPoint first = CastRay(moving.x, moving.y, dx, dy, target);
    //区分
    setlinestyle(PS_DASH, SY(2));
    setlinecolor(RGB(255, 255, 200));
    line((int)moving.x, (int)moving.y, (int)first.x, (int)first.y);
    setfillcolor(RGB(255, 255, 100)); solidcircle((int)first.x, (int)first.y, SY(5));

    if (first.wall >= 0 && first.wall <= 3) {
		//如果第一次碰撞点是墙壁，则计算反弹后的方向，并再次投射射线以找到第二个碰撞点。然后绘制从第一次碰撞点到第二次碰撞点的线段，并在第二次碰撞点绘制一个小圆圈。
        if (first.wall < 2) dx = -dx; else dy = -dy;
        HitPoint second = CastRay(first.x + dx, first.y + dy, dx, dy, target);
        setlinecolor(RGB(200, 200, 150));
        line((int)first.x, (int)first.y, (int)second.x, (int)second.y);
        setfillcolor(RGB(200, 200, 100)); solidcircle((int)second.x, (int)second.y, SY(5));
    }
    setlinestyle(PS_SOLID, 1);
}
