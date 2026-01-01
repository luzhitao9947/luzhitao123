#pragma once
// 必须包含公共头文件：依赖里面的宏定义、协议枚举、状态码
#include "common.h"

/******************************************************************************************
 * 结构体1：网络数据包核心结构体 【NetPacket】
 * 贴合计算机网络专业课知识，完美匹配真实网络数据包的核心字段
 * 所有模拟生成的网络数据包，都是这个结构体的实例
 *****************************************************************************************/
 // 修改NetPacket结构体为：
typedef struct {
	char src_ip[MAX_IP_LEN];     // 源IP地址
	char dst_ip[MAX_IP_LEN];     // 目的IP地址
	ProtocolType proto;          // 传输层协议
	int packet_size;            // 数据包大小
	time_t timestamp;           // 发送时间戳
	// 新增字段
	int packet_id;              // 数据包唯一ID
	int delivery_status;        // 0=未发送, 1=已发送, 2=成功到达, 3=丢失
	int network_delay;          // 网络延迟（毫秒）
} NetPacket;
/******************************************************************************************
 * 结构体2：循环队列结构体 【PacketQueue】
 * 核心存储结构！用于缓存实时产生的网络数据包
 * 选型原因：数据包的网络传输是「先进先出(FIFO)」，队列是最优数据结构
 * 采用循环队列：解决普通队列的内存浪费问题，空间利用率更高，课内重点学的结构
 *****************************************************************************************/
typedef struct {
	NetPacket data[MAX_QUEUE_SIZE];  // 队列存储的元素：网络数据包
	int front;                       // 队头指针：出队位置
	int rear;                        // 队尾指针：入队位置
	int size;                        // 当前队列的数据包数量
} PacketQueue;

/******************************************************************************************
 * 结构体3：单向链表节点 + 链表 【ProtoNode/ProtoList】
 * 用途：专门存储「网络协议的流量统计结果」(TCP/UDP/ICMP各自的发包数、总字节数)
 * 选型原因：协议类型固定只有3种，链表的动态增删特性足够用，实现简单无冗余
 *****************************************************************************************/
typedef struct LinkNode {
	ProtocolType proto;        // 协议类型
	int packet_count;          // 该协议的累计数据包数量
	int total_size;            // 该协议的累计流量字节数
	struct LinkNode* next;     // 链表后继节点指针
} ProtoNode, * ProtoList;

/******************************************************************************************
 * 结构体4：哈希表节点 + 哈希表 【HashNode/IpHashTable】
 * 核心统计结构！基于「离散数学哈希映射」实现，用于快速统计单个IP的累计流量
 * 解决的核心问题：IP地址是字符串，无法直接索引，哈希表可以把IP映射为数组下标
 * 实现方式：拉链法（开散列），解决哈希冲突，课内重点学的哈希表实现方式，必考点
 * 时间复杂度：O(1) 快速查询/插入，远快于链表遍历的O(n)，项目的核心亮点之一
 *****************************************************************************************/
typedef struct HashNode {
	char ip[MAX_IP_LEN];       // 哈希表的键：IP地址
	int packet_count;          // 该IP的累计发包数
	int total_size;            // 该IP的累计流量字节数
	struct HashNode* next;     // 拉链法：冲突时挂载的后继节点
} HashNode;

// 哈希表主体：数组+链表的结合
typedef struct {
	HashNode* table[HASH_TABLE_SIZE];
} IpHashTable;

/******************************************************************************************
 * 结构体5：小顶堆节点 + 小顶堆 【HeapNode/MinHeap】
 * 核心算法结构！专门用于实现「Top-N高流量IP查询」功能
 * 选型原因：小顶堆实现Top-N的时间复杂度为 O(n log k)，远优于冒泡/选择排序的O(n²)
 * 存储规则：按IP的「累计流量字节数」排序，筛选流量最高的前TOP_N个IP
 * 课内重点算法，项目的核心技术亮点，课程设计演讲必讲！
 *****************************************************************************************/
typedef struct {
	char ip[MAX_IP_LEN];       // 待排序的IP地址
	int total_size;            // 排序依据：该IP的累计流量字节数
} HeapNode;

// 小顶堆主体：固定容量为TOP_N（宏定义在common.h，默认Top5）
typedef struct {
	HeapNode data[TOP_N];
	int size;                  // 当前堆中已存储的元素数量
} MinHeap;
// （文件原来的结构体定义不变，在末尾加下面的声明）

// ========== 队列函数声明 ==========
void InitQueue(PacketQueue* q);
int IsQueueEmpty(PacketQueue* q);
int IsQueueFull(PacketQueue* q);
int EnQueue(PacketQueue* q, NetPacket pkt);
int DeQueue(PacketQueue* q, NetPacket* pkt);

// ========== 哈希表函数声明 ==========
void InitHashTable(IpHashTable* ht);

// ========== 小顶堆函数声明 ==========
void InitMinHeap(MinHeap* hp);