/*
 * Linux打字练习软件 - GTK+ GUI版本
 * 主程序入口
 */

#include "game.h"
#include "ui_gtk.h"
#include "database.h"
#include "achievements.h"
#include <gtk/gtk.h>
#include <stdlib.h>
#include <string.h>

// 全局应用数据
typedef struct {
    GtkApplication *app;
    GtkWidget *main_window;
    GtkWidget *game_window;
    GameState *current_game;
} AppData;

static AppData app_data = {0};

// 开始游戏回调
static void on_start_game(GtkWidget *widget, gpointer data) {
    (void)widget;  // 未使用的参数
    AppData *app = (AppData *)data;
    
    // 显示难度选择对话框
    GtkWidget *dialog = gtk_dialog_new_with_buttons(
        "选择难度",
        GTK_WINDOW(app->main_window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        "简单", 1,
        "中等", 2,
        "困难", 3,
        "取消", GTK_RESPONSE_CANCEL,
        NULL
    );
    
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    GtkWidget *label = gtk_label_new("请选择游戏难度:");
    gtk_container_add(GTK_CONTAINER(content), label);
    
    GtkWidget *easy_desc = gtk_label_new("简单: 速度慢，生命值10");
    GtkWidget *medium_desc = gtk_label_new("中等: 速度中等，生命值7");
    GtkWidget *hard_desc = gtk_label_new("困难: 速度快，生命值5");
    
    gtk_container_add(GTK_CONTAINER(content), easy_desc);
    gtk_container_add(GTK_CONTAINER(content), medium_desc);
    gtk_container_add(GTK_CONTAINER(content), hard_desc);
    
    gtk_widget_show_all(dialog);
    
    gint result = gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
    
    if (result == GTK_RESPONSE_CANCEL || result == GTK_RESPONSE_DELETE_EVENT) {
        return;
    }
    
    // 获取用户名
    GtkWidget *name_dialog = gtk_dialog_new_with_buttons(
        "输入用户名",
        GTK_WINDOW(app->main_window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        "开始", GTK_RESPONSE_OK,
        "取消", GTK_RESPONSE_CANCEL,
        NULL
    );
    
    GtkWidget *name_content = gtk_dialog_get_content_area(GTK_DIALOG(name_dialog));
    GtkWidget *name_label = gtk_label_new("请输入您的用户名:");
    GtkWidget *name_entry = gtk_entry_new();
    gtk_entry_set_max_length(GTK_ENTRY(name_entry), MAX_USERNAME - 1);
    gtk_entry_set_text(GTK_ENTRY(name_entry), "Player");
    
    gtk_container_add(GTK_CONTAINER(name_content), name_label);
    gtk_container_add(GTK_CONTAINER(name_content), name_entry);
    gtk_widget_show_all(name_dialog);
    
    gint name_result = gtk_dialog_run(GTK_DIALOG(name_dialog));
    const gchar *username = gtk_entry_get_text(GTK_ENTRY(name_entry));
    
    if (name_result != GTK_RESPONSE_OK || strlen(username) == 0) {
        gtk_widget_destroy(name_dialog);
        return;
    }
    
    // 创建游戏状态
    GameState *game = g_malloc(sizeof(GameState));
    Difficulty difficulty = (result == 1) ? DIFFICULTY_EASY :
                           (result == 2) ? DIFFICULTY_MEDIUM : DIFFICULTY_HARD;
    
    game_init(game, difficulty, username);
    app->current_game = game;
    
    gtk_widget_destroy(name_dialog);
    
    // 隐藏主窗口，显示游戏窗口
    gtk_widget_hide(app->main_window);
    
    // 创建游戏窗口
    app->game_window = create_game_window(game, app);
    gtk_widget_show_all(app->game_window);
    
    // 开始游戏
    game_start(game);
}

// 成就系统回调
static void on_show_achievements(GtkWidget *widget, gpointer data) {
    (void)widget;
    AppData *app = (AppData *)data;
    
    GtkWidget *dialog = gtk_dialog_new_with_buttons(
        "成就系统",
        GTK_WINDOW(app->main_window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        "关闭", GTK_RESPONSE_OK,
        NULL
    );
    
    gtk_window_set_default_size(GTK_WINDOW(dialog), 600, 500);
    
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    gtk_container_set_border_width(GTK_CONTAINER(content), 10);
    
    // 创建成就列表
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 10);
    
    // 创建滚动窗口
    GtkWidget *scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled),
        GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_size_request(scrolled, 560, 400);
    gtk_scrolled_window_set_min_content_height(GTK_SCROLLED_WINDOW(scrolled), 400);
    gtk_container_add(GTK_CONTAINER(scrolled), vbox);
    gtk_box_pack_start(GTK_BOX(content), scrolled, TRUE, TRUE, 0);
    
    // 标题
    GtkWidget *title = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title),
        "<span font='20' weight='bold'>🏆 成就列表</span>");
    gtk_box_pack_start(GTK_BOX(vbox), title, FALSE, FALSE, 0);
    
    GtkWidget *sep = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(vbox), sep, FALSE, FALSE, 5);
    
    // 获取所有成就
    Achievement *all_achievements = achievements_get_all();
    
    // 显示每个成就
    for (int i = 0; i < ACHIEVEMENT_COUNT; i++) {
        Achievement *ach = &all_achievements[i];
        GtkWidget *achievement_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 15);
        gtk_widget_set_margin_start(achievement_box, 10);
        gtk_widget_set_margin_end(achievement_box, 10);
        
        // 图标
        GtkWidget *icon_label = gtk_label_new(NULL);
        gchar *icon_markup = g_strdup_printf("<span font='32'>%s</span>", ach->icon);
        gtk_label_set_markup(GTK_LABEL(icon_label), icon_markup);
        g_free(icon_markup);
        gtk_box_pack_start(GTK_BOX(achievement_box), icon_label, FALSE, FALSE, 0);
        
        // 信息
        GtkWidget *info_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
        
        GtkWidget *name_label = gtk_label_new(NULL);
        gchar *name_markup = g_strdup_printf("<span font='14' weight='bold'>%s</span>", ach->name);
        gtk_label_set_markup(GTK_LABEL(name_label), name_markup);
        gtk_label_set_xalign(GTK_LABEL(name_label), 0);
        g_free(name_markup);
        gtk_box_pack_start(GTK_BOX(info_box), name_label, FALSE, FALSE, 0);
        
        GtkWidget *desc_label = gtk_label_new(ach->desc);
        gtk_label_set_xalign(GTK_LABEL(desc_label), 0);
        gtk_box_pack_start(GTK_BOX(info_box), desc_label, FALSE, FALSE, 0);
        
        GtkWidget *cond_label = gtk_label_new(NULL);
        gchar *cond_markup = g_strdup_printf("<span size='small' color='#666'>条件: %s</span>", ach->condition);
        gtk_label_set_markup(GTK_LABEL(cond_label), cond_markup);
        gtk_label_set_xalign(GTK_LABEL(cond_label), 0);
        g_free(cond_markup);
        gtk_box_pack_start(GTK_BOX(info_box), cond_label, FALSE, FALSE, 0);
        
        gtk_box_pack_start(GTK_BOX(achievement_box), info_box, TRUE, TRUE, 0);
        
        // 状态（根据解锁状态显示）
        const char *status_text = ach->unlocked ? "✅" : "🔒";
        GtkWidget *status_label = gtk_label_new(status_text);
        gtk_box_pack_start(GTK_BOX(achievement_box), status_label, FALSE, FALSE, 0);
        
        gtk_box_pack_start(GTK_BOX(vbox), achievement_box, FALSE, FALSE, 0);
        
        // 分隔线
        if (i < ACHIEVEMENT_COUNT - 1) {
            GtkWidget *sep2 = gtk_separator_new(GTK_ORIENTATION_HORIZONTAL);
            gtk_box_pack_start(GTK_BOX(vbox), sep2, FALSE, FALSE, 0);
        }
    }
    
    gtk_widget_show_all(dialog);
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

// 查看排行榜回调
static void on_view_rankings(GtkWidget *widget, gpointer data) {
    (void)widget;
    AppData *app = (AppData *)data;
    
    // 创建排行榜窗口
    GtkWidget *rankings_window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(rankings_window), "排行榜");
    gtk_window_set_default_size(GTK_WINDOW(rankings_window), 600, 400);
    gtk_window_set_transient_for(GTK_WINDOW(rankings_window), GTK_WINDOW(app->main_window));
    gtk_window_set_modal(GTK_WINDOW(rankings_window), TRUE);
    
    // 创建滚动窗口
    GtkWidget *scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(rankings_window), scrolled);
    
    // 创建列表视图
    GtkWidget *tree_view = create_rankings_tree_view();
    gtk_container_add(GTK_CONTAINER(scrolled), tree_view);
    
    // 加载排行榜数据
    load_rankings_data(GTK_TREE_VIEW(tree_view));
    
    gtk_widget_show_all(rankings_window);
}

// 游戏说明回调
static void on_show_instructions(GtkWidget *widget, gpointer data) {
    (void)widget;
    AppData *app = (AppData *)data;
    
    GtkWidget *dialog = gtk_message_dialog_new(
        GTK_WINDOW(app->main_window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        GTK_MESSAGE_INFO,
        GTK_BUTTONS_OK,
        "游戏说明"
    );
    
    gtk_message_dialog_format_secondary_text(
        GTK_MESSAGE_DIALOG(dialog),
        "游戏目标:\n"
        "  在字条移出窗口左侧之前，正确输入字条内容\n"
        "  获得尽可能高的分数和打字速度\n\n"
        "操作说明:\n"
        "  在输入框中输入看到的字条内容\n"
        "  按 Enter 键提交答案\n"
        "  按 空格键 暂停/继续游戏\n"
        "  点击 退出 按钮退出游戏\n\n"
        "评分规则:\n"
        "  每个字条的得分 = (字符数 × 10 + 位置奖励) × 难度系数\n"
        "  字条位置越靠右，奖励越高\n"
        "  难度越高，得分系数越大"
    );
    
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

// 设置回调
static void on_settings(GtkWidget *widget, gpointer data) {
    (void)widget;
    AppData *app = (AppData *)data;
    
    GtkWidget *dialog = gtk_dialog_new_with_buttons(
        "设置",
        GTK_WINDOW(app->main_window),
        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
        "确定", GTK_RESPONSE_OK,
        "取消", GTK_RESPONSE_CANCEL,
        NULL
    );
    
    GtkWidget *content = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 10);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 10);
    gtk_container_set_border_width(GTK_CONTAINER(grid), 10);
    gtk_container_add(GTK_CONTAINER(content), grid);
    
    // 音效开关
    GtkWidget *sound_label = gtk_label_new("音效:");
    GtkWidget *sound_switch = gtk_switch_new();
    gtk_switch_set_active(GTK_SWITCH(sound_switch), TRUE);
    gtk_grid_attach(GTK_GRID(grid), sound_label, 0, 0, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), sound_switch, 1, 0, 1, 1);
    
    // 主题选择
    GtkWidget *theme_label = gtk_label_new("主题:");
    GtkWidget *theme_combo = gtk_combo_box_text_new();
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(theme_combo), "亮色");
    gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(theme_combo), "暗色");
    gtk_combo_box_set_active(GTK_COMBO_BOX(theme_combo), 0);
    gtk_grid_attach(GTK_GRID(grid), theme_label, 0, 1, 1, 1);
    gtk_grid_attach(GTK_GRID(grid), theme_combo, 1, 1, 1, 1);
    
    gtk_widget_show_all(dialog);
    
    gint result = gtk_dialog_run(GTK_DIALOG(dialog));
    
    if (result == GTK_RESPONSE_OK) {
        // 应用主题设置
        gint theme_index = gtk_combo_box_get_active(GTK_COMBO_BOX(theme_combo));
        
        GtkSettings *settings = gtk_settings_get_default();
        if (theme_index == 1) {
            // 暗色主题
            g_object_set(settings, "gtk-application-prefer-dark-theme", TRUE, NULL);
        } else {
            // 亮色主题
            g_object_set(settings, "gtk-application-prefer-dark-theme", FALSE, NULL);
        }
        
        // 显示提示
        GtkWidget *info_dialog = gtk_message_dialog_new(
            GTK_WINDOW(app->main_window),
            GTK_DIALOG_MODAL,
            GTK_MESSAGE_INFO,
            GTK_BUTTONS_OK,
            "设置已保存！"
        );
        gtk_dialog_run(GTK_DIALOG(info_dialog));
        gtk_widget_destroy(info_dialog);
    }
    
    gtk_widget_destroy(dialog);
}

// 创建主窗口
static GtkWidget* create_main_window(AppData *app) {
    GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), "Linux打字练习");
    gtk_window_set_default_size(GTK_WINDOW(window), 800, 600);
    gtk_window_set_position(GTK_WINDOW(window), GTK_WIN_POS_CENTER);
    
    // 主容器
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(window), vbox);
    
    // 标题区域
    GtkWidget *title_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_margin_top(title_box, 50);
    gtk_widget_set_margin_bottom(title_box, 30);
    gtk_box_pack_start(GTK_BOX(vbox), title_box, FALSE, FALSE, 0);
    
    GtkWidget *title = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(title), 
        "<span font='36' weight='bold'>Linux打字练习</span>");
    gtk_box_pack_start(GTK_BOX(title_box), title, FALSE, FALSE, 0);
    
    GtkWidget *subtitle = gtk_label_new("提高您的Linux命令输入速度");
    gtk_box_pack_start(GTK_BOX(title_box), subtitle, FALSE, FALSE, 0);
    
    // 按钮区域
    GtkWidget *button_box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 15);
    gtk_widget_set_halign(button_box, GTK_ALIGN_CENTER);
    gtk_widget_set_valign(button_box, GTK_ALIGN_CENTER);
    gtk_box_pack_start(GTK_BOX(vbox), button_box, TRUE, TRUE, 0);
    
    // 创建按钮
    GtkWidget *start_button = gtk_button_new_with_label("开始游戏");
    gtk_widget_set_size_request(start_button, 200, 50);
    g_signal_connect(start_button, "clicked", G_CALLBACK(on_start_game), app);
    gtk_box_pack_start(GTK_BOX(button_box), start_button, FALSE, FALSE, 0);
    
    GtkWidget *achievements_button = gtk_button_new_with_label("成就系统");
    gtk_widget_set_size_request(achievements_button, 200, 50);
    g_signal_connect(achievements_button, "clicked", G_CALLBACK(on_show_achievements), app);
    gtk_box_pack_start(GTK_BOX(button_box), achievements_button, FALSE, FALSE, 0);
    
    GtkWidget *rankings_button = gtk_button_new_with_label("查看排行榜");
    gtk_widget_set_size_request(rankings_button, 200, 50);
    g_signal_connect(rankings_button, "clicked", G_CALLBACK(on_view_rankings), app);
    gtk_box_pack_start(GTK_BOX(button_box), rankings_button, FALSE, FALSE, 0);
    
    GtkWidget *instructions_button = gtk_button_new_with_label("游戏说明");
    gtk_widget_set_size_request(instructions_button, 200, 50);
    g_signal_connect(instructions_button, "clicked", G_CALLBACK(on_show_instructions), app);
    gtk_box_pack_start(GTK_BOX(button_box), instructions_button, FALSE, FALSE, 0);
    
    GtkWidget *settings_button = gtk_button_new_with_label("设置");
    gtk_widget_set_size_request(settings_button, 200, 50);
    g_signal_connect(settings_button, "clicked", G_CALLBACK(on_settings), app);
    gtk_box_pack_start(GTK_BOX(button_box), settings_button, FALSE, FALSE, 0);
    
    GtkWidget *quit_button = gtk_button_new_with_label("退出");
    gtk_widget_set_size_request(quit_button, 200, 50);
    g_signal_connect(quit_button, "clicked", G_CALLBACK(gtk_main_quit), NULL);
    gtk_box_pack_start(GTK_BOX(button_box), quit_button, FALSE, FALSE, 0);
    
    // 版本信息
    GtkWidget *version_label = gtk_label_new("版本 2.0 - GUI图形界面版");
    gtk_widget_set_margin_bottom(version_label, 10);
    gtk_box_pack_end(GTK_BOX(vbox), version_label, FALSE, FALSE, 0);
    
    g_signal_connect(window, "destroy", G_CALLBACK(gtk_main_quit), NULL);
    
    return window;
}

// 应用激活回调
static void on_activate(GtkApplication *app, gpointer user_data) {
    AppData *app_data = (AppData *)user_data;
    app_data->app = app;
    
    // 创建主窗口
    app_data->main_window = create_main_window(app_data);
    gtk_application_add_window(app, GTK_WINDOW(app_data->main_window));
    gtk_widget_show_all(app_data->main_window);
}

// 主函数
int main(int argc, char *argv[]) {
    // 初始化数据库
    if (!db_init()) {
        g_printerr("数据库初始化失败\n");
        return 1;
    }
    
    // 初始化成就系统
    achievements_init();
    
    // 创建GTK应用
    GtkApplication *app = gtk_application_new(
        "com.linux.typing_practice",
        G_APPLICATION_DEFAULT_FLAGS
    );
    
    g_signal_connect(app, "activate", G_CALLBACK(on_activate), &app_data);
    
    // 运行应用
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    
    // 清理资源
    g_object_unref(app);
    db_close();
    
    return status;
}
