#ifndef ACHIEVEMENTS_H
#define ACHIEVEMENTS_H

#include <stdbool.h>
#include "game.h"

// 成就ID
typedef enum {
    ACHIEVEMENT_FIRST_GAME = 0,      // 新手上路
    ACHIEVEMENT_WPM_50,              // 速度之星
    ACHIEVEMENT_WPM_80,              // 打字高手
    ACHIEVEMENT_PERFECT,             // 完美主义
    ACHIEVEMENT_COMBO_10,            // 连击大师
    ACHIEVEMENT_SCORE_1000,          // 王者荣耀
    ACHIEVEMENT_GAMES_100,           // 百战老将
    ACHIEVEMENT_HARD_MODE,           // 困难征服者
    ACHIEVEMENT_COUNT
} AchievementID;

// 成就数据
typedef struct {
    AchievementID id;
    const char *icon;
    const char *name;
    const char *desc;
    const char *condition;
    bool unlocked;
} Achievement;

// 初始化成就系统
void achievements_init(void);

// 保存成就数据
void achievements_save(void);

// 加载成就数据
void achievements_load(void);

// 检查并解锁成就
void achievements_check(GameState *game);

// 获取成就
Achievement* achievements_get(AchievementID id);

// 获取所有成就
Achievement* achievements_get_all(void);

// 解锁成就
void achievements_unlock(AchievementID id);

// 检查成就是否解锁
bool achievements_is_unlocked(AchievementID id);

#endif
