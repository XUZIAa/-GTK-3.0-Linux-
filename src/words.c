#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>

// 词库 - 包含常用的Linux命令和编程术语
static const char *word_bank[] = {
    "linux", "ubuntu", "debian", "centos", "fedora",
    "kernel", "shell", "bash", "terminal", "console",
    "grep", "sed", "awk", "find", "chmod",
    "sudo", "apt", "yum", "dnf", "pacman",
    "gcc", "make", "cmake", "git", "vim",
    "emacs", "nano", "cat", "less", "more",
    "tar", "gzip", "zip", "unzip", "wget",
    "curl", "ssh", "scp", "rsync", "ping",
    "ifconfig", "netstat", "ps", "top", "htop",
    "kill", "killall", "systemctl", "service", "cron",
    "python", "java", "javascript", "typescript", "golang",
    "rust", "cpp", "programming", "coding", "debug",
    "compile", "execute", "function", "variable", "pointer",
    "array", "struct", "class", "object", "method",
    "thread", "process", "mutex", "semaphore", "socket",
    "network", "protocol", "http", "https", "tcp",
    "udp", "ip", "dns", "firewall", "security",
    "encryption", "hash", "algorithm", "database", "sql",
    "select", "insert", "update", "delete", "join",
    "index", "query", "table", "column", "row",
    "file", "directory", "path", "permission", "owner",
    "group", "user", "root", "home", "etc",
    "var", "tmp", "usr", "bin", "lib",
    "include", "header", "source", "binary", "library"
};

static const int word_bank_size = sizeof(word_bank) / sizeof(word_bank[0]);
static bool random_initialized = false;

// 初始化随机数生成器
void words_init(void) {
    if (!random_initialized) {
        srand((unsigned int)time(NULL));
        random_initialized = true;
    }
}

// 获取随机单词
const char* words_get_random(void) {
    if (!random_initialized) {
        words_init();
    }
    
    int index = rand() % word_bank_size;
    return word_bank[index];
}

// 从文件加载词库（可选功能）
int words_load_from_file(const char *filename, char ***words_out) {
    FILE *file = fopen(filename, "r");
    if (!file) {
        return 0;
    }
    
    // 计算文件中的单词数
    int count = 0;
    char buffer[256];
    while (fgets(buffer, sizeof(buffer), file)) {
        if (strlen(buffer) > 1) {
            count++;
        }
    }
    
    if (count == 0) {
        fclose(file);
        return 0;
    }
    
    // 分配内存
    char **words = (char **)malloc(count * sizeof(char *));
    if (!words) {
        fclose(file);
        return 0;
    }
    
    // 重新读取文件
    rewind(file);
    int i = 0;
    while (fgets(buffer, sizeof(buffer), file) && i < count) {
        // 移除换行符
        buffer[strcspn(buffer, "\n")] = 0;
        
        if (strlen(buffer) > 0) {
            words[i] = strdup(buffer);
            if (words[i]) {
                i++;
            }
        }
    }
    
    fclose(file);
    *words_out = words;
    return i;
}

// 释放从文件加载的词库
void words_free_loaded(char **words, int count) {
    if (!words) return;
    
    for (int i = 0; i < count; i++) {
        free(words[i]);
    }
    free(words);
}
