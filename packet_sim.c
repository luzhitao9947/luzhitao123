#include "common.h"
#include "traffic_struct.h"

// 外部变量声明
extern time_t program_start_time;

// ===================== 新增：IP池配置 =====================
#define IP_POOL_SIZE 50  // IP池大小，控制IP重复率

// 静态IP池，存储常用的IP地址
static const char* ip_pool[IP_POOL_SIZE] = {
    "192.168.1.1", "192.168.1.2", "192.168.1.10", "192.168.1.15", "192.168.1.20",
    "192.168.1.50", "192.168.1.100", "192.168.1.101", "192.168.1.102", "192.168.1.150",
    "10.0.0.1", "10.0.0.2", "10.0.0.5", "10.0.0.10", "10.0.0.20",
    "172.16.0.1", "172.16.0.10", "172.16.0.20", "172.16.0.30", "172.16.0.40",
    "192.168.0.1", "192.168.0.10", "192.168.0.50", "192.168.0.100", "192.168.0.200",
    "10.10.10.1", "10.10.10.2", "10.10.10.5", "10.10.10.10", "10.10.10.20",
    "172.20.0.1", "172.20.0.10", "172.20.0.20", "172.20.0.30", "172.20.0.40",
    "192.168.2.1", "192.168.2.10", "192.168.2.50", "192.168.2.100", "192.168.2.200",
    "10.20.30.1", "10.20.30.2", "10.20.30.5", "10.20.30.10", "10.20.30.20",
    "172.30.40.1", "172.30.40.10", "172.30.40.20", "172.30.40.30", "172.30.40.40"
};

// ===================== 新增：动态流量控制变量 =====================
static int current_interval_ms = BASE_INTERVAL_MS;  // 当前生成间隔
static int traffic_trend = 0;  // 流量趋势：-1=减少，0=稳定，1=增加
static int congestion_warning_count = 0;  // 拥塞警告计数

// ===================== 工具函数1：智能生成IP（支持IP重复） =====================
void GetRandomIp(char ip_str[]) {
    // 随机决定使用哪种IP生成策略
    int strategy = rand() % 10;  // 0-9

    if (strategy < 7) {  // 70%概率从IP池中选择（IP会重复）
        int ip_index = rand() % IP_POOL_SIZE;
        strcpy(ip_str, ip_pool[ip_index]);
    }
    else if (strategy < 9) {  // 20%概率生成完全随机的IP
        int ip1 = rand() % 256;
        int ip2 = rand() % 256;
        int ip3 = rand() % 256;
        int ip4 = rand() % 256;
        sprintf(ip_str, "%d.%d.%d.%d", ip1, ip2, ip3, ip4);
    }
    else {  // 10%概率生成相似的IP（模拟同一网段）
        int base_ip = rand() % 5;  // 选择基础IP
        int ip1 = 192, ip2 = 168, ip3 = base_ip + 1;
        int ip4 = rand() % 254 + 1;  // 1-254
        sprintf(ip_str, "%d.%d.%d.%d", ip1, ip2, ip3, ip4);
    }
}

// ===================== 工具函数2：动态流量大小生成 =====================
int GenerateDynamicPacketSize() {
    static int last_size = 1024;  // 上次的包大小
    static int trend = 1;         // 趋势：1=增加，-1=减小

    // 随机决定是否改变趋势
    if (rand() % 5 == 0) {  // 20%概率改变趋势
        trend = (rand() % 2 == 0) ? 1 : -1;
    }

    // 生成变化量（模拟网络流量波动）
    int change;
    int change_type = rand() % 10;

    if (change_type < 6) {        // 60%小波动：±10-100字节
        change = (rand() % 91 + 10) * trend;
    }
    else if (change_type < 9) {   // 30%中波动：±100-300字节
        change = (rand() % 201 + 100) * trend;
    }
    else {                         // 10%大波动：±300-800字节
        change = (rand() % 501 + 300) * trend;
    }

    // 计算新大小
    int new_size = last_size + change;

    // 确保在合法范围内
    if (new_size < MIN_PACKET_SIZE) {
        new_size = MIN_PACKET_SIZE;
        trend = 1;  // 强制转为增加趋势
    }
    else if (new_size > MAX_PACKET_SIZE) {
        new_size = MAX_PACKET_SIZE;
        trend = -1; // 强制转为减小趋势
    }

    // 偶尔出现突发流量（10%概率）
    if (rand() % 10 == 0) {
        int burst_type = rand() % 3;
        switch (burst_type) {
        case 0:  // 小突发：接近最小包
            new_size = MIN_PACKET_SIZE + rand() % 200;
            break;
        case 1:  // 中突发：中等大小
            new_size = 500 + rand() % 500;
            break;
        case 2:  // 大突发：接近最大包
            new_size = MAX_PACKET_SIZE - rand() % 200;
            break;
        }
    }

    last_size = new_size;
    return new_size;
}

// ===================== 新增：动态调整流量生成速度 =====================
int GetDynamicInterval() {
    // 每10个包调整一次流量速度（模拟网络负载变化）
    static int packet_counter = 0;
    packet_counter++;

    if (packet_counter % 10 == 0) {
        // 决定流量趋势（随机）
        int trend_decision = rand() % 10;

        if (trend_decision < 3) {        // 30%概率减少流量
            traffic_trend = -1;
            current_interval_ms += (int)(current_interval_ms * TRAFFIC_CHANGE_RATE);
        }
        else if (trend_decision < 7) {   // 40%概率增加流量
            traffic_trend = 1;
            current_interval_ms -= (int)(current_interval_ms * TRAFFIC_CHANGE_RATE);
        }
        else {                            // 30%概率保持稳定
            traffic_trend = 0;
            // 小幅随机波动
            int small_change = (rand() % 21) - 10; // -10到+10毫秒
            current_interval_ms += small_change;
        }

        // 限制在最小和最大间隔之间
        if (current_interval_ms < MIN_INTERVAL_MS) {
            current_interval_ms = MIN_INTERVAL_MS;
        }
        if (current_interval_ms > MAX_INTERVAL_MS) {
            current_interval_ms = MAX_INTERVAL_MS;
        }
    }

    // 添加微小随机抖动（±5毫秒），模拟网络不稳定
    int jitter = (rand() % 11) - 5; // -5到+5毫秒
    return current_interval_ms + jitter;
}

// ===================== 新增：获取当前流量速度描述 =====================
const char* GetTrafficSpeedDesc() {
    if (current_interval_ms <= 100) return "极快";
    if (current_interval_ms <= 200) return "快速";
    if (current_interval_ms <= 500) return "中速";
    if (current_interval_ms <= 800) return "慢速";
    return "极慢";
}

// ===================== 新增：获取流量趋势箭头 =====================
const char* GetTrafficTrendArrow() {
    if (traffic_trend > 0) return "[↑]";  // 流量增加
    if (traffic_trend < 0) return "[↓]";  // 流量减少
    return "→";                         // 流量稳定
}

// ===================== 工具函数3：生成完整的网络数据包（增强版） =====================
NetPacket CreateRandomPacket() {
    NetPacket pkt;

    // 1. 智能生成源IP和目的IP（会有重复）
    GetRandomIp(pkt.src_ip);

    // 目的IP有70%概率来自同一网段（模拟真实通信）
    if (rand() % 10 < 7) {
        // 从IP池中随机选一个作为目的IP
        int dest_index = rand() % IP_POOL_SIZE;
        strcpy(pkt.dst_ip, ip_pool[dest_index]);
    }
    else {
        // 完全随机的目的IP
        GetRandomIp(pkt.dst_ip);
    }

    // 2. 协议类型加权随机（模拟真实网络分布）
    int proto_rand = rand() % 100;
    if (proto_rand < 60) {         // 60% TCP
        pkt.proto = PROTO_TCP;
    }
    else if (proto_rand < 90) {    // 30% UDP
        pkt.proto = PROTO_UDP;
    }
    else {                          // 10% ICMP
        pkt.proto = PROTO_ICMP;
    }

    // 3. 动态生成数据包大小（不再是固定范围随机）
    pkt.packet_size = GenerateDynamicPacketSize();

    // 4. 使用相对时间戳
    pkt.timestamp = time(NULL) - program_start_time;

    // ===== 新增：初始化传输状态 =====
    pkt.delivery_status = 1;  // 默认已发送
    pkt.network_delay = 0;    // 默认无延迟

    return pkt;
}
// 在文件末尾（CreateRandomPacket函数之后）添加以下函数：

// ===================== 新增：访问函数 =====================

// 获取拥塞警告次数
int GetCongestionWarningCount() {
    return congestion_warning_count;
}

// 获取当前生成间隔（毫秒）
int GetCurrentInterval() {
    return current_interval_ms;
}

// 重置拥塞警告计数
void ResetCongestionWarningCount() {
    congestion_warning_count = 0;
}

// 设置当前生成间隔（用于外部调整）
void SetCurrentInterval(int interval) {
    if (interval < MIN_INTERVAL_MS) interval = MIN_INTERVAL_MS;
    if (interval > MAX_INTERVAL_MS) interval = MAX_INTERVAL_MS;
    current_interval_ms = interval;
}
// ===================== 新增：简单到达判断函数 =====================

// 全局数据包ID计数器
static int global_packet_id = 1000;

// 判断数据包是否到达目的IP
int CheckPacketDelivery(NetPacket* pkt) {
    if (!pkt) return 0;

    // 生成数据包ID
    pkt->packet_id = global_packet_id++;

    // 模拟丢包：10%概率丢包
    if ((rand() % 100) < PACKET_LOSS_RATE) {
        pkt->delivery_status = 3;  // 丢失
        pkt->network_delay = 0;
        return 0;  // 返回0表示丢失
    }

    // 模拟网络延迟
    pkt->network_delay = NETWORK_DELAY_MIN + (rand() % (NETWORK_DELAY_MAX - NETWORK_DELAY_MIN + 1));

    // 协议类型影响到达率
    if (pkt->proto == PROTO_TCP) {
        // TCP有重传机制，到达率更高
        if ((rand() % 100) < 5) {  // TCP只有5%丢包率
            pkt->delivery_status = 3;  // 丢失
            pkt->network_delay = 0;
            return 0;
        }
    }

    pkt->delivery_status = 2;  // 成功到达
    return 1;  // 返回1表示到达
}