#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>

// 外部函数声明
extern const char* words_get_random(void);
extern void words_init(void);

// 初始化游戏状态
void game_init(GameState *game, Difficulty difficulty, const char *username) {
    memset(game, 0, sizeof(GameState));
    
    // 设置基本参数
    game->difficulty = difficulty;
    strncpy(game->username, username, MAX_USERNAME - 1);
    game->username[MAX_USERNAME - 1] = '\0';
    
    // 根据难度设置生命值
    switch (difficulty) {
        case DIFFICULTY_EASY:
            game->lives = 10;
            break;
        case DIFFICULTY_MEDIUM:
            game->lives = 7;
            break;
        case DIFFICULTY_HARD:
            game->lives = 5;
            break;
    }
    
    game->score = 0;
    game->correct_chars = 0;
    game->total_chars = 0;
    game->words_completed = 0;
    game->words_missed = 0;
    game->paused = false;
    game->running = false;
    game->wpm = 0.0;
    game->accuracy = 0.0;
    
    // 初始化所有字条为非激活状态
    for (int i = 0; i < MAX_WORDS; i++) {
        game->words[i].active = false;
        game->words[i].id = i;
    }
    
    // 初始化互斥锁
    pthread_mutex_init(&game->mutex, NULL);
    
    // 初始化词库
    words_init();
}

// 清理游戏资源
void game_cleanup(GameState *game) {
    pthread_mutex_destroy(&game->mutex);
}

// 开始游戏
void game_start(GameState *game) {
    game->running = true;
    game->paused = false;
    game->start_time = time(NULL);
    
    // 生成初始字条
    for (int i = 0; i < 3; i++) {
        game_spawn_word(game);
        usleep(500000); // 延迟0.5秒
    }
}

// 暂停游戏
void game_pause(GameState *game) {
    pthread_mutex_lock(&game->mutex);
    game->paused = true;
    pthread_mutex_unlock(&game->mutex);
}

// 继续游戏
void game_resume(GameState *game) {
    pthread_mutex_lock(&game->mutex);
    game->paused = false;
    pthread_mutex_unlock(&game->mutex);
}

// 停止游戏
void game_stop(GameState *game) {
    game->running = false;
    game->end_time = time(NULL);
    game_calculate_stats(game);
}

// 检查Y坐标是否与即将生成区域的字条重叠
static bool is_y_position_clear(GameState *game, int y, int min_distance) {
    // 只检查X坐标在屏幕右边界附近的字条（window_width - 100 到 window_width + 200）
    int spawn_zone_left = game->window_width > 0 ? (game->window_width - 100) : (SCREEN_WIDTH - 5);
    int spawn_zone_right = game->window_width > 0 ? (game->window_width + 200) : (SCREEN_WIDTH + 5);
    
    for (int i = 0; i < MAX_WORDS; i++) {
        if (game->words[i].active) {
            // 只检查在生成区域内的字条
            if (game->words[i].x >= spawn_zone_left && game->words[i].x <= spawn_zone_right) {
                int diff = abs(game->words[i].y - y);
                if (diff < min_distance) {
                    return false;  // 太近了
                }
            }
        }
    }
    return true;  // 位置安全
}

// 生成新字条
void game_spawn_word(GameState *game) {
    pthread_mutex_lock(&game->mutex);
    
    // 查找空闲的字条槽位
    for (int i = 0; i < MAX_WORDS; i++) {
        if (!game->words[i].active) {
            // 获取随机单词
            const char *word = words_get_random();
            strncpy(game->words[i].text, word, MAX_WORD_LENGTH - 1);
            game->words[i].text[MAX_WORD_LENGTH - 1] = '\0';
            
            // 设置初始位置（屏幕右侧外）
            // 如果是GUI模式（window_width > 0），使用窗口尺寸
            if (game->window_width > 0) {
                // X坐标从屏幕右边界外开始，增加随机偏移
                game->words[i].x = game->window_width + (rand() % 200) + 50;
                
                // Y坐标完全随机，不做碰撞检测
                game->words[i].y = (rand() % (game->window_height - 120)) + 60;
            } else {
                // 终端模式
                game->words[i].x = SCREEN_WIDTH - 2;
                game->words[i].y = (rand() % (SCREEN_HEIGHT - 8)) + 3;
            }
            
            // 根据难度设置速度（GUI模式速度更快）
            if (game->window_width > 0) {
                // GUI模式：像素移动
                switch (game->difficulty) {
                    case DIFFICULTY_EASY:
                        game->words[i].speed = 1;  // 很慢
                        break;
                    case DIFFICULTY_MEDIUM:
                        game->words[i].speed = 3;  // 中等
                        break;
                    case DIFFICULTY_HARD:
                        game->words[i].speed = 5;  // 快速
                        break;
                }
            } else {
                // 终端模式
                switch (game->difficulty) {
                    case DIFFICULTY_EASY:
                        game->words[i].speed = 1;
                        break;
                    case DIFFICULTY_MEDIUM:
                        game->words[i].speed = 2;
                        break;
                    case DIFFICULTY_HARD:
                        game->words[i].speed = 3;
                        break;
                }
            }
            
            game->words[i].active = true;
            break;
        }
    }
    
    pthread_mutex_unlock(&game->mutex);
}

// 更新游戏状态
void game_update(GameState *game) {
    if (game->paused || !game->running) {
        return;
    }
    
    pthread_mutex_lock(&game->mutex);
    
    // 更新所有激活的字条
    for (int i = 0; i < MAX_WORDS; i++) {
        if (game->words[i].active) {
            // 向左移动
            game->words[i].x -= game->words[i].speed;
            
            // 检查是否移出屏幕
            if (game->words[i].x < 0) {
                game->words[i].active = false;
                game->lives--;
                game->words_missed++;
                
                // 检查游戏是否结束
                if (game->lives <= 0) {
                    game->running = false;
                }
            }
        }
    }
    
    // 随机生成新字条（在持有锁的情况下直接生成，避免死锁）
    if (rand() % 100 < 15) { // 15% 概率生成新字条
        // 查找空闲的字条槽位
        for (int i = 0; i < MAX_WORDS; i++) {
            if (!game->words[i].active) {
                // 获取随机单词
                const char *word = words_get_random();
                strncpy(game->words[i].text, word, MAX_WORD_LENGTH - 1);
                game->words[i].text[MAX_WORD_LENGTH - 1] = '\0';
                
                // 设置初始位置（屏幕右侧外）
                if (game->window_width > 0) {
                    game->words[i].x = game->window_width + (rand() % 200) + 50;
                    game->words[i].y = (rand() % (game->window_height - 120)) + 60;
                } else {
                    game->words[i].x = SCREEN_WIDTH - 2;
                    game->words[i].y = (rand() % (SCREEN_HEIGHT - 8)) + 3;
                }
                
                // 根据难度设置速度
                if (game->window_width > 0) {
                    switch (game->difficulty) {
                        case DIFFICULTY_EASY:
                            game->words[i].speed = 1;
                            break;
                        case DIFFICULTY_MEDIUM:
                            game->words[i].speed = 3;
                            break;
                        case DIFFICULTY_HARD:
                            game->words[i].speed = 5;
                            break;
                    }
                } else {
                    switch (game->difficulty) {
                        case DIFFICULTY_EASY:
                            game->words[i].speed = 1;
                            break;
                        case DIFFICULTY_MEDIUM:
                            game->words[i].speed = 2;
                            break;
                        case DIFFICULTY_HARD:
                            game->words[i].speed = 3;
                            break;
                    }
                }
                
                game->words[i].active = true;
                break;
            }
        }
    }
    
    pthread_mutex_unlock(&game->mutex);
}

// 检查用户输入
bool game_check_input(GameState *game, const char *input) {
    if (!input || strlen(input) == 0) {
        return false;
    }
    
    pthread_mutex_lock(&game->mutex);
    
    bool found = false;
    
    // 查找匹配的字条
    for (int i = 0; i < MAX_WORDS; i++) {
        if (game->words[i].active && strcmp(game->words[i].text, input) == 0) {
            // 找到匹配的字条
            game->words[i].active = false;
            
            // 更新统计
            int word_len = strlen(input);
            game->correct_chars += word_len;
            game->total_chars += word_len;
            game->words_completed++;
            
            // 计算得分（根据难度和剩余位置）
            int position_bonus = game->words[i].x / 2;
            int difficulty_multiplier = game->difficulty;
            game->score += (word_len * 10 + position_bonus) * difficulty_multiplier;
            
            found = true;
            break;
        }
    }
    
    // 如果没找到匹配，记录错误
    if (!found) {
        game->total_chars += strlen(input);
    }
    
    pthread_mutex_unlock(&game->mutex);
    
    return found;
}

// 计算统计数据
void game_calculate_stats(GameState *game) {
    // 计算游戏时长（分钟）
    time_t current_time = game->end_time > 0 ? game->end_time : time(NULL);
    double duration_minutes = difftime(current_time, game->start_time) / 60.0;
    
    if (duration_minutes > 0.01) {  // 至少0.01分钟（0.6秒）
        // 计算 WPM (假设平均每个单词5个字符)
        game->wpm = (game->correct_chars / 5.0) / duration_minutes;
    } else {
        game->wpm = 0.0;
    }
    
    // 计算准确率
    if (game->total_chars > 0) {
        game->accuracy = (double)game->correct_chars / (double)game->total_chars * 100.0;
    } else {
        game->accuracy = 0.0;
    }
}

// 获取速度延迟（毫秒）
int game_get_speed_delay(Difficulty difficulty) {
    switch (difficulty) {
        case DIFFICULTY_EASY:
            return 50;  // 50ms - 20FPS
        case DIFFICULTY_MEDIUM:
            return 33;  // 33ms - 30FPS
        case DIFFICULTY_HARD:
            return 25;  // 25ms - 40FPS
        default:
            return 50;
    }
}

// 字条移动线程
void *word_movement_thread(void *arg) {
    GameState *game = (GameState *)arg;
    int delay = game_get_speed_delay(game->difficulty);
    
    while (game->running) {
        if (!game->paused) {
            game_update(game);
        }
        usleep(delay * 1000); // 转换为微秒
    }
    
    return NULL;
}
