#include "achievements.h"
#include <stdio.h>
#include <string.h>

#define ACHIEVEMENTS_FILE "achievements.txt"

static Achievement achievements[ACHIEVEMENT_COUNT] = {
    {ACHIEVEMENT_FIRST_GAME, "🎯", "新手上路", "完成第一局游戏", "完成任意难度游戏", false},
    {ACHIEVEMENT_WPM_50, "⚡", "速度之星", "WPM达到50", "在一局游戏中WPM≥50", false},
    {ACHIEVEMENT_WPM_80, "🔥", "打字高手", "WPM达到80", "在一局游戏中WPM≥80", false},
    {ACHIEVEMENT_PERFECT, "💎", "完美主义", "准确率100%", "一局游戏零失误", false},
    {ACHIEVEMENT_COMBO_10, "🎖️", "连击大师", "连续输入10个正确", "不间断正确输入", false},
    {ACHIEVEMENT_SCORE_1000, "👑", "王者荣耀", "得分超过1000", "单局得分≥1000", false},
    {ACHIEVEMENT_GAMES_100, "🌟", "百战老将", "累计完成100局", "游戏总局数≥100", false},
    {ACHIEVEMENT_HARD_MODE, "💪", "困难征服者", "困难模式通关", "困难难度完成游戏", false},
};

static int total_games_played = 0;

// 初始化成就系统
void achievements_init(void) {
    achievements_load();
}

// 保存成就数据
void achievements_save(void) {
    FILE *file = fopen(ACHIEVEMENTS_FILE, "w");
    if (!file) {
        return;
    }
    
    // 保存总游戏局数
    fprintf(file, "total_games=%d\n", total_games_played);
    
    // 保存每个成就的解锁状态
    for (int i = 0; i < ACHIEVEMENT_COUNT; i++) {
        fprintf(file, "%d=%d\n", i, achievements[i].unlocked ? 1 : 0);
    }
    
    fclose(file);
}

// 加载成就数据
void achievements_load(void) {
    FILE *file = fopen(ACHIEVEMENTS_FILE, "r");
    if (!file) {
        return;
    }
    
    char line[256];
    while (fgets(line, sizeof(line), file)) {
        if (strncmp(line, "total_games=", 12) == 0) {
            sscanf(line + 12, "%d", &total_games_played);
        } else {
            int id, unlocked;
            if (sscanf(line, "%d=%d", &id, &unlocked) == 2) {
                if (id >= 0 && id < ACHIEVEMENT_COUNT) {
                    achievements[id].unlocked = (unlocked == 1);
                }
            }
        }
    }
    
    fclose(file);
}

// 解锁成就
void achievements_unlock(AchievementID id) {
    if (id >= 0 && id < ACHIEVEMENT_COUNT) {
        if (!achievements[id].unlocked) {
            achievements[id].unlocked = true;
            achievements_save();
        }
    }
}

// 检查成就是否解锁
bool achievements_is_unlocked(AchievementID id) {
    if (id >= 0 && id < ACHIEVEMENT_COUNT) {
        return achievements[id].unlocked;
    }
    return false;
}

// 获取成就
Achievement* achievements_get(AchievementID id) {
    if (id >= 0 && id < ACHIEVEMENT_COUNT) {
        return &achievements[id];
    }
    return NULL;
}

// 获取所有成就
Achievement* achievements_get_all(void) {
    return achievements;
}

// 检查并解锁成就
void achievements_check(GameState *game) {
    if (!game) return;
    
    // 增加游戏局数
    total_games_played++;
    
    // 新手上路 - 完成第一局游戏
    if (total_games_played >= 1) {
        achievements_unlock(ACHIEVEMENT_FIRST_GAME);
    }
    
    // 速度之星 - WPM达到50
    if (game->wpm >= 50.0) {
        achievements_unlock(ACHIEVEMENT_WPM_50);
    }
    
    // 打字高手 - WPM达到80
    if (game->wpm >= 80.0) {
        achievements_unlock(ACHIEVEMENT_WPM_80);
    }
    
    // 完美主义 - 准确率100%
    if (game->accuracy >= 100.0 && game->words_completed > 0) {
        achievements_unlock(ACHIEVEMENT_PERFECT);
    }
    
    // 连击大师 - 连续输入10个正确
    if (game->words_completed >= 10 && game->words_missed == 0) {
        achievements_unlock(ACHIEVEMENT_COMBO_10);
    }
    
    // 王者荣耀 - 得分超过1000
    if (game->score >= 1000) {
        achievements_unlock(ACHIEVEMENT_SCORE_1000);
    }
    
    // 百战老将 - 累计完成100局
    if (total_games_played >= 100) {
        achievements_unlock(ACHIEVEMENT_GAMES_100);
    }
    
    // 困难征服者 - 困难模式通关
    if (game->difficulty == DIFFICULTY_HARD && game->words_completed >= 10) {
        achievements_unlock(ACHIEVEMENT_HARD_MODE);
    }
    
    achievements_save();
}
