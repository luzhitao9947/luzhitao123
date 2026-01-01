#include "common.h"
#include "user.h"
#include <conio.h>  // 用于_getch()实现密码隐藏输入

// ====================== 全局变量 ======================
static User users[MAX_USERS];      // 用户数组
static int user_count = 0;         // 当前用户数量
static User current_user;          // 当前登录用户
static int is_logged_in = 0;       // 登录状态

// ====================== 工具函数 ======================

// 密码加密函数（简单的移位加密）
static void EncryptPassword(const char* plain_password, char* encrypted_password) {
    int i = 0;
    while (plain_password[i] != '\0' && i < MAX_PASSWORD_LEN - 1) {
        encrypted_password[i] = plain_password[i] + 5;
        i++;
    }
    encrypted_password[i] = '\0';
}

// 检查用户名是否存在
int IsUsernameExist(const char* username) {
    for (int i = 0; i < user_count; i++) {
        if (strcmp(users[i].username, username) == 0) {
            return TRUE;
        }
    }
    return FALSE;
}

// 初始化用户系统
void InitUserSystem() {
    user_count = 0;
    memset(users, 0, sizeof(users));
    memset(&current_user, 0, sizeof(current_user));
    is_logged_in = 0;

    // 尝试从文件加载用户数据
    LoadUsersFromFile();

    // 如果没有用户数据，创建一个默认管理员
    if (user_count == 0) {
        UserRegister("Luzhitao", "love994799.");
        users[0].role = USER_ADMIN;
        SaveUsersToFile();
        printf("已创建默认管理员账号：Luzhitao\n");
        Sleep(2000);
    }
}

// 用户注册
int UserRegister(const char* username, const char* password) {
    // 检查用户名长度
    if (strlen(username) < 3 || strlen(username) >= MAX_USERNAME_LEN) {
        printf("用户名长度必须在3-20个字符之间！\n");
        return FAIL;
    }

    // 检查密码长度
    if (strlen(password) < 6 || strlen(password) >= MAX_PASSWORD_LEN) {
        printf("密码长度必须在6-20个字符之间！\n");
        return FAIL;
    }

    // 检查用户名是否已存在
    if (IsUsernameExist(username)) {
        printf("用户名已存在！\n");
        return FAIL;
    }

    // 检查是否达到最大用户数
    if (user_count >= MAX_USERS) {
        printf("用户数量已达上限！\n");
        return FAIL;
    }

    // 创建新用户
    strcpy(users[user_count].username, username);
    EncryptPassword(password, users[user_count].password);
    users[user_count].role = USER_NORMAL;
    users[user_count].create_time = time(NULL);
    users[user_count].last_login = 0;
    users[user_count].login_count = 0;

    user_count++;

    // 保存到文件
    SaveUsersToFile();

    return SUCCESS;
}

// 用户登录
int UserLogin(const char* username, const char* password) {
    // 检查用户名是否存在
    for (int i = 0; i < user_count; i++) {
        if (strcmp(users[i].username, username) == 0) {
            // 验证密码
            char encrypted_password[MAX_PASSWORD_LEN];
            EncryptPassword(password, encrypted_password);

            if (strcmp(users[i].password, encrypted_password) == 0) {
                // 登录成功，更新用户信息
                users[i].last_login = time(NULL);
                users[i].login_count++;

                // 保存当前登录用户信息
                memcpy(&current_user, &users[i], sizeof(User));
                is_logged_in = 1;

                // 保存到文件
                SaveUsersToFile();

                return SUCCESS;
            }
            else {
                printf("密码错误！\n");
                return FAIL;
            }
        }
    }

    printf("用户名不存在！\n");
    return FAIL;
}

// 修改密码
int ChangePassword(const char* username, const char* old_password, const char* new_password) {
    // 检查新密码长度
    if (strlen(new_password) < 6 || strlen(new_password) >= MAX_PASSWORD_LEN) {
        printf("新密码长度必须在6-20个字符之间！\n");
        return FAIL;
    }

    // 找到用户并验证旧密码
    for (int i = 0; i < user_count; i++) {
        if (strcmp(users[i].username, username) == 0) {
            char encrypted_old_password[MAX_PASSWORD_LEN];
            EncryptPassword(old_password, encrypted_old_password);

            if (strcmp(users[i].password, encrypted_old_password) == 0) {
                // 更新密码
                EncryptPassword(new_password, users[i].password);

                // 如果是当前登录用户，也更新current_user
                if (is_logged_in && strcmp(current_user.username, username) == 0) {
                    strcpy(current_user.password, users[i].password);
                }

                // 保存到文件
                SaveUsersToFile();

                return SUCCESS;
            }
            else {
                printf("旧密码错误！\n");
                return FAIL;
            }
        }
    }

    printf("用户不存在！\n");
    return FAIL;
}

// 显示所有用户（仅管理员）
void ShowAllUsers() {
    if (!is_logged_in || current_user.role != USER_ADMIN) {
        printf("权限不足！需要管理员权限。\n");
        return;
    }

    CLEAR_SCREEN;
    printf("╔══════════════════════════════════════════════════════════╗\n");
    printf("║                      用户管理列表                        ║\n");
    printf("╠══════════════════════════════════════════════════════════╣\n");
    printf("║ 序号 | 用户名        | 角色    | 创建时间         | 登录次数 ║\n");
    printf("╠══════════════════════════════════════════════════════════╣\n");

    for (int i = 0; i < user_count; i++) {
        // 转换时间戳为可读格式
        char create_time_str[20];
        struct tm* create_tm = localtime(&users[i].create_time);
        strftime(create_time_str, sizeof(create_time_str), "%Y-%m-%d", create_tm);

        // 转换角色为字符串
        const char* role_str = (users[i].role == USER_ADMIN) ? "管理员" : "普通用户";

        printf("║ %-4d | %-12s | %-6s | %-15s | %-8d ║\n",
            i + 1, users[i].username, role_str, create_time_str, users[i].login_count);
    }
    printf("╚══════════════════════════════════════════════════════════╝\n");
    printf("\n按任意键返回...");
    _getch();
}

// 保存用户数据到文件
void SaveUsersToFile() {
    FILE* file = fopen(USER_DATA_FILE, "wb");
    if (file == NULL) {
        printf("无法保存用户数据！\n");
        return;
    }

    // 写入用户数量
    fwrite(&user_count, sizeof(int), 1, file);

    // 写入用户数据
    fwrite(users, sizeof(User), user_count, file);

    fclose(file);
}

// 从文件加载用户数据
void LoadUsersFromFile() {
    FILE* file = fopen(USER_DATA_FILE, "rb");
    if (file == NULL) {
        // 文件不存在是正常的（第一次运行）
        return;
    }

    // 读取用户数量
    fread(&user_count, sizeof(int), 1, file);

    // 读取用户数据
    fread(users, sizeof(User), user_count, file);

    fclose(file);
}

// 获取密码输入（隐藏显示）
static void GetPasswordInput(char* password, int max_len) {
    int i = 0;
    char ch;

    while (1) {
        ch = _getch();  // 无回显读取字符

        if (ch == '\r' || ch == '\n') {  // 回车键
            password[i] = '\0';
            printf("\n");
            break;
        }
        else if (ch == '\b' || ch == 127) {  // 退格键
            if (i > 0) {
                i--;
                printf("\b \b");  // 删除一个字符
            }
        }
        else if (i < max_len - 1) {
            password[i] = ch;
            i++;
            printf("*");  // 显示星号
        }
    }
}

// 显示登录菜单
void ShowLoginMenu() {
    int choice;
    char username[MAX_USERNAME_LEN];
    char password[MAX_PASSWORD_LEN];
    char new_password[MAX_PASSWORD_LEN];

    while (!is_logged_in) {
        CLEAR_SCREEN;
        printf("╔══════════════════════════════════════════════════╗\n");
        printf("║              网络流量监控系统登录                ║\n");
        printf("╠══════════════════════════════════════════════════╣\n");
        printf("║  1 - 登录                                        ║\n");
        printf("║  2 - 注册                                        ║\n");
        printf("║  3 - 退出系统                                    ║\n");
        printf("╚══════════════════════════════════════════════════╝\n");
        printf("请选择操作 (1-3): ");
        scanf("%d", &choice);

        switch (choice) {
        case 1:  // 登录
            CLEAR_SCREEN;
            printf("╔══════════════════════════════════════════════════╗\n");
            printf("║                      用户登录                    ║\n");
            printf("╚══════════════════════════════════════════════════╝\n\n");

            printf("用户名: ");
            scanf("%s", username);

            printf("密码: ");
            GetPasswordInput(password, MAX_PASSWORD_LEN);

            if (UserLogin(username, password) == SUCCESS) {
                printf("\n登录成功！欢迎 %s\n", current_user.username);
                Sleep(1000);
                return;  // 登录成功，退出循环
            }
            else {
                printf("\n登录失败，请重试！\n");
                Sleep(1500);
            }
            break;

        case 2:  // 注册
            CLEAR_SCREEN;
            printf("╔══════════════════════════════════════════════════╗\n");
            printf("║                      用户注册                    ║\n");
            printf("╚══════════════════════════════════════════════════╝\n\n");

            printf("用户名 (3-20字符): ");
            scanf("%s", username);

            printf("密码 (6-20字符): ");
            GetPasswordInput(password, MAX_PASSWORD_LEN);

            printf("确认密码: ");
            GetPasswordInput(new_password, MAX_PASSWORD_LEN);

            if (strcmp(password, new_password) != 0) {
                printf("\n两次输入的密码不一致！\n");
            }
            else if (UserRegister(username, password) == SUCCESS) {
                printf("\n注册成功！请使用新账号登录。\n");
            }

            Sleep(1500);
            break;

        case 3:  // 退出
            CLEAR_SCREEN;
            printf("感谢使用网络流量监控系统，再见！\n");
            exit(0);

        default:
            printf("无效选择！\n");
            Sleep(1000);
            break;
        }
    }
}

// 显示用户管理菜单（登录后）
void ShowUserManagementMenu() {
    if (!is_logged_in) {
        printf("请先登录！\n");
        return;
    }

    int choice;
    char old_password[MAX_PASSWORD_LEN];
    char new_password[MAX_PASSWORD_LEN];
    char confirm_password[MAX_PASSWORD_LEN];

    do {
        CLEAR_SCREEN;
        printf("╔══════════════════════════════════════════════════╗\n");
        printf("║                  用户管理菜单                    ║\n");
        printf("╠══════════════════════════════════════════════════╣\n");
        printf("║  当前用户: %-30s   ║\n", current_user.username);
        printf("╠══════════════════════════════════════════════════╣\n");
        printf("║  1 - 修改密码                                    ║\n");
        printf("║  2 - 查看个人信息                                ║\n");

        if (current_user.role == USER_ADMIN) {
            printf("║  3 - 查看所有用户                                ║\n");
        }

        printf("║  0 - 返回主菜单                                  ║\n");
        printf("╚══════════════════════════════════════════════════╝\n");
        printf("请选择操作: ");
        scanf("%d", &choice);

        switch (choice) {
        case 1:  // 修改密码
            CLEAR_SCREEN;
            printf("╔══════════════════════════════════════════════════╗\n");
            printf("║                      修改密码                    ║\n");
            printf("╚══════════════════════════════════════════════════╝\n\n");

            printf("当前用户: %s\n", current_user.username);
            printf("旧密码: ");
            GetPasswordInput(old_password, MAX_PASSWORD_LEN);

            printf("新密码 (6-20字符): ");
            GetPasswordInput(new_password, MAX_PASSWORD_LEN);

            printf("确认新密码: ");
            GetPasswordInput(confirm_password, MAX_PASSWORD_LEN);

            if (strcmp(new_password, confirm_password) != 0) {
                printf("\n两次输入的新密码不一致！\n");
            }
            else if (ChangePassword(current_user.username, old_password, new_password) == SUCCESS) {
                printf("\n密码修改成功！\n");
            }

            Sleep(1500);
            break;

        case 2:  // 查看个人信息
            CLEAR_SCREEN;
            printf("╔══════════════════════════════════════════════════╗\n");
            printf("║                    个人信息                      ║\n");
            printf("╠══════════════════════════════════════════════════╣\n");
            printf("║  用户名: %-30s   ║\n", current_user.username);

            char role_str[20];
            strcpy(role_str, (current_user.role == USER_ADMIN) ? "管理员" : "普通用户");
            printf("║  角色: %-32s   ║\n", role_str);

            char create_time_str[20];
            struct tm* create_tm = localtime(&current_user.create_time);
            strftime(create_time_str, sizeof(create_time_str), "%Y-%m-%d %H:%M:%S", create_tm);
            printf("║  创建时间: %-27s   ║\n", create_time_str);

            if (current_user.last_login > 0) {
                char last_login_str[20];
                struct tm* login_tm = localtime(&current_user.last_login);
                strftime(last_login_str, sizeof(last_login_str), "%Y-%m-%d %H:%M:%S", login_tm);
                printf("║  最后登录: %-27s   ║\n", last_login_str);
            }

            printf("║  登录次数: %-30d   ║\n", current_user.login_count);
            printf("╚══════════════════════════════════════════════════╝\n");

            printf("\n按任意键返回...");
            _getch();
            break;

        case 3:  // 查看所有用户（仅管理员）
            if (current_user.role == USER_ADMIN) {
                ShowAllUsers();
            }
            else {
                printf("无效选择！\n");
                Sleep(1000);
            }
            break;

        case 0:  // 返回主菜单
            break;

        default:
            printf("无效选择！\n");
            Sleep(1000);
            break;
        }
    } while (choice != 0);
}

// 获取当前登录用户
User* GetCurrentUser() {
    return is_logged_in ? &current_user : NULL;
}

// 检查是否已登录
int IsUserLoggedIn() {
    return is_logged_in;
}

// 用户注销
void UserLogout() {
    is_logged_in = 0;
    memset(&current_user, 0, sizeof(current_user));
    printf("已成功注销！\n");
    Sleep(1000);
}