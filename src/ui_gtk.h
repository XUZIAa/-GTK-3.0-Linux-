/*
 * GTK+ UI 头文件
 */

#ifndef UI_GTK_H
#define UI_GTK_H

#include <gtk/gtk.h>
#include "game.h"

// 游戏画布结构
typedef struct {
    GtkWidget *drawing_area;
    GameState *game;
    guint animation_timer;
    guint game_timer;
    gpointer app_data;
    
    // 粒子效果
    int particle_count;
    struct {
        double x, y;
        double vx, vy;
        double alpha;
        int lifetime;
    } particles[100];
} GameCanvas;

// 创建游戏窗口
GtkWidget* create_game_window(GameState *game, gpointer app_data);

// 创建排行榜树形视图
GtkWidget* create_rankings_tree_view(void);

// 加载排行榜数据
void load_rankings_data(GtkTreeView *tree_view);

// 游戏画布相关函数
GameCanvas* game_canvas_new(GameState *game, gpointer app_data);
void game_canvas_start_animation(GameCanvas *canvas);
void game_canvas_stop_animation(GameCanvas *canvas);

#endif // UI_GTK_H
