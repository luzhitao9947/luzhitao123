// 引入项目核心头文件，顺序不影响，VS可自动识别include文件夹内的头文件
#include "common.h"
#include "traffic_struct.h"
#include "user.h"  // 新增：引入用户管理头文件

// 定义程序启动时间（全局变量，用于计算相对时间戳）
time_t program_start_time;

// 新增：工具函数声明（来自utils/packet_sim.c）
void GetRandomIp(char ip_str[]);
NetPacket CreateRandomPacket();

// ====================== 声明所有功能函数 ======================
void StartMonitor(PacketQueue* q, IpHashTable* ht);
void ShowSlideWindowStat(PacketQueue* q);
void ShowTopNIP(PacketQueue* q, IpHashTable* ht, MinHeap* hp);
void ShowProtoStat(PacketQueue* q);

// ====================== 主函数：程序入口 ======================
int main() {
    // 1. 初始化用户系统（必须在所有功能之前）
    InitUserSystem();
    // 2. 初始化记录系统（新增）
    InitRecordSystem();
    // 3. 显示登录菜单，要求用户登录
    ShowLoginMenu();

    // 4. 记录程序启动时间（用于计算相对时间戳）
    program_start_time = time(NULL);

    // 5. 定义并初始化所有核心数据结构
    PacketQueue pkt_queue;  // 数据包队列
    InitQueue(&pkt_queue);  // 队列初始化

    IpHashTable ip_hash;    // IP流量哈希表
    InitHashTable(&ip_hash); // 哈希表初始化

    MinHeap top_heap;       // Top-N小顶堆
    InitMinHeap(&top_heap); // 堆初始化

    // 6. 初始化随机数种子：为后续模拟随机数据包做准备
    srand((unsigned int)time(NULL));

    int user_choice = -1;   // 用户菜单选择项
    while (1) { // 死循环：持续显示菜单，直到用户选择退出
        CLEAR_SCREEN; // 清屏：美化界面，宏定义在common.h

        // ====================== 显示当前用户信息 ======================
        User* current = GetCurrentUser();
        printf("╔══════════════════════════════════════════════════════════╗\n");
        printf("║                    智能网络流量监控系统 (C语言版)           ║\n");
        printf("║                    大二网络工程 课程设计                ║\n");
        printf("╠══════════════════════════════════════════════════════════╣\n");
        printf("║  当前用户：%-30s                   ║\n", current ? current->username : "未登录");
        printf("╠══════════════════════════════════════════════════════════╣\n");
        printf("║  核心技术：队列+哈希表+小顶堆+链表 | 滑动窗口+Top-N查询 ║\n");
        printf("╠══════════════════════════════════════════════════════════╣\n");
        printf("║  1 - 启动智能流量监控（动态流量+拥塞预警+IP重复）       ║\n");
        printf("║  2 - 查看滑动窗口统计（最近%d秒实时流量）               ║\n", SLIDE_WINDOW_TIME);
        printf("║  3 - 查看TOP-%d 高流量IP地址排行                        ║\n", TOP_N);
        printf("║  4 - 查看网络协议流量占比（TCP/UDP/ICMP）               ║\n");
        printf("║  5 - 用户管理（修改密码、查看信息等）                   ║\n");
        printf("║  6 - 监测记录管理（查看历史记录）                     ║\n");  // 新增
        printf("║  7 - 注销当前用户                                       ║\n");
        printf("║  0 - 退出系统                                           ║\n");
        printf("╚══════════════════════════════════════════════════════════╝\n");
        printf("请输入您的操作选择（0-7）：");
        scanf("%d", &user_choice);

        // 菜单功能分支选择
        switch (user_choice) {
        case 1:
            StartMonitor(&pkt_queue, &ip_hash);
            break;
        case 2:
            ShowSlideWindowStat(&pkt_queue);
            break;
        case 3:
            ShowTopNIP(&pkt_queue, &ip_hash, &top_heap);
            break;
        case 4:
            ShowProtoStat(&pkt_queue);
            break;
        case 5: 
            ShowUserManagementMenu();
            break;
        case 6:
            ShowRecordManagementMenu();
            break;
        case 7:
            UserLogout();
            ShowLoginMenu();
            break;
        case 0:
            CLEAR_SCREEN;
            printf("┌────────────────────────────────┐\n");
            printf("│ 感谢使用网络流量监控系统，再见！ │\n");
            printf("└────────────────────────────────┘\n");
            Sleep(1000);
            return 0; // 退出程序，正常结束
        default:
            printf("\n【错误】输入无效！请输入0-7之间的数字！\n");
            Sleep(1500); // 延时1.5秒，让用户看到错误提示
            break;
        }
    }
    return 0;
}