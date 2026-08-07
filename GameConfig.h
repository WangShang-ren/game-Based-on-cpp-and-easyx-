#pragma once

#include <windows.h>//这个库是Windows操作系统的核心头文件，提供了用于Windows应用程序开发的基本数据类型、宏和函数声明。
//这个头文件定义了游戏的配置和常量，包括游戏状态、角色类型、策略类型、被动技能、场地物品和障碍物等。
// 它还包含了一些用于屏幕坐标转换和物理参数的常量，以及一些外部变量和函数声明，用于在游戏中使用。
enum GameState {//游戏状态机的枚举，表示游戏的不同状态
    MENU, 
    CHAR_SELECT_P1,
    CHAR_SELECT_P2, 
    GALLERY,
    OPERATOR_SELECT,
    STRATEGY_SELECT,
    AIMING,
    MOVING, 
    GAME_OVER
};

const int CHAR_COUNT = 6;//游戏中角色的总数
const int PLAYER_COUNT = 4;//玩家总数

enum CharType { BUBBLE = 0, RED_SEAL = 1, STRONG_SEAL = 2, TRAN = 3, YELL = 4, DOUBLE_SEAL = 5 };

enum StrategyType {//策略类型的枚举，表示不同的策略
    ST_NONE = -1, YIYIDAILAO = 0, YIZHANYANGZHAN = 1,
    KUIRANBUDONG = 2, CHENGSHENGZHUIJI = 3, JINGJIFENGSUO = 4
};

enum CharPassive {//角色被动技能的枚举，表示不同的被动技能
    PASSIVE_SHIELD_REDUCE,
    PASSIVE_DOUBLE_DAMAGE_STOP,
    PASSIVE_ALLY_HEAL,
    PASSIVE_PENETRATE,
    PASSIVE_KNOCKBACK,
    PASSIVE_DOUBLE_SHOT
};

struct StrategyDef {//策略定义结构体，包含策略的名称和描述
    const wchar_t* name;
    const wchar_t* desc;
};

extern int SCREEN_W;
extern int SCREEN_H;
extern float SCALE;

inline int SX(int baseX) { return (int)(baseX * SCREEN_W / 1920.0f); }
inline int SY(int baseY) { return (int)(baseY * SCREEN_H / 1080.0f); }
inline float SF(float baseValue) { return baseValue * SCALE; }

// 速度手感主要调这几项：MAX_POWER 决定最大初速度，BASE_SPEED_COEFFICIENT 决定整体发射倍率。
// 摩擦越小停得越快；

const float FRICTION_NORMAL = 0.992f;//弱摩擦下，速度每帧乘以 FRICTION_NORMAL

const float FRICTION_HIGH = 0.730f;//强摩擦下，速度每帧乘以 FRICTION_HIGH
const float FRICTION_THRESHOLD = 4.5f;//低于 FRICTION_THRESHOLD 后使用强摩擦

const float SNAP_THRESHOLD = 5.0f;//低于 SNAP_THRESHOLD 直接停住
const float STOP_THRESHOLD = 0.2f;//低于 STOP_THRESHOLD 以下计数，连续 STOP_FRAMES 帧停下则归零
const int STOP_FRAMES = 3;//连续 STOP_FRAMES 帧停下则归零

const float MAX_POWER = 100.0f;// 最大初速度
const float MAX_DRAG = 180.0f;// 最大拖拽距离，控制拖多远达到满力度

const float BASE_SPEED_COEFFICIENT = 0.25f;
// 碰撞动量保留系数：1.0 接近完全弹性；越小，撞墙/撞人/撞障碍后速度损失越明显。
const float WALL_RESTITUTION = 0.82f;//  碰撞墙壁的动量保留系数
const float PLAYER_RESTITUTION = 0.88f;//  碰撞玩家的动量保留系数
const float OBSTACLE_RESTITUTION = 0.65f;//  碰撞障碍物的动量保留系数
const int INTEREST_GOLD_LIMIT = 5;// 超过该金币数后不会再获得利息金币
const COLORREF TRANSPARENT_KEY = RGB(185, 122, 86);// 透明色键，用于处理图像的透明部分

enum ItemType { ITEM_NONE = -1, ITEM_GOLD = 0, ITEM_HEAL = 1, ITEM_SHIELD = 2, ITEM_BOOST = 3 };
enum ObstacleShape { OB_NONE = -1, OB_CIRCLE = 0, OB_RECT = 1, OB_DIAMOND = 2 };

struct FieldItem {//场地物品结构体，包含物品的状态、类型和位置等信息
    bool active;
    ItemType type;
    float x, y, radius;
};

struct FieldObstacle {//场地障碍物结构体，包含障碍物的状态、形状、位置和耐久度等信息
    bool active;
    ObstacleShape shape;
    float x, y, radius, halfW, halfH;
    int durability;
};

struct FieldTrap {
    bool active;
    float x, y, radius;
    int damage;
};

extern const wchar_t* CHAR_NAMES[CHAR_COUNT];
extern const int CHAR_HP[CHAR_COUNT];
extern const int CHAR_DMG[CHAR_COUNT];
extern const CharPassive CHAR_PASSIVE[CHAR_COUNT];
extern const wchar_t* CHAR_BMP[CHAR_COUNT];
extern const StrategyDef STRATEGIES[5];
extern const int STRATEGY_COSTS[5];
