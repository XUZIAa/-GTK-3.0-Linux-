#include "database.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SCORES_FILE "scores.txt"
#define MAX_RECORDS 100

// 初始化数据库（文件方式）
bool db_init(void) {
    // 检查文件是否存在，不存在则创建
    FILE *file = fopen(SCORES_FILE, "a");
    if (file == NULL) {
        fprintf(stderr, "无法创建成绩文件\n");
        return false;
    }
    fclose(file);
    return true;
}

// 关闭数据库（文件方式不需要关闭）
void db_close(void) {
    // 文件方式不需要关闭操作
}

// 保存成绩
bool db_save_score(const GameState *game) {
    if (!db) {
        fprintf(stderr, "数据库未初始化\n");
        return false;
    }
    
    const char *sql = 
        "INSERT INTO scores (username, score, wpm, accuracy, difficulty) "
        "VALUES (?, ?, ?, ?, ?);";
    
    sqlite3_stmt *stmt;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    
    if (rc != SQLITE_OK) {
        fprintf(stderr, "准备SQL语句失败: %s\n", sqlite3_errmsg(db));
        return false;
    }
    
    // 绑定参数
    sqlite3_bind_text(stmt, 1, game->username, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 2, game->score);
    sqlite3_bind_double(stmt, 3, game->wpm);
    sqlite3_bind_double(stmt, 4, game->accuracy);
    sqlite3_bind_int(stmt, 5, game->difficulty);
    
    // 执行
    rc = sqlite3_step(stmt);
    
    if (rc != SQLITE_DONE) {
        fprintf(stderr, "执行SQL失败: %s\n", sqlite3_errmsg(db));
        sqlite3_finalize(stmt);
        return false;
    }
    
    sqlite3_finalize(stmt);
    return true;
}

// 获取排行榜
int db_get_top_scores(ScoreRecord *records, int limit) {
    if (!db || !records) {
        return 0;
    }
    
    const char *sql = 
        "SELECT id, username, score, wpm, accuracy, difficulty, "
        "strftime('%Y-%m-%d %H:%M:%S', timestamp) as timestamp "
        "FROM scores "
        "ORDER BY score DESC "
        "LIMIT ?;";
    
    sqlite3_stmt *stmt;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    
    if (rc != SQLITE_OK) {
        fprintf(stderr, "准备SQL语句失败: %s\n", sqlite3_errmsg(db));
        return 0;
    }
    
    sqlite3_bind_int(stmt, 1, limit);
    
    int count = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW && count < limit) {
        records[count].id = sqlite3_column_int(stmt, 0);
        
        const char *username = (const char *)sqlite3_column_text(stmt, 1);
        strncpy(records[count].username, username, MAX_USERNAME - 1);
        records[count].username[MAX_USERNAME - 1] = '\0';
        
        records[count].score = sqlite3_column_int(stmt, 2);
        records[count].wpm = sqlite3_column_double(stmt, 3);
        records[count].accuracy = sqlite3_column_double(stmt, 4);
        records[count].difficulty = sqlite3_column_int(stmt, 5);
        
        const char *timestamp = (const char *)sqlite3_column_text(stmt, 6);
        strncpy(records[count].timestamp, timestamp, 31);
        records[count].timestamp[31] = '\0';
        
        count++;
    }
    
    sqlite3_finalize(stmt);
    return count;
}

// 获取用户成绩
int db_get_user_scores(const char *username, ScoreRecord *records, int limit) {
    if (!db || !records || !username) {
        return 0;
    }
    
    const char *sql = 
        "SELECT id, username, score, wpm, accuracy, difficulty, "
        "strftime('%Y-%m-%d %H:%M:%S', timestamp) as timestamp "
        "FROM scores "
        "WHERE username = ? "
        "ORDER BY score DESC "
        "LIMIT ?;";
    
    sqlite3_stmt *stmt;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    
    if (rc != SQLITE_OK) {
        fprintf(stderr, "准备SQL语句失败: %s\n", sqlite3_errmsg(db));
        return 0;
    }
    
    sqlite3_bind_text(stmt, 1, username, -1, SQLITE_STATIC);
    sqlite3_bind_int(stmt, 2, limit);
    
    int count = 0;
    while (sqlite3_step(stmt) == SQLITE_ROW && count < limit) {
        records[count].id = sqlite3_column_int(stmt, 0);
        
        const char *user = (const char *)sqlite3_column_text(stmt, 1);
        strncpy(records[count].username, user, MAX_USERNAME - 1);
        records[count].username[MAX_USERNAME - 1] = '\0';
        
        records[count].score = sqlite3_column_int(stmt, 2);
        records[count].wpm = sqlite3_column_double(stmt, 3);
        records[count].accuracy = sqlite3_column_double(stmt, 4);
        records[count].difficulty = sqlite3_column_int(stmt, 5);
        
        const char *timestamp = (const char *)sqlite3_column_text(stmt, 6);
        strncpy(records[count].timestamp, timestamp, 31);
        records[count].timestamp[31] = '\0';
        
        count++;
    }
    
    sqlite3_finalize(stmt);
    return count;
}

// 获取用户最佳成绩
bool db_get_user_best_score(const char *username, ScoreRecord *record) {
    if (!db || !record || !username) {
        return false;
    }
    
    const char *sql = 
        "SELECT id, username, score, wpm, accuracy, difficulty, "
        "strftime('%Y-%m-%d %H:%M:%S', timestamp) as timestamp "
        "FROM scores "
        "WHERE username = ? "
        "ORDER BY score DESC "
        "LIMIT 1;";
    
    sqlite3_stmt *stmt;
    int rc = sqlite3_prepare_v2(db, sql, -1, &stmt, NULL);
    
    if (rc != SQLITE_OK) {
        fprintf(stderr, "准备SQL语句失败: %s\n", sqlite3_errmsg(db));
        return false;
    }
    
    sqlite3_bind_text(stmt, 1, username, -1, SQLITE_STATIC);
    
    bool found = false;
    if (sqlite3_step(stmt) == SQLITE_ROW) {
        record->id = sqlite3_column_int(stmt, 0);
        
        const char *user = (const char *)sqlite3_column_text(stmt, 1);
        strncpy(record->username, user, MAX_USERNAME - 1);
        record->username[MAX_USERNAME - 1] = '\0';
        
        record->score = sqlite3_column_int(stmt, 2);
        record->wpm = sqlite3_column_double(stmt, 3);
        record->accuracy = sqlite3_column_double(stmt, 4);
        record->difficulty = sqlite3_column_int(stmt, 5);
        
        const char *timestamp = (const char *)sqlite3_column_text(stmt, 6);
        strncpy(record->timestamp, timestamp, 31);
        record->timestamp[31] = '\0';
        
        found = true;
    }
    
    sqlite3_finalize(stmt);
    return found;
}

// 打印排行榜（调试用）
void db_print_rankings(void) {
    ScoreRecord records[10];
    int count = db_get_top_scores(records, 10);
    
    printf("\n=== 排行榜 TOP %d ===\n", count);
    printf("%-4s %-20s %-8s %-8s %-10s %-10s %s\n", 
           "排名", "用户名", "得分", "难度", "WPM", "准确率", "时间");
    printf("-------------------------------------------------------------------\n");
    
    for (int i = 0; i < count; i++) {
        const char *diff_str;
        switch (records[i].difficulty) {
            case DIFFICULTY_EASY: diff_str = "简单"; break;
            case DIFFICULTY_MEDIUM: diff_str = "中等"; break;
            case DIFFICULTY_HARD: diff_str = "困难"; break;
            default: diff_str = "未知"; break;
        }
        
        printf("%-4d %-20s %-8d %-8s %-10.1f %-9.1f%% %s\n",
               i + 1,
               records[i].username,
               records[i].score,
               diff_str,
               records[i].wpm,
               records[i].accuracy,
               records[i].timestamp);
    }
    printf("\n");
}
