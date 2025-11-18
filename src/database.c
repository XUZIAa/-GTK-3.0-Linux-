#include "database.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SCORES_FILE "scores.txt"
#define MAX_RECORDS 100


bool db_init(void) {
    FILE *file = fopen(SCORES_FILE, "a");
    if (file == NULL) {
        fprintf(stderr, "无法创建成绩文件\n");
        return false;
    }
    fclose(file);
    return true;
}

// 关闭数据库
void db_close(void) {
    // 文件方式不需要关闭操作
}

// 保存成绩
bool db_save_score(const GameState *game) {
    FILE *file = fopen(SCORES_FILE, "a");
    if (file == NULL) {
        fprintf(stderr, "无法打开成绩文件\n");
        return false;
    }
    
    // 获取当前时间
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char timestamp[32];
    strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", t);
    
    // 格式: username|score|wpm|accuracy|difficulty|timestamp
    fprintf(file, "%s|%d|%.1f|%.1f|%d|%s\n",
            game->username,
            game->score,
            game->wpm,
            game->accuracy,
            game->difficulty,
            timestamp);
    
    fclose(file);
    return true;
}

// 获取排行榜
int db_get_top_scores(ScoreRecord *records, int limit) {
    FILE *file = fopen(SCORES_FILE, "r");
    if (file == NULL) {
        return 0;
    }
    
    // 读取所有记录
    ScoreRecord all_records[MAX_RECORDS];
    int total_count = 0;
    char line[256];
    
    while (fgets(line, sizeof(line), file) && total_count < MAX_RECORDS) {
        ScoreRecord *rec = &all_records[total_count];
        
        // 解析行: username|score|wpm|accuracy|difficulty|timestamp
        char *token = strtok(line, "|");
        if (token) strncpy(rec->username, token, MAX_USERNAME - 1);
        
        token = strtok(NULL, "|");
        if (token) rec->score = atoi(token);
        
        token = strtok(NULL, "|");
        if (token) rec->wpm = atof(token);
        
        token = strtok(NULL, "|");
        if (token) rec->accuracy = atof(token);
        
        token = strtok(NULL, "|");
        if (token) rec->difficulty = atoi(token);
        
        token = strtok(NULL, "|\n");
        if (token) strncpy(rec->timestamp, token, 31);
        
        rec->id = total_count + 1;
        total_count++;
    }
    
    fclose(file);
    
    // 按分数排序（冒泡排序）
    for (int i = 0; i < total_count - 1; i++) {
        for (int j = 0; j < total_count - i - 1; j++) {
            if (all_records[j].score < all_records[j + 1].score) {
                ScoreRecord temp = all_records[j];
                all_records[j] = all_records[j + 1];
                all_records[j + 1] = temp;
            }
        }
    }
    
    // 复制前limit条记录
    int count = (total_count < limit) ? total_count : limit;
    for (int i = 0; i < count; i++) {
        records[i] = all_records[i];
    }
    
    return count;
}

// 获取用户成绩
int db_get_user_scores(const char *username, ScoreRecord *records, int limit) {
    FILE *file = fopen(SCORES_FILE, "r");
    if (file == NULL) {
        return 0;
    }
    
    // 读取匹配用户的记录
    ScoreRecord user_records[MAX_RECORDS];
    int total_count = 0;
    char line[256];
    
    while (fgets(line, sizeof(line), file) && total_count < MAX_RECORDS) {
        ScoreRecord rec;
        
        // 解析行
        char *token = strtok(line, "|");
        if (token) strncpy(rec.username, token, MAX_USERNAME - 1);
        
        // 只保存匹配的用户
        if (strcmp(rec.username, username) != 0) {
            continue;
        }
        
        token = strtok(NULL, "|");
        if (token) rec.score = atoi(token);
        
        token = strtok(NULL, "|");
        if (token) rec.wpm = atof(token);
        
        token = strtok(NULL, "|");
        if (token) rec.accuracy = atof(token);
        
        token = strtok(NULL, "|");
        if (token) rec.difficulty = atoi(token);
        
        token = strtok(NULL, "|\n");
        if (token) strncpy(rec.timestamp, token, 31);
        
        rec.id = total_count + 1;
        user_records[total_count] = rec;
        total_count++;
    }
    
    fclose(file);
    
    // 按分数排序
    for (int i = 0; i < total_count - 1; i++) {
        for (int j = 0; j < total_count - i - 1; j++) {
            if (user_records[j].score < user_records[j + 1].score) {
                ScoreRecord temp = user_records[j];
                user_records[j] = user_records[j + 1];
                user_records[j + 1] = temp;
            }
        }
    }
    
    // 复制前limit条记录
    int count = (total_count < limit) ? total_count : limit;
    for (int i = 0; i < count; i++) {
        records[i] = user_records[i];
    }
    
    return count;
}

// 删除成绩记录
bool db_delete_score(int id) {
    // 文件方式删除比较复杂，暂不实现
    (void)id;
    return false;
}

// 清空所有成绩
bool db_clear_scores(void) {
    FILE *file = fopen(SCORES_FILE, "w");
    if (file == NULL) {
        return false;
    }
    fclose(file);
    return true;
}
