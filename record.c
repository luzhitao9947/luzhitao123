// [file name]: record.c
#include "common.h"
#include "record.h"
#include "user.h"

// ====================== 全局变量 ======================
static MonitorRecord records[MAX_RECORDS];  // 记录数组
static int record_count = 0;                // 当前记录数量
static int next_record_id = 1;              // 下一个记录ID

// ====================== 内部函数 ======================

// 时间戳转换为可读字符串
static void TimeToString(time_t timestamp, char* buffer, int buffer_size) {
    struct tm* timeinfo = localtime(&timestamp);
    strftime(buffer, buffer_size, "%Y-%m-%d %H:%M:%S", timeinfo);
}

// 秒数转换为时分秒格式
static void SecondsToHMS(int seconds, char* buffer, int buffer_size) {
    int hours = seconds / 3600;
    int minutes = (seconds % 3600) / 60;
    int secs = seconds % 60;

    if (hours > 0) {
        snprintf(buffer, buffer_size, "%d小时%d分%d秒", hours, minutes, secs);
    }
    else if (minutes > 0) {
        snprintf(buffer, buffer_size, "%d分%d秒", minutes, secs);
    }
    else {
        snprintf(buffer, buffer_size, "%d秒", secs);
    }
}

// ====================== 公开函数 ======================

// 初始化记录系统
void InitRecordSystem() {
    record_count = 0;
    memset(records, 0, sizeof(records));
    next_record_id = 1;

    // 尝试从文件加载记录
    LoadRecordsFromFile();
}

// 保存监测记录
int SaveMonitorRecord(int pkt_count, time_t start_time, time_t end_time,
    int warning_count, int delivered_count, int lost_count,
    float total_delay, int delay_samples, const char* description) {

    // 检查是否达到最大记录数
    if (record_count >= MAX_RECORDS) {
        printf("记录存储已达上限(%d条)，无法保存新记录！\n", MAX_RECORDS);
        return FAIL;
    }

    // 获取当前用户
    User* current_user = GetCurrentUser();
    if (!current_user) {
        printf("未找到当前用户信息，记录保存失败！\n");
        return FAIL;
    }

    // 计算统计信息
    int duration = (int)difftime(end_time, start_time);
    if (duration <= 0) duration = 1;

    float avg_speed = (float)pkt_count / duration;
    float delivery_rate = (pkt_count > 0) ? (float)delivered_count / pkt_count * 100.0f : 0.0f;
    float avg_delay = (delay_samples > 0) ? total_delay / delay_samples : 0.0f;

    // 填充记录信息
    MonitorRecord* record = &records[record_count];

    record->record_id = next_record_id++;
    strcpy(record->username, current_user->username);
    record->start_time = start_time;
    record->end_time = end_time;
    record->duration = duration;
    record->packet_count = pkt_count;
    record->delivered_count = delivered_count;
    record->lost_count = lost_count;
    record->warning_count = warning_count;
    record->avg_speed = avg_speed;
    record->delivery_rate = delivery_rate;
    record->avg_delay = avg_delay;
    record->final_interval = GetCurrentInterval();
    strcpy(record->traffic_speed_desc, GetTrafficSpeedDesc());

    // 处理描述信息
    if (description && strlen(description) > 0) {
        strncpy(record->description, description, MAX_RECORD_DESC - 1);
        record->description[MAX_RECORD_DESC - 1] = '\0';
    }
    else {
        // 生成默认描述
        time_t now = time(NULL);
        struct tm* now_tm = localtime(&now);
        char time_str[20];
        strftime(time_str, sizeof(time_str), "%H:%M监测", now_tm);
        snprintf(record->description, MAX_RECORD_DESC, "%s", time_str);
    }

    record_count++;

    // 保存到文件
    SaveRecordsToFile();

    return SUCCESS;
}

// 显示所有记录
void ShowAllRecords() {
    CLEAR_SCREEN;

    printf("╔════════════════════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║                                        监测记录列表                                        ║\n");
    printf("╠════════════════════════════════════════════════════════════════════════════════════════════╣\n");
    printf("║ ID   操作员        开始时间          监测时长    数据包   到达率   警告数   状态          ║\n");
    printf("╠════════════════════════════════════════════════════════════════════════════════════════════╣\n");

    if (record_count == 0) {
        printf("║                                                                                            ║\n");
        printf("║                                    暂无监测记录                                            ║\n");
        printf("║                                                                                            ║\n");
    }
    else {
        // 按时间倒序显示（最新的在前面）
        for (int i = record_count - 1; i >= 0; i--) {
            MonitorRecord* record = &records[i];

            // 格式化时间
            char start_time_str[20];
            char duration_str[20];

            TimeToString(record->start_time, start_time_str, sizeof(start_time_str));
            SecondsToHMS(record->duration, duration_str, sizeof(duration_str));

            // 评估状态
            const char* status;
            if (record->warning_count == 0) {
                status = "[√]优秀";
            }
            else if (record->warning_count <= 2) {
                status = "[√]良好";
            }
            else if (record->warning_count <= 5) {
                status = "[!]一般";
            }
            else {
                status = "[!!]较差";
            }

            printf("║ %-4d %-10s %-16s  %-10s %-8d %-6.1f%%    %-7d %-10s ║\n",
                record->record_id,
                record->username,
                start_time_str,
                duration_str,
                record->packet_count,
                record->delivery_rate,
                record->warning_count,
                status);
        }
    }

    printf("╠════════════════════════════════════════════════════════════════════════════════════════════╣\n");
    printf("║ 总记录数: %-3d                                                                               ║\n", record_count);
    printf("╚════════════════════════════════════════════════════════════════════════════════════════════╝\n");

    printf("\n操作说明:\n");
    printf("  1. 输入记录ID查看详情\n");
    printf("  2. 输入 0 返回主菜单\n");
    printf("  3. 输入 -1 清除所有记录\n");
    printf("  4. 输入 -2 导出记录为CSV文件\n");
    printf("\n请输入操作: ");
}

// 显示记录详情
void ShowRecordDetail(int record_id) {
    // 查找记录
    MonitorRecord* record = NULL;
    for (int i = 0; i < record_count; i++) {
        if (records[i].record_id == record_id) {
            record = &records[i];
            break;
        }
    }

    if (!record) {
        printf("未找到ID为%d的记录！\n", record_id);
        Sleep(1500);
        return;
    }

    CLEAR_SCREEN;

    // 格式化时间
    char start_time_str[20], end_time_str[20], duration_str[20];
    TimeToString(record->start_time, start_time_str, sizeof(start_time_str));
    TimeToString(record->end_time, end_time_str, sizeof(end_time_str));
    SecondsToHMS(record->duration, duration_str, sizeof(duration_str));

    printf("╔══════════════════════════════════════════════════════════════════════════════╗\n");
    printf("║                             监测记录详情 #%-4d                              ║\n", record_id);
    printf("╠══════════════════════════════════════════════════════════════════════════════╣\n");
    printf("║                                                                              ║\n");
    printf("║  记录ID: %-65d ║\n", record->record_id);
    printf("║  操作员: %-65s ║\n", record->username);
    printf("║  开始时间: %-62s ║\n", start_time_str);
    printf("║  结束时间: %-62s ║\n", end_time_str);
    printf("║  监测时长: %-62s ║\n", duration_str);
    printf("║                                                                              ║\n");
    printf("║  --------------------------- 流量统计 ---------------------------           ║\n");
    printf("║  总数据包数: %-58d ║\n", record->packet_count);
    printf("║  成功到达数: %-58d ║\n", record->delivered_count);
    printf("║  数据包丢失: %-58d ║\n", record->lost_count);
    printf("║  到达率: %-61.1f%% ║\n", record->delivery_rate);
    printf("║  平均速度: %-60.1f包/秒 ║\n", record->avg_speed);
    printf("║  平均延迟: %-60.1f毫秒 ║\n", record->avg_delay);
    printf("║                                                                              ║\n");
    printf("║  --------------------------- 拥塞检测 ---------------------------           ║\n");
    printf("║  拥塞警告次数: %-55d ║\n", record->warning_count);
    printf("║  最终生成间隔: %-55d毫秒 ║\n", record->final_interval);
    printf("║  流量速度描述: %-58s ║\n", record->traffic_speed_desc);
    printf("║                                                                              ║\n");
    printf("║  --------------------------- 备注信息 ---------------------------           ║\n");
    printf("║  %-70s ║\n", record->description);
    printf("║                                                                              ║\n");
    printf("╚══════════════════════════════════════════════════════════════════════════════╝\n");

    printf("\n按任意键返回记录列表...");
    _getch();
}

// 清除所有记录
void ClearAllRecords() {
    if (record_count == 0) {
        printf("当前没有可清除的记录！\n");
        Sleep(1000);
        return;
    }

    CLEAR_SCREEN;
    printf("╔══════════════════════════════════════════════════╗\n");
    printf("║               确认清除所有记录                   ║\n");
    printf("╠══════════════════════════════════════════════════╣\n");
    printf("║ 这将删除所有 %d 条监测记录，且不可恢复！         ║\n", record_count);
    printf("║                                                  ║\n");
    printf("║  确认清除？(Y/N):                               ║\n");
    printf("╚══════════════════════════════════════════════════╝\n");
    printf(">>> ");

    char confirm;
    scanf(" %c", &confirm);

    if (confirm == 'Y' || confirm == 'y') {
        record_count = 0;
        next_record_id = 1;
        memset(records, 0, sizeof(records));

        // 删除文件
        remove(RECORD_DATA_FILE);

        printf("\n已清除所有监测记录！\n");
    }
    else {
        printf("\n已取消清除操作。\n");
    }

    Sleep(1500);
}

// 获取记录数量
int GetRecordCount() {
    return record_count;
}

// 导出记录为CSV文件
void ExportRecordsToCSV(const char* filename) {
    if (record_count == 0) {
        printf("没有记录可导出！\n");
        Sleep(1000);
        return;
    }

    FILE* file = fopen(filename, "w");
    if (!file) {
        printf("无法创建文件: %s\n", filename);
        Sleep(1000);
        return;
    }

    // 写入CSV标题行
    fprintf(file, "记录ID,操作员,开始时间,监测时长(秒),总数据包,成功到达,数据包丢失,到达率(%%),"
        "平均速度(包/秒),平均延迟(毫秒),拥塞警告次数,最终间隔(毫秒),流量描述,备注\n");

    // 写入数据行
    for (int i = 0; i < record_count; i++) {
        MonitorRecord* record = &records[i];

        // 格式化时间
        char start_time_str[20];
        TimeToString(record->start_time, start_time_str, sizeof(start_time_str));

        // 处理备注中的逗号（用引号括起来）
        char safe_desc[MAX_RECORD_DESC + 2];
        if (strchr(record->description, ',')) {
            snprintf(safe_desc, sizeof(safe_desc), "\"%s\"", record->description);
        }
        else {
            strcpy(safe_desc, record->description);
        }

        fprintf(file, "%d,%s,%s,%d,%d,%d,%d,%.1f,%.1f,%.1f,%d,%d,%s,%s\n",
            record->record_id,
            record->username,
            start_time_str,
            record->duration,
            record->packet_count,
            record->delivered_count,
            record->lost_count,
            record->delivery_rate,
            record->avg_speed,
            record->avg_delay,
            record->warning_count,
            record->final_interval,
            record->traffic_speed_desc,
            safe_desc);
    }

    fclose(file);

    printf("已成功导出 %d 条记录到文件: %s\n", record_count, filename);
    Sleep(2000);
}

// 从文件加载记录
void LoadRecordsFromFile() {
    FILE* file = fopen(RECORD_DATA_FILE, "rb");
    if (!file) {
        // 文件不存在是正常的（第一次运行）
        return;
    }

    // 读取记录数量
    int saved_count;
    fread(&saved_count, sizeof(int), 1, file);

    // 限制读取数量，防止溢出
    int read_count = (saved_count < MAX_RECORDS) ? saved_count : MAX_RECORDS;

    // 读取记录数据
    fread(records, sizeof(MonitorRecord), read_count, file);

    // 查找最大的记录ID
    for (int i = 0; i < read_count; i++) {
        if (records[i].record_id >= next_record_id) {
            next_record_id = records[i].record_id + 1;
        }
    }

    record_count = read_count;

    fclose(file);
}

// 保存记录到文件
void SaveRecordsToFile() {
    FILE* file = fopen(RECORD_DATA_FILE, "wb");
    if (!file) {
        printf("无法保存记录数据！\n");
        return;
    }

    // 写入记录数量
    fwrite(&record_count, sizeof(int), 1, file);

    // 写入记录数据
    fwrite(records, sizeof(MonitorRecord), record_count, file);

    fclose(file);
}
// 在 record.c 中添加：
void ShowRecordManagementMenu() {
    // 确保记录系统已初始化
    static int initialized = 0;
    if (!initialized) {
        InitRecordSystem();
        initialized = 1;
    }

    int choice;
    do {
        ShowAllRecords();

        scanf("%d", &choice);

        if (choice > 0) {
            // 查看记录详情
            ShowRecordDetail(choice);
        }
        else if (choice == -1) {
            // 清除所有记录
            ClearAllRecords();
        }
        else if (choice == -2) {
            // 导出为CSV
            CLEAR_SCREEN;
            printf("请输入导出文件名（例如: records.csv）: ");
            char filename[100];
            scanf("%s", filename);
            ExportRecordsToCSV(filename);
        }
        else if (choice != 0) {
            printf("无效输入！\n");
            Sleep(1000);
        }

    } while (choice != 0);
}