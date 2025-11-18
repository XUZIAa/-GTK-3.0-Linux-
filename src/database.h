#ifndef DATABASE_H
#define DATABASE_H

#include <stdbool.h>
#include "game.h"

// 数据库文件名
#define DB_FILE "typing_practice.db"

// 用户成绩记录
typedef struct {
    int id;
    char username[MAX_USERNAME];
    int score;
    double wpm;
    double accuracy;
    int difficulty;
    char timestamp[32];
} ScoreRecord;

// 函数声明
bool db_init(void);
void db_close(void);
bool db_save_score(const GameState *game);
int db_get_top_scores(ScoreRecord *records, int limit);
int db_get_user_scores(const char *username, ScoreRecord *records, int limit);
bool db_get_user_best_score(const char *username, ScoreRecord *record);
void db_print_rankings(void);

#endif // DATABASE_H
