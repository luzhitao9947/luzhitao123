// [file name]: record.h
#pragma once
#ifndef _RECORD_H_
#define _RECORD_H_

#include "common.h"

// ====================== 监测记录结构体 ======================
typedef struct {
    int record_id;                  // 记录ID
    char username[MAX_USERNAME_LEN]; // 操作员用户名
    time_t start_time;              // 监测开始时间
    time_t end_time;                // 监测结束时间
    int duration;                   // 监测时长（秒）
    int packet_count;               // 总数据包数
    int delivered_count;            // 成功到达数
    int lost_count;                 // 丢失包数
    int warning_count;              // 拥塞警告次数
    float avg_speed;                // 平均速度（包/秒）
    float delivery_rate;            // 到达率（%）
    float avg_delay;                // 平均延迟（毫秒）
    int final_interval;             // 最终生成间隔
    char traffic_speed_desc[20];    // 流量速度描述
    char description[MAX_RECORD_DESC]; // 记录描述/备注
} MonitorRecord;

// ====================== 记录管理函数声明 ======================
void InitRecordSystem();                    // 初始化记录系统
int SaveMonitorRecord(int pkt_count, time_t start_time, time_t end_time,
    int warning_count, int delivered_count, int lost_count,
    float total_delay, int delay_samples, const char* description);
void ShowAllRecords();                      // 显示所有记录
void ShowRecordDetail(int record_id);       // 显示记录详情
void ClearAllRecords();                     // 清除所有记录
int GetRecordCount();                       // 获取记录数量
void ExportRecordsToCSV(const char* filename); // 导出记录为CSV
void LoadRecordsFromFile();                 // 从文件加载记录
void SaveRecordsToFile();                   // 保存记录到文件
void ShowRecordManagementMenu();            // 显示记录管理菜单

#endif // _RECORD_H_