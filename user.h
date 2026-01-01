// [file name]: user.h
#pragma once
#ifndef _USER_H_
#define _USER_H_

#include "common.h"

// ====================== 用户角色枚举 ======================
typedef enum {
    USER_NORMAL,     // 普通用户
    USER_ADMIN       // 管理员
} UserRole;

// ====================== 用户数据结构体 ======================
typedef struct {
    char username[MAX_USERNAME_LEN];   // 用户名
    char password[MAX_PASSWORD_LEN];   // 密码（加密后）
    UserRole role;                     // 用户角色
    time_t create_time;                // 创建时间
    time_t last_login;                 // 最后登录时间
    int login_count;                   // 登录次数
} User;

// ====================== 用户管理函数声明 ======================
void InitUserSystem();                     // 初始化用户系统
int UserRegister(const char* username, const char* password);  // 用户注册
int UserLogin(const char* username, const char* password);     // 用户登录
int ChangePassword(const char* username, const char* old_password, const char* new_password);  // 修改密码
void ShowAllUsers();                       // 显示所有用户（仅管理员）
void SaveUsersToFile();                    // 保存用户数据到文件
void LoadUsersFromFile();                  // 从文件加载用户数据
int IsUsernameExist(const char* username); // 检查用户名是否存在
void ShowLoginMenu();                      // 显示登录菜单
void ShowUserManagementMenu();             // 显示用户管理菜单
User* GetCurrentUser();                    // 获取当前登录用户
int IsUserLoggedIn();                      // 检查是否已登录
void UserLogout();                         // 用户注销

#endif // _USER_H_