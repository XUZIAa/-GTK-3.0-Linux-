/*
 * GTK+ UI 实现
 */

#include "ui_gtk.h"
#include "database.h"
#include "achievements.h"
#include <cairo.h>
#include <math.h>
#include <string.h>

// 前向声明
static void on_quit_game(GtkWidget *widget, gpointer data);
static gboolean show_game_over_dialog(gpointer data);

// 绘制游戏画布
static gboolean on_draw_canvas(GtkWidget *widget, cairo_t *cr, gpointer data) {
    GameCanvas *canvas = (GameCanvas *)data;
    GameState *game = canvas->game;
    
    int width = gtk_widget_get_allocated_width(widget);
    int height = gtk_widget_get_allocated_height(widget);
    
    // 绘制渐变背景
    cairo_pattern_t *gradient = cairo_pattern_create_linear(0, 0, 0, height);
    cairo_pattern_add_color_stop_rgb(gradient, 0, 0.1, 0.1, 0.2);
    cairo_pattern_add_color_stop_rgb(gradient, 1, 0.15, 0.15, 0.25);
    cairo_set_source(cr, gradient);
    cairo_paint(cr);
    cairo_pattern_destroy(gradient);
    
    // 绘制网格线（装饰）
    cairo_set_source_rgba(cr, 0.2, 0.2, 0.3, 0.3);
    cairo_set_line_width(cr, 1);
    for (int i = 0; i < width; i += 50) {
        cairo_move_to(cr, i, 0);
        cairo_line_to(cr, i, height);
    }
    for (int i = 0; i < height; i += 50) {
        cairo_move_to(cr, 0, i);
        cairo_line_to(cr, width, i);
    }
    cairo_stroke(cr);
    
    // 绘制字条（使用Pango支持中文）
    // 先创建Pango对象（在锁外）
    PangoLayout *layout = pango_cairo_create_layout(cr);
    PangoFontDescription *font_desc = pango_font_description_from_string("Sans 20");
    pango_layout_set_font_description(layout, font_desc);
    
    // 复制字条数据（在锁内）
    typedef struct {
        bool active;
        int x, y;
        char text[64];
    } WordCopy;
    WordCopy words_copy[MAX_WORDS];
    
    pthread_mutex_lock(&game->mutex);
    for (int i = 0; i < MAX_WORDS; i++) {
        words_copy[i].active = game->words[i].active;
        words_copy[i].x = game->words[i].x;
        words_copy[i].y = game->words[i].y;
        if (game->words[i].active) {
            strncpy(words_copy[i].text, game->words[i].text, 63);
            words_copy[i].text[63] = '\0';
        }
    }
    pthread_mutex_unlock(&game->mutex);
    
    // 绘制字条（在锁外）
    for (int i = 0; i < MAX_WORDS; i++) {
        if (!words_copy[i].active) continue;
        
        int x = words_copy[i].x;
        int y = words_copy[i].y;
        
        pango_layout_set_text(layout, words_copy[i].text, -1);
        
        // 绘制阴影
        cairo_set_source_rgba(cr, 0, 0, 0, 0.5);
        cairo_move_to(cr, x + 2, y + 2);
        pango_cairo_show_layout(cr, layout);
        
        // 绘制字条
        cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
        cairo_move_to(cr, x, y);
        pango_cairo_show_layout(cr, layout);
    }
    
    pango_font_description_free(font_desc);
    g_object_unref(layout);
    
    // 绘制粒子效果
    for (int i = 0; i < canvas->particle_count; i++) {
        if (canvas->particles[i].lifetime <= 0) continue;
        
        cairo_arc(cr, canvas->particles[i].x, canvas->particles[i].y, 
                 3, 0, 2 * M_PI);
        cairo_set_source_rgba(cr, 1.0, 0.8, 0.0, canvas->particles[i].alpha);
        cairo_fill(cr);
    }
    
    // 如果游戏暂停，显示暂停文字
    if (game->paused) {
        cairo_set_source_rgba(cr, 0, 0, 0, 0.7);
        cairo_paint(cr);
        
        // 使用Pango渲染暂停文字
        PangoLayout *pause_layout = pango_cairo_create_layout(cr);
        PangoFontDescription *pause_font = pango_font_description_from_string("Sans Bold 48");
        pango_layout_set_font_description(pause_layout, pause_font);
        pango_layout_set_text(pause_layout, "游戏暂停", -1);
        
        int text_width, text_height;
        pango_layout_get_pixel_size(pause_layout, &text_width, &text_height);
        
        cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
        cairo_move_to(cr, (width - text_width) / 2, height / 2 - text_height);
        pango_cairo_show_layout(cr, pause_layout);
        
        // 提示文字
        pango_font_description_free(pause_font);
        pause_font = pango_font_description_from_string("Sans 20");
        pango_layout_set_font_description(pause_layout, pause_font);
        pango_layout_set_text(pause_layout, "按空格键继续", -1);
        pango_layout_get_pixel_size(pause_layout, &text_width, &text_height);
        
        cairo_move_to(cr, (width - text_width) / 2, height / 2 + 20);
        pango_cairo_show_layout(cr, pause_layout);
        
        pango_font_description_free(pause_font);
        g_object_unref(pause_layout);
    }
    
    return FALSE;
}

// 动画定时器回调（60FPS）
static gboolean on_animation_tick(gpointer data) {
    GameCanvas *canvas = (GameCanvas *)data;
    
    if (!canvas || !canvas->game || !canvas->drawing_area) {
        return FALSE;
    }
    
    GameState *game = canvas->game;
    
    if (!game->running) {
        return FALSE;  // 停止定时器
    }
    
    if (!game->paused) {
        // 更新粒子效果
        for (int i = 0; i < canvas->particle_count && i < 100; i++) {
            if (canvas->particles[i].lifetime <= 0) continue;
            
            canvas->particles[i].x += canvas->particles[i].vx;
            canvas->particles[i].y += canvas->particles[i].vy;
            canvas->particles[i].vy += 0.2;  // 重力
            canvas->particles[i].alpha -= 0.02;
            canvas->particles[i].lifetime--;
            
            if (canvas->particles[i].alpha <= 0) {
                canvas->particles[i].lifetime = 0;
            }
        }
    }
    
    // 重绘画布
    if (GTK_IS_WIDGET(canvas->drawing_area)) {
        gtk_widget_queue_draw(canvas->drawing_area);
    }
    
    return TRUE;  // 继续定时器
}

// 游戏逻辑定时器回调
static gboolean on_game_tick(gpointer data) {
    GameCanvas *canvas = (GameCanvas *)data;
    
    if (!canvas || !canvas->game) {
        return FALSE;
    }
    
    GameState *game = canvas->game;
    
    if (!game->running) {
        return FALSE;
    }
    
    if (!game->paused) {
        game_update(game);
        
        // 检查生命值，如果为0自动结束游戏
        if (game->lives <= 0) {
            game->running = false;
            
            // 停止动画
            game_canvas_stop_animation(canvas);
            
            // 延迟显示游戏结束对话框（让用户看到最后的画面）
            g_timeout_add(500, show_game_over_dialog, canvas);
            
            return FALSE;
        }
    }
    
    return TRUE;
}

// 添加粒子效果
void add_particles(GameCanvas *canvas, int x, int y) {
    for (int i = 0; i < 20; i++) {
        int idx = canvas->particle_count % 100;
        canvas->particles[idx].x = x;
        canvas->particles[idx].y = y;
        canvas->particles[idx].vx = (rand() % 10 - 5) * 0.5;
        canvas->particles[idx].vy = (rand() % 10 - 5) * 0.5 - 2;
        canvas->particles[idx].alpha = 1.0;
        canvas->particles[idx].lifetime = 50;
        canvas->particle_count++;
    }
}

// 输入框回车回调
static void on_input_activate(GtkEntry *entry, gpointer data) {
    GameCanvas *canvas = (GameCanvas *)data;
    GameState *game = canvas->game;
    
    const gchar *text = gtk_entry_get_text(entry);
    
    if (strlen(text) > 0) {
        if (game_check_input(game, text)) {
            // 输入正确 - 添加粒子效果
            // TODO: 获取字条位置并添加粒子
            add_particles(canvas, 400, 300);
            
            // 播放音效
            // TODO: 实现音效播放
        }
        
        // 清空输入框
        gtk_entry_set_text(entry, "");
    }
}

// 键盘按键回调
static gboolean on_key_press(GtkWidget *widget, GdkEventKey *event, gpointer data) {
    (void)widget;
    GameCanvas *canvas = (GameCanvas *)data;
    GameState *game = canvas->game;
    
    // 空格键暂停/继续
    if (event->keyval == GDK_KEY_space) {
        if (game->paused) {
            game_resume(game);
        } else {
            game_pause(game);
        }
        return TRUE;
    }
    
    return FALSE;
}

// 暂停按钮回调
static void on_pause_clicked(GtkButton *button, gpointer data) {
    GameCanvas *canvas = (GameCanvas *)data;
    GameState *game = canvas->game;
    
    if (game->paused) {
        game_resume(game);
        gtk_button_set_label(button, "暂停");
    } else {
        game_pause(game);
        gtk_button_set_label(button, "继续");
    }
}

// 显示游戏结束对话框（用于定时器回调）
static gboolean show_game_over_dialog(gpointer data) {
    GameCanvas *canvas = (GameCanvas *)data;
    GameState *game = canvas->game;
    
    // 停止游戏
    game_stop(game);
    
    // 保存成绩
    if (game->score > 0) {
        db_save_score(game);
    }
    
    // 检查并解锁成就
    achievements_check(game);
    
    // 获取游戏窗口
    GtkWidget *game_window = gtk_widget_get_toplevel(canvas->drawing_area);
    
    // 创建自定义对话框（更好的布局控制）
    GtkWidget *dialog = gtk_dialog_new_with_buttons(
        "游戏结束",
        GTK_WINDOW(game_window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        "确定", GTK_RESPONSE_OK,
        NULL
    );
    
    gtk_window_set_default_size(GTK_WINDOW(dialog), 400, 250);
    gtk_window_set_position(GTK_WINDOW(dialog), GTK_WIN_POS_CENTER_ON_PARENT);
    
    // 获取内容区域
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    gtk_container_set_border_width(GTK_CONTAINER(content), 20);
    
    // 创建垂直布局
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_container_add(GTK_CONTAINER(content), vbox);
    
    // 标题
    GtkWidget *title_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title_label), 
        "<span font='24' weight='bold'>🎮 游戏结束！</span>");
    gtk_box_pack_start(GTK_BOX(vbox), title_label, FALSE, FALSE, 0);
    
    // 分隔线
    GtkWidget *separator1 = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(vbox), separator1, FALSE, FALSE, 5);
    
    // 统计信息
    gchar *stats_text = g_strdup_printf(
        "<span font='16'>"
        "得分: <b>%d</b>\n"
        "WPM: <b>%.1f</b>\n"
        "准确率: <b>%.1f%%</b>\n"
        "完成: <b>%d</b>  错过: <b>%d</b>"
        "</span>",
        game->score,
        game->wpm,
        game->accuracy,
        game->words_completed,
        game->words_missed
    );
    
    GtkWidget *stats_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(stats_label), stats_text);
    gtk_label_set_justify(GTK_LABEL(stats_label), GTK_JUSTIFY_CENTER);
    gtk_box_pack_start(GTK_BOX(vbox), stats_label, TRUE, TRUE, 0);
    g_free(stats_text);
    
    // 显示所有控件
    gtk_widget_show_all(dialog);
    
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
    
    // 获取主窗口并显示
    if (canvas->app_data) {
        typedef struct {
            GtkApplication *app;
            GtkWidget *main_window;
            GtkWidget *game_window;
            GameState *current_game;
        } AppData;
        
        AppData *app = (AppData *)canvas->app_data;
        
        // 关闭游戏窗口
        gtk_widget_destroy(game_window);
        
        // 显示主窗口
        if (app->main_window) {
            gtk_widget_show(app->main_window);
        }
        
        // 清理游戏状态
        if (app->current_game) {
            game_cleanup(app->current_game);
            g_free(app->current_game);
            app->current_game = NULL;
        }
    } else {
        // 如果没有app_data，直接关闭游戏窗口
        gtk_widget_destroy(game_window);
    }
    
    return FALSE;  // 不再重复调用
}

// 退出游戏回调（用于按钮点击）
static void on_quit_game(GtkWidget *widget, gpointer data) {
    (void)widget;
    show_game_over_dialog(data);
}

// 更新统计信息标签
static gboolean update_stats_labels(gpointer data) {
    GtkWidget **labels = (GtkWidget **)data;
    
    // 检查widget是否还有效
    if (!labels || !labels[0] || !GTK_IS_WIDGET(labels[0])) {
        return FALSE;
    }
    
    GameCanvas *canvas = g_object_get_data(G_OBJECT(labels[0]), "canvas");
    if (!canvas || !canvas->game) {
        return FALSE;
    }
    
    GameState *game = canvas->game;
    
    if (!game->running) {
        return FALSE;
    }
    
    gchar *text;
    
    // 使用临时变量避免在持有锁时调用GTK函数
    int score, lives, words_completed, words_missed;
    double wpm, accuracy;
    
    // 加锁读取数据
    pthread_mutex_lock(&game->mutex);
    score = game->score;
    lives = game->lives;
    words_completed = game->words_completed;
    words_missed = game->words_missed;
    
    // 计算统计数据
    game_calculate_stats(game);
    wpm = game->wpm;
    accuracy = game->accuracy;
    pthread_mutex_unlock(&game->mutex);
    
    // 再次检查widget是否有效（可能在锁期间被销毁）
    if (!GTK_IS_WIDGET(labels[0]) || !GTK_IS_WIDGET(labels[1]) || 
        !GTK_IS_WIDGET(labels[2]) || !GTK_IS_WIDGET(labels[3])) {
        return FALSE;
    }
    
    // 更新得分
    text = g_strdup_printf("<span font='14' weight='bold'>得分: %d</span>", score);
    gtk_label_set_markup(GTK_LABEL(labels[0]), text);
    g_free(text);
    
    // 更新生命值
    text = g_strdup_printf("<span font='14' weight='bold'>生命: %d</span>", lives);
    gtk_label_set_markup(GTK_LABEL(labels[1]), text);
    g_free(text);
    
    // 更新WPM
    text = g_strdup_printf("<span font='14' weight='bold'>WPM: %.1f</span>", wpm);
    gtk_label_set_markup(GTK_LABEL(labels[2]), text);
    g_free(text);
    
    // 更新准确率
    text = g_strdup_printf("<span font='14' weight='bold'>准确率: %.1f%%</span>", accuracy);
    gtk_label_set_markup(GTK_LABEL(labels[3]), text);
    g_free(text);
    
    return game->running;
}

// 创建游戏窗口
GtkWidget* create_game_window(GameState *game, gpointer app_data) {
    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "Linux打字练习 - 游戏中");
    gtk_window_set_default_size(GTK_WINDOW(window), 1024, 768);
    gtk_window_set_position(GTK_WINDOW(window), GTK_WIN_POS_CENTER);
    
    // 主容器
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(window), vbox);
    
    // 统计信息栏
    GtkWidget *stats_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 20);
    gtk_widget_set_margin_start(stats_box, 10);
    gtk_widget_set_margin_end(stats_box, 10);
    gtk_widget_set_margin_top(stats_box, 10);
    gtk_widget_set_margin_bottom(stats_box, 10);
    gtk_box_pack_start(GTK_BOX(vbox), stats_box, FALSE, FALSE, 0);
    
    // 创建标签并设置字体大小
    GtkWidget *score_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(score_label), "<span font='14' weight='bold'>得分: 0</span>");
    
    GtkWidget *lives_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(lives_label), "<span font='14' weight='bold'>生命: 5</span>");
    
    GtkWidget *wpm_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(wpm_label), "<span font='14' weight='bold'>WPM: 0.0</span>");
    
    GtkWidget *accuracy_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(accuracy_label), "<span font='14' weight='bold'>准确率: 0.0%</span>");
    
    gtk_box_pack_start(GTK_BOX(stats_box), score_label, TRUE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(stats_box), lives_label, TRUE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(stats_box), wpm_label, TRUE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(stats_box), accuracy_label, TRUE, FALSE, 0);
    
    // 创建游戏画布
    GameCanvas *canvas = game_canvas_new(game, app_data);
    gtk_box_pack_start(GTK_BOX(vbox), canvas->drawing_area, TRUE, TRUE, 0);
    
    // 输入区域
    GtkWidget *input_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_widget_set_margin_start(input_box, 10);
    gtk_widget_set_margin_end(input_box, 10);
    gtk_widget_set_margin_bottom(input_box, 10);
    gtk_box_pack_start(GTK_BOX(vbox), input_box, FALSE, FALSE, 0);
    
    GtkWidget *input_label = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(input_label), "<span font='14' weight='bold'>输入:</span>");
    
    GtkWidget *input_entry = gtk_entry_new();
    gtk_widget_set_size_request(input_entry, 400, 35);
    
    // 使用CSS设置字体（替代废弃的gtk_widget_override_font）
    GtkCssProvider *css_provider = gtk_css_provider_new();
    gtk_css_provider_load_from_data(css_provider,
        "entry { font-family: Monospace; font-size: 14pt; }", -1, NULL);
    GtkStyleContext *context = gtk_widget_get_style_context(input_entry);
    gtk_style_context_add_provider(context,
        GTK_STYLE_PROVIDER(css_provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(css_provider);
    
    g_signal_connect(input_entry, "activate", G_CALLBACK(on_input_activate), canvas);
    
    GtkWidget *pause_button = gtk_button_new_with_label("暂停");
    gtk_widget_set_size_request(pause_button, 80, 35);
    g_signal_connect(pause_button, "clicked", G_CALLBACK(on_pause_clicked), canvas);
    
    GtkWidget *quit_button = gtk_button_new_with_label("退出");
    gtk_widget_set_size_request(quit_button, 80, 35);
    g_signal_connect(quit_button, "clicked", G_CALLBACK(on_quit_game), canvas);
    
    gtk_box_pack_start(GTK_BOX(input_box), input_label, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(input_box), input_entry, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(input_box), pause_button, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(input_box), quit_button, FALSE, FALSE, 0);
    
    // 设置键盘焦点到输入框
    gtk_widget_grab_focus(input_entry);
    
    // 连接键盘事件
    g_signal_connect(window, "key-press-event", G_CALLBACK(on_key_press), canvas);
    
    // 启动动画
    game_canvas_start_animation(canvas);
    
    // 启动统计信息更新定时器（使用动态分配避免内存问题）
    GtkWidget **labels = g_malloc(sizeof(GtkWidget*) * 4);
    labels[0] = score_label;
    labels[1] = lives_label;
    labels[2] = wpm_label;
    labels[3] = accuracy_label;
    g_object_set_data(G_OBJECT(score_label), "canvas", canvas);
    
    // 启动定时器并保存ID
    guint timer_id = g_timeout_add(500, update_stats_labels, labels);
    g_object_set_data(G_OBJECT(window), "timer_id", GUINT_TO_POINTER(timer_id));
    g_object_set_data_full(G_OBJECT(window), "labels", labels, g_free);
    
    return window;
}

// 创建游戏画布
GameCanvas* game_canvas_new(GameState *game, gpointer app_data) {
    GameCanvas *canvas = g_malloc0(sizeof(GameCanvas));
    canvas->game = game;
    canvas->app_data = app_data;
    canvas->particle_count = 0;
    
    canvas->drawing_area = gtk_drawing_area_new();
    gtk_widget_set_size_request(canvas->drawing_area, 800, 500);
    
    // 设置游戏窗口尺寸到GameState
    game->window_width = 800;
    game->window_height = 500;
    
    g_signal_connect(canvas->drawing_area, "draw", G_CALLBACK(on_draw_canvas), canvas);
    
    return canvas;
}

// 启动动画
void game_canvas_start_animation(GameCanvas *canvas) {
    // 60FPS动画定时器
    canvas->animation_timer = g_timeout_add(16, on_animation_tick, canvas);
    
    // 游戏逻辑定时器（根据难度调整）
    int delay = game_get_speed_delay(canvas->game->difficulty);
    canvas->game_timer = g_timeout_add(delay, on_game_tick, canvas);
}

// 停止动画
void game_canvas_stop_animation(GameCanvas *canvas) {
    if (canvas->animation_timer) {
        g_source_remove(canvas->animation_timer);
        canvas->animation_timer = 0;
    }
    if (canvas->game_timer) {
        g_source_remove(canvas->game_timer);
        canvas->game_timer = 0;
    }
}

// 创建排行榜树形视图
GtkWidget* create_rankings_tree_view(void) {
    GtkListStore *store = gtk_list_store_new(5, 
        G_TYPE_INT,     // 排名
        G_TYPE_STRING,  // 用户名
        G_TYPE_INT,     // 分数
        G_TYPE_DOUBLE,  // WPM
        G_TYPE_DOUBLE   // 准确率
    );
    
    GtkWidget *tree_view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(store));
    g_object_unref(store);
    
    // 添加列
    GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
    
    gtk_tree_view_insert_column_with_attributes(GTK_TREE_VIEW(tree_view),
        -1, "排名", renderer, "text", 0, NULL);
    gtk_tree_view_insert_column_with_attributes(GTK_TREE_VIEW(tree_view),
        -1, "用户名", renderer, "text", 1, NULL);
    gtk_tree_view_insert_column_with_attributes(GTK_TREE_VIEW(tree_view),
        -1, "分数", renderer, "text", 2, NULL);
    gtk_tree_view_insert_column_with_attributes(GTK_TREE_VIEW(tree_view),
        -1, "WPM", renderer, "text", 3, NULL);
    gtk_tree_view_insert_column_with_attributes(GTK_TREE_VIEW(tree_view),
        -1, "准确率", renderer, "text", 4, NULL);
    
    return tree_view;
}

// 加载排行榜数据
void load_rankings_data(GtkTreeView *tree_view) {
    GtkListStore *store = GTK_LIST_STORE(gtk_tree_view_get_model(tree_view));
    gtk_list_store_clear(store);
    
    // 从数据库加载数据
    ScoreRecord records[10];
    int count = db_get_top_scores(records, 10);
    
    for (int i = 0; i < count; i++) {
        GtkTreeIter iter;
        gtk_list_store_append(store, &iter);
        gtk_list_store_set(store, &iter,
            0, i + 1,
            1, records[i].username,
            2, records[i].score,
            3, records[i].wpm,
            4, records[i].accuracy,
            -1);
    }
}

