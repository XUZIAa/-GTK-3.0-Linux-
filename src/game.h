#ifndef GAME_H
#define GAME_H

#include <pthread.h>
#include <stdbool.h>
#include <time.h>

// 常量定义
#define MAX_WORDS 10           // 最大同时显示的字条数
#define MAX_WORD_LENGTH 30     // 单个字条最大长度
#define MAX_USERNAME 50        // 用户名最大长度
#define SCREEN_WIDTH 80        // 屏幕宽度
#define SCREEN_HEIGHT 24       // 屏幕高度

// 难度级别
typedef enum {
    DIFFICULTY_EASY = 1,
    DIFFICULTY_MEDIUM = 2,
    DIFFICULTY_HARD = 3
} Difficulty;

// 字条结构
typedef struct {
    char text[MAX_WORD_LENGTH];  // 字条内容
    int x;                        // X 坐标
    int y;                        // Y 坐标
    bool active;                  // 是否激活
    int speed;                    // 移动速度
    int id;                       // 字条ID
} Word;

// 游戏状态
typedef struct {
    char username[MAX_USERNAME];  // 用户名
    int score;                    // 得分
    int lives;                    // 生命值
    Difficulty difficulty;        // 难度级别
    bool running;                 // 是否运行中
    bool paused;                  // 是否暂停
    Word words[MAX_WORDS];        // 字条数组
    int words_completed;          // 完成的字条数
    int words_missed;             // 错过的字条数
    int correct_chars;            // 正确字符数
    int total_chars;              // 总字符数
    time_t start_time;            // 开始时间
    time_t end_time;              // 结束时间
    double wpm;                   // 每分钟字数
    double accuracy;              // 准确率
    
    // GUI窗口尺寸（像素）
    int window_width;             // 窗口宽度
    int window_height;            // 窗口高度
    
    pthread_mutex_t mutex;        // 互斥锁
} GameState;

// 函数声明
void game_init(GameState *game, Difficulty difficulty, const char *username);
void game_cleanup(GameState *game);
void game_start(GameState *game);
void game_pause(GameState *game);
void game_resume(GameState *game);
void game_stop(GameState *game);
void game_update(GameState *game);
void game_spawn_word(GameState *game);
bool game_check_input(GameState *game, const char *input);
void game_calculate_stats(GameState *game);
int game_get_speed_delay(Difficulty difficulty);
void *word_movement_thread(void *arg);

#endif // GAME_H
