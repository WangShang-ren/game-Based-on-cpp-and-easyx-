#include "Player.h"
#include "ResourceManager.h"//
#include <math.h>
//这个文件主要实现了Player类的成员函数，用于处理玩家的初始化、伤害处理、金币管理、策略应用、回合开始和结束效果、旋转更新等逻辑。
// 它还包含了一些辅助函数，用于计算被动技能和射击次数等。
Player::Player() : x(0), y(0), vx(0), vy(0), radius(0), hp(0), maxHp(0), damage(0), coins(0), shield(0),
    type(BUBBLE), activeStrategy(ST_NONE), cannotMove(false), doubleDamage(false), healOnHit(false),
    waitAndStrikeReady(false), standFirmActive(false), standFirmNextTurn(false), waitAndStrikeUsed(false),
    pursuitNextTurn(false), economicBlockadeActive(false), economicBlockadeTimer(0), pursuitTurns(0), bleedTurns(0),
    shotsRemaining(1), penetrateSkipsRemaining(0), rotationAngle(0.0f), rotationSpeed(0.0f) {
}

void Player::Initialize(CharType character, float startX, float startY) {
	//函数用于初始化玩家的属性，包括类型、位置、速度、半径、生命值、伤害、金币、护盾等。
    // 根据角色类型设置不同的半径和属性，并加载相应的图像资源。
    type = character;
    x = startX; y = startY; vx = 0; vy = 0;
    radius = SF(character == BUBBLE ? 62.0f : 48.0f);
    hp = maxHp = CHAR_HP[type];
    damage = CHAR_DMG[type];
    coins = shield = 0;
    activeStrategy = ST_NONE;
	//这里将玩家的状态标志位和计时器初始化为默认值，确保在游戏开始时玩家处于正常状态。
    cannotMove = doubleDamage = healOnHit = false;
    waitAndStrikeReady = standFirmActive = standFirmNextTurn = waitAndStrikeUsed = false;
    pursuitNextTurn = economicBlockadeActive = false;
    economicBlockadeTimer = pursuitTurns = bleedTurns = 0;
    shotsRemaining = 1;
    penetrateSkipsRemaining = 0;
    rotationAngle = 0.0f;
    rotationSpeed = 0.0f;
    ResourceManager::LoadTransparentBmp(image, CHAR_BMP[type]);
}

void Player::TakeDamage(int amount) {
	//这里是一个用于处理玩家受到伤害的函数。它首先检查玩家是否处于死亡状态，如果是，则直接返回。然后，根据玩家的被动技能调整伤害值，例如如果玩家拥有“护盾减少”被动技能，则减少2点伤害。接着，计算实际吸收的伤害量，并更新护盾和生命值。如果生命值降至零或以下，则将速度设置为零，表示玩家死亡。
    if (Passive() == PASSIVE_SHIELD_REDUCE) amount -= 2;
    if (amount < 0) amount = 0;
    const int absorbed = amount < shield ? amount : shield;
    shield -= absorbed;
    hp -= amount - absorbed;
    if (hp < 0) hp = 0;
    if (hp == 0) {
        vx = 0.0f;
        vy = 0.0f;
    }
}

void Player::AddGold(int amount) {
	//这是一个用于增加玩家金币的函数。它将传入的金币数量添加到玩家当前的金币总数中。如果结果为负数，则将金币数量设置为零，确保玩家的金币不会为负值。
    coins += amount;
    if (coins < 0) coins = 0;
}

bool Player::CanBuyStrategy(StrategyType strategy) const {
	//这个函数用于检查玩家是否有足够的金币购买指定的策略。它首先检查策略类型是否有效（大于等于0），然后比较玩家当前的金币数量与该策略的成本。如果玩家有足够的金币，则返回true，表示可以购买该策略；否则返回false。
    return strategy >= 0 && coins >= STRATEGY_COSTS[strategy];
}

void Player::ApplyStrategy(StrategyType strategy) {
	//这个函数用于应用玩家选择的策略。
    // 它首先检查玩家是否有足够的金币购买该策略，如果不满足条件，则直接返回。然后，从玩家的金币中扣除策略的成本，并将当前激活的策略设置为所选策略。根据不同的策略类型，设置相应的标志位，以便在后续回合中触发特定效果。例如，如果选择了“一意待劳”策略，则将waitAndStrikeUsed标志设置为true；如果选择了“以战养战”策略，则将healOnHit标志设置为true；如果选择了“奎然不动”策略，则将standFirmNextTurn标志设置为true；如果选择了“乘胜追击”策略，则将pursuitNextTurn标志设置为true；如果选择了“经济封锁”策略，则将economicBlockadeActive标志设置为true，并将economicBlockadeTimer设置为3回合。
    if (!CanBuyStrategy(strategy)) return;
    AddGold(-STRATEGY_COSTS[strategy]);
    activeStrategy = strategy;
    if (strategy == YIYIDAILAO) waitAndStrikeUsed = true;
    if (strategy == YIZHANYANGZHAN) healOnHit = true;
    if (strategy == KUIRANBUDONG) standFirmNextTurn = true;
    if (strategy == CHENGSHENGZHUIJI) pursuitNextTurn = true;
    if (strategy == JINGJIFENGSUO) { economicBlockadeActive = true; economicBlockadeTimer = 3; }
}

void Player::ApplyTurnStartEffects() {
	//这个函数用于在每个回合开始时应用玩家的被动技能和策略效果。它首先调用ApplyPassiveTurnStart()函数来处理被动技能的效果，例如流血伤害。然后，根据玩家的策略标志位，应用相应的效果。例如，如果standFirmNextTurn为true，则将其设置为false，并激活standFirmActive标志，同时设置cannotMove为true，增加护盾值、金币和生命值。如果pursuitNextTurn为true，则将其设置为false，并将pursuitTurns设置为1。如果waitAndStrikeUsed为true，则将其设置为false，并将waitAndStrikeReady设置为true。最后，根据玩家的被动技能，设置shotsRemaining和penetrateSkipsRemaining的值，以便在本回合中使用。
    ApplyPassiveTurnStart();
    if (standFirmNextTurn) {
        standFirmNextTurn = false; standFirmActive = true; cannotMove = true;
        shield = 6; AddGold(2); hp += 5;
        if (hp > maxHp) hp = maxHp;
    }
    if (pursuitNextTurn) { pursuitNextTurn = false; pursuitTurns = 1; }
    if (waitAndStrikeUsed) { waitAndStrikeUsed = false; waitAndStrikeReady = true; }
    shotsRemaining = Passive() == PASSIVE_DOUBLE_SHOT ? 2 : 1;
    penetrateSkipsRemaining = Passive() == PASSIVE_PENETRATE ? 1 : 0;
}

void Player::ApplyPassiveTurnStart() {
	//函数用于在每个回合开始时应用玩家的被动技能效果。它检查玩家是否有流血效果（bleedTurns大于0），如果有，则减少流血回合数，并对玩家造成2点伤害。
    if (bleedTurns > 0) {
        --bleedTurns;
        TakeDamage(2);
    }
}

CharPassive Player::Passive() const {
	//函数用于获取玩家的被动技能类型。它根据玩家的角色类型（type）返回相应的被动技能枚举值（CharPassive）。
    return CHAR_PASSIVE[type];
}

void Player::Heal(int amount) {
	//这个函数用于为玩家恢复生命值。它将传入的恢复量添加到玩家当前的生命值（hp）中，并确保生命值不会超过最大生命值（maxHp）。
    hp += amount;
    if (hp > maxHp) hp = maxHp;
}

bool Player::HasShotsRemaining() const {
	//这个函数用于检查玩家是否还有剩余的射击次数。
    // 它返回一个布尔值，如果shotsRemaining大于0，则返回true，表示玩家还有射击机会；否则返回false，表示玩家已经用完了射击次数。
    return shotsRemaining > 0;
}

void Player::ConsumeShot() {
	//这个函数用于消耗玩家的一次射击机会。它首先检查shotsRemaining是否大于0，如果是，则将shotsRemaining减1，表示玩家使用了一次射击机会。如果shotsRemaining已经为0，则不会进行任何操作。
    if (shotsRemaining > 0) --shotsRemaining;
}

void Player::ResolveTurnEnd(bool hitEnemyThisTurn) {
	//这个函数用于在回合结束时处理玩家的状态和效果。它根据玩家的策略和被动技能，更新护盾值、回合计数器和其他状态标志。  
    if (waitAndStrikeReady && !hitEnemyThisTurn) shield = 3;
    waitAndStrikeReady = false;
    if (pursuitTurns > 0) { --pursuitTurns; doubleDamage = false; }
    if (standFirmActive) { standFirmActive = false; cannotMove = false; }
    if (economicBlockadeActive && --economicBlockadeTimer <= 0) economicBlockadeActive = false;
    healOnHit = false;
}

void Player::AddSpin(float amount) {
	//这个函数用于为玩家添加旋转速度。它将传入的旋转量（amount）加到当前的旋转速度（rotationSpeed）上，并确保旋转速度不会超过设定的最大值（0.45f）或最小值（-0.45f）。如果旋转速度超过这些限制，则将其限制在允许的范围内。
    rotationSpeed += amount;
    if (rotationSpeed > 0.45f) rotationSpeed = 0.45f;
    if (rotationSpeed < -0.45f) rotationSpeed = -0.45f;
}

void Player::UpdateRotation() {
	//用于更新玩家的旋转角度。
    // 它将当前的旋转速度（rotationSpeed）加到旋转角度（rotationAngle）上，然后将旋转速度乘以0.94f，以模拟摩擦力或阻力，使旋转速度逐渐减小。如果旋转速度的绝对值小于0.01f，则将其设置为0.0f，表示旋转已经停止。
    rotationAngle += rotationSpeed;
    rotationSpeed *= 0.94f;
    if (fabsf(rotationSpeed) < 0.01f) rotationSpeed = 0.0f;
}

void Player::DrawTeamRing(int team) const {
	//这个函数用于绘制玩家的团队环。它根据玩家的团队（team）设置不同的颜色，并在玩家的下方绘制一个椭圆形的环，表示玩家所属的团队。
    if (hp <= 0) return;
    setlinecolor(team == 0 ? RGB(70, 165, 255) : RGB(255, 80, 80));
    setlinestyle(PS_SOLID, SY(5));
    ellipse((int)(x - radius * 0.95f), (int)(y + radius * 0.55f),
        (int)(x + radius * 0.95f), (int)(y + radius * 1.08f));
    setlinestyle(PS_SOLID, 1);
}

void Player::Draw() const {
	//这个函数用于绘制玩家的图像和生命值。它首先检查玩家是否处于死亡状态，如果是，则直接返回。然后，根据玩家的图像加载状态，绘制玩家的图像或一个默认的圆形表示。接着，绘制玩家的生命值，包括一个心形图标和当前生命值与最大生命值的文本显示。
    if (hp <= 0) return;
    if (!image.loaded) {
        setfillcolor(RGB(180, 180, 220));
        solidcircle((int)x, (int)y, (int)radius);
        return;
    }
    const int iw = image.original.getwidth();
    const int ih = image.original.getheight();
    const float imageScale = radius * 2.0f / (float)(iw > ih ? iw : ih);
    const int width = (int)(iw * imageScale);
    const int height = (int)(ih * imageScale);
    if (rotationAngle != 0.0f) {
        IMAGE rotated;
        rotateimage(&rotated, &image.original, rotationAngle, TRANSPARENT_KEY, true, true);
        const float rotatedScale = imageScale;
        const int rw = (int)(rotated.getwidth() * rotatedScale);
        const int rh = (int)(rotated.getheight() * rotatedScale);
        ResourceManager::DrawTransparentImage(rotated, (int)x - rw / 2, (int)y - rh / 2, rw, rh);
    }
    else {
        ResourceManager::DrawTransparent(image, (int)x - width / 2, (int)y - height / 2, width, height);
    }
	//计算心形图标的位置和大小，并绘制心形图标和生命值文本。
    const int heartX = (int)(x - SF(25.0f));
    const int heartY = (int)(y + radius + SF(14.0f));
    const int heartR = SY(7);

    setlinecolor(RGB(120, 20, 35));
    setfillcolor(RGB(245, 60, 80));

    solidcircle(heartX - heartR / 2, heartY, heartR);
    solidcircle(heartX + heartR / 2, heartY, heartR);

    POINT heart[3] = { { heartX - heartR * 3 / 2, heartY + heartR / 2 }, { heartX + heartR * 3 / 2, heartY + heartR / 2 }, { heartX, heartY + heartR * 2 } };
    //心形位置
    solidpolygon(heart, 3);
    wchar_t hpText[32];
    swprintf_s(hpText, 32, L"%d/%d", hp, maxHp);

    setbkmode(TRANSPARENT);
    settextcolor(WHITE);
    
    settextstyle(SY(18), 0, L"微软雅黑");

    outtextxy(heartX + SX(18), heartY - SY(8), hpText);
}
