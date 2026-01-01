#pragma once
#define _CRT_SECURE_NO_WARNINGS  // 允许使用scanf等C标准函数，消除C4996错误
// 防止头文件重复包含（C/C++通用技巧，避免编译错误）
#ifndef _COMMON_H_
#define _COMMON_H_
// ====================== 新增：通用工具函数声明 ======================
void WaitForKeyPress();  // 等待用户按键
void ClearInputBuffer(); // 清除输入缓冲区
int GetIntInput(int min, int max, const char* prompt); // 安全的整数输入

// ====================== 引入系统头文件（均为课内C语言头文件，无超纲） ======================
#include <stdio.h>      // 输入输出（printf/scanf）
#include <stdlib.h>     // 内存分配（malloc/free）、随机数（rand/srand）
#include <string.h>     // 字符串操作（strcpy/strcmp）
#include <time.h>       // 时间戳（time()）
#include <windows.h>    // VS专属，仅用于Sleep()实现延时，无跨平台需求

// ====================== 核心宏定义（项目配置中心，后续改参数只需动这里） ======================
#define MAX_QUEUE_SIZE     1000    // 数据包队列最大容量（存储实时数据包）
#define HASH_TABLE_SIZE    100     // IP哈希表容量（用于IP流量统计）
#define SLIDE_WINDOW_TIME  30      // 滑动窗口时长：30秒（统计最近30秒流量）
#define TOP_N              5       // Top-N查询的N值：统计前5个高流量IP
#define MAX_IP_LEN         16      // IP地址最大长度（如192.168.1.1）
#define MIN_PACKET_SIZE    64      // 最小数据包大小（字节，以太网最小帧长）
#define MAX_PACKET_SIZE    1500    // 最大数据包大小（字节，以太网MTU值）
#define CLEAR_SCREEN       system("cls")  // 清屏宏，美化命令行界面

// ====================== 新增：动态流量和拥塞检测配置 ======================
#define MIN_INTERVAL_MS    50      // 最小生成间隔（毫秒）：最快速度（20包/秒）
#define MAX_INTERVAL_MS    1000    // 最大生成间隔（毫秒）：最慢速度（1包/秒）
#define BASE_INTERVAL_MS   200     // 基础生成间隔（毫秒）：正常速度（5包/秒）
#define CONGESTION_THRESHOLD (5 * 1024 )  // 拥塞阈值：512kb/s（改拥塞阈值只适用于模拟流量，若是真是则虚更改）
#define CONGESTION_WINDOW   5      // 拥塞检测窗口时间（秒）
#define TRAFFIC_CHANGE_RATE 0.2    // 流量变化率（每次变化20%）

// 在common.h中找到动态流量和拥塞检测配置部分，在合适位置添加：
// ====================== 新增：网络传输模拟配置 ======================
#define PACKET_LOSS_RATE     10      // 丢包率：10%（0-100）
#define NETWORK_DELAY_MIN    10      // 最小网络延迟（毫秒）
#define NETWORK_DELAY_MAX    200     // 最大网络延迟（毫秒）
#define RETRY_COUNT_MAX      3       // 最大重试次数

// ====================== 新增：动态流量函数声明 ======================
// 获取拥塞警告次数
int GetCongestionWarningCount();
// 获取当前生成间隔（毫秒）
int GetCurrentInterval();
// 获取当前流量速度描述
const char* GetTrafficSpeedDesc();
// 获取流量趋势箭头
const char* GetTrafficTrendArrow();
// 重置拥塞警告计数（用于重新开始监控）
void ResetCongestionWarningCount();

// 新增：程序启动时间（用于计算相对时间）
extern time_t program_start_time;

// 新增：监控总结函数声明
void ShowMonitorSummary(int pkt_count, time_t start_time, int warning_count,
    int delivered_count, int lost_count, float total_delay, int delay_samples);

// ====================== 协议类型枚举（计算机网络基础，TCP/UDP/ICMP） ======================
typedef enum {
    PROTO_TCP,    // TCP协议，值为0
    PROTO_UDP,    // UDP协议，值为1
    PROTO_ICMP    // ICMP协议，值为2
} ProtocolType;

// ====================== 状态码定义（统一函数返回值，代码更规范） ======================
#define SUCCESS 1   // 操作成功
#define FAIL    0   // 操作失败
#define TRUE    1   // 布尔真
#define FALSE   0   // 布尔假

// ====================== 新增：用户和记录配置 ======================
#define MAX_USERNAME_LEN   20      // 用户名最大长度（用于记录管理）
#define MAX_PASSWORD_LEN   20      // 密码最大长度
#define MAX_USERS          100     // 最大用户数
#define USER_DATA_FILE     "users.dat"  // 用户数据文件
#define MAX_RECORDS        100     // 最大存储记录数
#define RECORD_DATA_FILE   "monitor_records.dat"  // 记录数据文件
#define MAX_RECORD_DESC    100     // 记录描述最大长度

#endif