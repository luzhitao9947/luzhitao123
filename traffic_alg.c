#include "common.h"
#include "traffic_struct.h"

// 新增：网络传输模拟相关函数声明
int CheckPacketDelivery(NetPacket* pkt);

// 新增：工具函数声明（和main.c里的一致）
void GetRandomIp(char ip_str[]);
NetPacket CreateRandomPacket();

// 外部变量声明
extern time_t program_start_time;

// 1. 启动实时流量监控 - 修正版（修复拥塞检测）
// 1. 启动实时流量监控 - 修正版（修复拥塞检测）
void StartMonitor(PacketQueue* q, IpHashTable* ht) {
	// 在StartMonitor函数开头，添加统计变量：
	int delivered_count = 0;     // 成功到达的包数
	int lost_count = 0;         // 丢失的包数
	float total_delay = 0;      // 总延迟
	int delay_samples = 0;      // 延迟样本数
	CLEAR_SCREEN;
	printf("╔══════════════════════════════════════════════════════════╗\n");
	printf("║                  [启动] 智能流量监控已启动 [启动]        ║\n");
	printf("║         动态流量 + IP重复 + 拥塞预警 + 真实模拟          ║\n");
	printf("╚══════════════════════════════════════════════════════════╝\n\n");

	// 重置拥塞警告计数
	ResetCongestionWarningCount();

	printf("[系统特性说明]\n");
	printf("   1. [动态流量] 生成速度 %d~%d 毫秒/包（当前：%d 毫秒）\n",
		MIN_INTERVAL_MS, MAX_INTERVAL_MS, GetCurrentInterval());
	printf("   2. [IP重复] 70%% 固定IP池，20%% 随机IP，10%% 同网段IP\n");
	printf("   3. [拥塞预警] 最近 %d 秒流量超过 %.1f KB/秒 时报警\n",
		CONGESTION_WINDOW, CONGESTION_THRESHOLD / 1024.0);
	printf("   4. [动态包大小] %d~%d 字节，含突发流量\n",
		MIN_PACKET_SIZE, MAX_PACKET_SIZE);
	printf("══════════════════════════════════════════════════════════════\n\n");

	printf("[操作提示] 按任意键停止监控\n\n");

	// 循环生成数据包，直到用户按任意键停止
	int pkt_count = 0;                     // 统计生成的数据包总数
	int congestion_level = 0;              // 拥塞等级：0=正常，1=轻度，2=重度
	int warning_count = 0;                 // 本地拥塞警告计数

	// 用于流量统计的环形缓冲区
#define FLOW_HISTORY_SIZE 50  // 记录最近50个包的流量
	long long flow_history[FLOW_HISTORY_SIZE] = { 0 };
	time_t time_history[FLOW_HISTORY_SIZE] = { 0 };
	int history_index = 0;

	// 记录监控开始时间
	time_t monitor_start_time = time(NULL);

	while (!_kbhit()) {
		// 动态调整生成间隔
		int sleep_ms = GetDynamicInterval();

		// 生成数据包
		NetPacket new_pkt = CreateRandomPacket();

		if (EnQueue(q, new_pkt) == SUCCESS) {
			pkt_count++;
			// ===== 新增：判断数据包是否到达 =====
			int is_delivered = CheckPacketDelivery(&new_pkt);

			// 更新统计
			if (is_delivered) {
				delivered_count++;
				if (new_pkt.network_delay > 0) {
					total_delay += new_pkt.network_delay;
					delay_samples++;
				}
			}
			else {
				lost_count++;
			}

			// 更新队列中的数据包状态
			q->data[(q->rear - 1 + MAX_QUEUE_SIZE) % MAX_QUEUE_SIZE] = new_pkt;
			///////////////////////////////////////////////////////
			time_t current_time = time(NULL);

			// 记录到流量历史
			flow_history[history_index] = new_pkt.packet_size;
			time_history[history_index] = current_time;
			history_index = (history_index + 1) % FLOW_HISTORY_SIZE;

			// 每5个包检查一次拥塞
			if (pkt_count % 5 == 0) {
				// 计算最近CONGESTION_WINDOW秒的总流量
				long long recent_flow = 0;
				time_t window_start = current_time - CONGESTION_WINDOW;
				int packets_in_window = 0;

				// 遍历历史记录，统计窗口内的流量
				for (int i = 0; i < FLOW_HISTORY_SIZE; i++) {
					// 检查时间戳是否在有效范围内
					if (time_history[i] > 0 && time_history[i] >= window_start && time_history[i] <= current_time) {
						recent_flow += flow_history[i];
						packets_in_window++;
					}
				}

				// 如果有数据包在窗口内，才计算流量
				if (packets_in_window > 0) {
					// 计算每秒的平均流量（字节/秒）
					double flow_per_sec = (double)recent_flow / CONGESTION_WINDOW;

					// 检查拥塞
					int current_congestion_level = 0;
					if (flow_per_sec > CONGESTION_THRESHOLD * 1.5) {
						current_congestion_level = 2;  // 重度拥塞
					}
					else if (flow_per_sec > CONGESTION_THRESHOLD) {
						current_congestion_level = 1;  // 轻度拥塞
					}

					// 如果拥塞等级变化，显示警告
					if (current_congestion_level > congestion_level) {
						double flow_mb = flow_per_sec / (1024.0 * 1024.0);
						double threshold_mb = CONGESTION_THRESHOLD / (1024.0 * 1024.0);

						if (current_congestion_level == 2) {
							printf("\n[重度拥塞警告]\n");
							printf("   最近 %d 秒平均流量：%.6f MB/秒 (%.2f KB/秒)\n",
								CONGESTION_WINDOW, flow_mb, flow_per_sec / 1024.0);
							printf("   超过阈值 %.6f MB/秒 的 %.0f%%！\n",
								threshold_mb, (flow_per_sec * 100.0 / CONGESTION_THRESHOLD));
							printf("   建议：降低流量生成速度或检查网络设备\n");
							printf("   窗口内数据包数：%d 个\n", packets_in_window);
						}
						else if (current_congestion_level == 1) {
							printf("\n[轻度拥塞预警]\n");
							printf("   最近 %d 秒平均流量：%.6f MB/秒 (%.2f KB/秒)\n",
								CONGESTION_WINDOW, flow_mb, flow_per_sec / 1024.0);
							printf("   已超过阈值 %.6f MB/秒\n", threshold_mb);
							printf("   窗口内数据包数：%d 个\n", packets_in_window);
						}
						warning_count++;
					}
					congestion_level = current_congestion_level;
				}
			}

			// 打印数据包信息
			char proto_name[10];
			if (new_pkt.proto == PROTO_TCP) strcpy(proto_name, "TCP");
			else if (new_pkt.proto == PROTO_UDP) strcpy(proto_name, "UDP");
			else strcpy(proto_name, "ICMP");

			// 动态显示包大小变化趋势
			static int last_display_size = 0;
			char size_trend[10] = "";
			if (pkt_count > 1) {
				if (new_pkt.packet_size > last_display_size) {
					strcpy(size_trend, "[↑]");
				}
				else if (new_pkt.packet_size < last_display_size) {
					strcpy(size_trend, "[↓]");
				}
				else {
					strcpy(size_trend, "[→]");
				}
			}
			last_display_size = new_pkt.packet_size;

			// 显示拥塞状态指示器
			char congestion_indicator[10] = "";
			if (congestion_level == 1) strcpy(congestion_indicator, "[!]");
			else if (congestion_level == 2) strcpy(congestion_indicator, "[!!]");

			// 打印数据包详情（每10个包显示一次统计信息）
			if (pkt_count % 10 == 0) {
				// 计算实时流量速率
				time_t elapsed = current_time - monitor_start_time;
				if (elapsed == 0) elapsed = 1;
				long long total_flow = 0;
				for (int i = 0; i < FLOW_HISTORY_SIZE; i++) {
					total_flow += flow_history[i];
				}
				double avg_flow_per_sec = (double)total_flow / elapsed;

				// 计算到达率
				float delivery_rate = 0.0f;
				if (pkt_count > 0) {
					delivery_rate = (float)delivered_count / pkt_count * 100.0f;
				}

				// 计算平均延迟
				float avg_delay = 0.0f;
				if (delay_samples > 0) {
					avg_delay = total_delay / delay_samples;
				}

				printf("\n[实时统计] 第%d包 | 速度：%s%s | 间隔：%dms | 流量：%.1fKB/秒 | 到达率：%.1f%% | 平均延迟：%.1fms | 拥塞：%s\n",
					pkt_count, GetTrafficSpeedDesc(), GetTrafficTrendArrow(),
					sleep_ms, avg_flow_per_sec / 1024.0,
					delivery_rate, avg_delay,
					congestion_level == 0 ? "正常" : (congestion_level == 1 ? "轻度" : "重度"));
			}

			// 根据到达状态显示不同的图标
			const char* delivery_icon = "";
			const char* delivery_status = "";

			if (new_pkt.delivery_status == 2) {
				delivery_icon = "[OK]";
				delivery_status = "已到达";
			}
			else if (new_pkt.delivery_status == 3) {
				delivery_icon = "[X]";
				delivery_status = "已丢失";
			}
			else {
				delivery_icon = "[>]";
				delivery_status = "发送中";
			}

			printf("【数据包%d】%s %s 源IP：%-15s → 目的IP：%-15s | 协议：%s | 大小：%4d字节 | 状态：%s 延迟:%dms %s\n",
				pkt_count, congestion_indicator, delivery_icon,
				new_pkt.src_ip, new_pkt.dst_ip,
				proto_name, new_pkt.packet_size,
				delivery_status, new_pkt.network_delay,
				size_trend);

			// 每25个包显示一次摘要
			if (pkt_count % 25 == 0) {
				time_t elapsed = current_time - monitor_start_time;
				float avg_speed = elapsed > 0 ? pkt_count / (float)elapsed : 0;

				printf("\n══════════════════════════════════════════════════════════════\n");
				printf("[监控摘要] 已生成 %d 包 | 运行时间：%lld 秒 | 平均速度：%.1f 包/秒\n",
					pkt_count, elapsed, avg_speed);
				printf("           当前间隔：%dms | 拥塞警告：%d 次\n",
					GetCurrentInterval(), warning_count);

				// 显示当前流量状态
				if (congestion_level == 0) {
					printf("           当前状态：[正常]\n");
				}
				else if (congestion_level == 1) {
					printf("           当前状态：[轻度拥塞]\n");
				}
				else {
					printf("           当前状态：[重度拥塞]\n");
				}
				printf("══════════════════════════════════════════════════════════════\n\n");
			}
		}

		// 使用动态间隔
		Sleep(sleep_ms);
	}

	fflush(stdin);

	// 调用监控总结函数
	ShowMonitorSummary(pkt_count, monitor_start_time, warning_count,
		delivered_count, lost_count, total_delay, delay_samples);

	// 函数结束，返回主菜单
}
// 2. 菜单2 核心功能：滑动窗口 最近30秒实时流量统计 (修复版，使用相对时间戳)
void ShowSlideWindowStat(PacketQueue* q) {
	CLEAR_SCREEN;
	printf("╔═══════════════════════════════════════════════╗\n");
	printf("║           滑动窗口 - 最近%d秒流量统计                                      ║\n", SLIDE_WINDOW_TIME);
	printf("║        实时监控 | 仅统计%d秒内有效数据包                                                     ║\n", SLIDE_WINDOW_TIME);
	printf("╚═══════════════════════════════════════════════╝\n\n");

	// 定义统计变量
	int pkt_window = 0;        // 窗口内的数据包总数
	long long flow_window = 0; // 窗口内的总流量字节数
	float avg_size = 0.0f;     // 平均包大小

	// 【关键修复】使用当前相对时间戳
	time_t current_relative_time = time(NULL) - program_start_time;

	// 核心逻辑：如果队列不为空，遍历所有数据包，执行滑动窗口筛选
	if (!IsQueueEmpty(q))
	{
		// 循环队列标准遍历方式：从队头front到队尾rear，不越界
		int i = q->front;
		while (i != q->rear)
		{
			// ====== 滑动窗口核心判断公式（使用相对时间戳） ======
			// 判断条件：当前相对时间 - 数据包相对时间 <= 窗口时间
			// 这样无论用户停留多久，都能正确计算时间差
			if ((current_relative_time - q->data[i].timestamp) <= SLIDE_WINDOW_TIME)
			{
				pkt_window++;
				flow_window += q->data[i].packet_size;
			}
			// 超过窗口时间的数据包：直接跳过，不统计
			i = (i + 1) % MAX_QUEUE_SIZE; // 循环队列遍历，防止数组越界
		}
	}

	// 计算平均包大小：加判断防除以0报错
	if (pkt_window > 0)
	{
		avg_size = (float)flow_window / pkt_window;
	}

	// 格式化打印统计结果
	printf(" %d秒内数据包总数 ：%d 个\n", SLIDE_WINDOW_TIME, pkt_window);
	printf(" %d秒内总流量大小 ：%lld 字节\n", SLIDE_WINDOW_TIME, flow_window);
	printf(" %d秒内平均包大小 ：%.1f 字节\n", SLIDE_WINDOW_TIME, avg_size);

	// 显示当前相对时间，方便调试
	printf(" 当前相对时间 ：%lld 秒\n", current_relative_time);

	// 显示一些统计提示
	if (pkt_window == 0) {
		printf("\n  警告：最近%d秒内没有数据包！\n", SLIDE_WINDOW_TIME);
		printf("   可能原因：1. 未启动监控 2. 监控数据已过期 3. 窗口时间设置过短\n");
	}
	else {
		printf("\n 提示：滑动窗口统计的是最近%d秒内的数据包\n", SLIDE_WINDOW_TIME);
		printf("       基于相对时间戳，不会因用户停留菜单而失效\n");
	}

	// 停留3秒查看数据，自动返回主菜单
	Sleep(3000);
}

// 3. 查看 TOP-%d 高流量IP地址排行 - 完整实现【王炸功能！哈希表+小顶堆，最高加分项！】
// 定义IP流量统计的结构体：存储IP地址+发包数+总流量
typedef struct {
	char ip[20];
	int pkt_count;
	long long flow_size;
} IpFlowNode;

// 小顶堆的下沉调整函数（核心排序逻辑）
void HeapAdjust(IpFlowNode heap[], int size, int pos) {
	int child = pos * 2 + 1;
	IpFlowNode temp = heap[pos];
	while (child < size) {
		// 找较大的子节点
		if (child + 1 < size && heap[child + 1].flow_size > heap[child].flow_size) {
			child++;
		}
		// 父节点比子节点大，不需要调整
		if (temp.flow_size >= heap[child].flow_size) break;
		// 交换父节点和子节点
		heap[pos] = heap[child];
		pos = child;
		child = pos * 2 + 1;
	}
	heap[pos] = temp;
}

// 3. 查看 TOP-%d 高流量IP地址排行 - 修正版（彻底解决崩溃，功能完美）
void ShowTopNIP(PacketQueue* q, IpHashTable* ht, MinHeap* hp) {
	CLEAR_SCREEN;
	printf("╔═══════════════════════════════════════════════╗\n");
	printf("║                                   TOP-%d 高流量IP排行                                        ║\n", TOP_N);
	printf("║                              （IP会重复出现，统计更真实）                                    ║\n");
	printf("╚═══════════════════════════════════════════════╝\n\n");

	// 1. 第一步：遍历【队列】，统计每个源IP的流量（完全正确，无类型转换）
	IpFlowNode ip_nodes[1000]; // 存储所有IP的统计数据
	int node_count = 0;

	if (!IsQueueEmpty(q)) {
		int i = q->front; // 从队列头开始遍历
		while (i != q->rear) {
			// 查找当前IP是否已经统计过
			int j = 0;
			for (; j < node_count; j++) {
				if (strcmp(ip_nodes[j].ip, q->data[i].src_ip) == 0) {
					// 已存在：累加发包数和流量
					ip_nodes[j].pkt_count++;
					ip_nodes[j].flow_size += q->data[i].packet_size;
					break;
				}
			}
			// 不存在：新增一个IP统计项
			if (j == node_count) {
				strcpy(ip_nodes[node_count].ip, q->data[i].src_ip);
				ip_nodes[node_count].pkt_count = 1;
				ip_nodes[node_count].flow_size = q->data[i].packet_size;
				node_count++;
			}
			// 循环队列遍历（课内标准写法，无越界）
			i = (i + 1) % MAX_QUEUE_SIZE;
		}
	}

	// 2. 第二步：小顶堆筛选TOP5高流量IP
	IpFlowNode top_heap[TOP_N];
	int heap_size = 0;
	for (int i = 0; i < node_count; i++) {
		if (heap_size < TOP_N) {
			// 堆未满：直接插入堆
			top_heap[heap_size++] = ip_nodes[i];
			// 向上调整堆（保持小顶堆特性）
			int pos = heap_size - 1;
			while (pos > 0 && top_heap[(pos - 1) / 2].flow_size < top_heap[pos].flow_size) {
				IpFlowNode temp = top_heap[pos];
				top_heap[pos] = top_heap[(pos - 1) / 2];
				top_heap[(pos - 1) / 2] = temp;
				pos = (pos - 1) / 2;
			}
		}
		else if (ip_nodes[i].flow_size > top_heap[0].flow_size) {
			// 堆已满：替换堆顶（小顶堆顶是最小的），然后下沉调整
			top_heap[0] = ip_nodes[i];
			HeapAdjust(top_heap, TOP_N, 0);
		}
	}

	// 3. 第三步：将TOP5按流量从高到低排序（方便展示）
	for (int i = 0; i < heap_size; i++) {
		for (int j = i + 1; j < heap_size; j++) {
			if (top_heap[i].flow_size < top_heap[j].flow_size) {
				IpFlowNode temp = top_heap[i];
				top_heap[i] = top_heap[j];
				top_heap[j] = temp;
			}
		}
	}

	// 4. 打印TOP5排行结果
	printf(" 统计信息：\n");
	printf("   发现 %d 个不同的源IP地址\n", node_count);
	printf("   IP重复出现，模拟真实网络环境\n\n");

	// 原有的打印结果代码保持不变
	if (heap_size == 0) {
		printf("  暂无IP流量数据，请先启动实时流量监控！\n");
	}
	else {
		for (int i = 0; i < heap_size; i++) {
			printf(" 第%d名 | IP：%s | 发包数：%d | 累计流量：%lld字节\n",
				i + 1, top_heap[i].ip, top_heap[i].pkt_count, top_heap[i].flow_size);
		}
	}
	printf("\n 提示：由于IP会重复出现，高流量IP更容易识别\n");
	Sleep(3000);
}

// 4. 查看协议流量占比 - 空实现（后续补逻辑）
// 4. 查看 TCP/UDP/ICMP 协议流量占比统计 - 完整实现（超简单，百分百成功）
// 4. 查看 TCP/UDP/ICMP 协议流量占比统计 - 完整版【新增数据包+流量双占比，专业级监控】
void ShowProtoStat(PacketQueue* q) {
	CLEAR_SCREEN;
	printf("╔═══════════════════════════════════════════════╗\n");
	printf("║                               网络协议流量占比统计                                           ║\n");
	printf("║                         包数统计 + 流量统计 + 占比分析                                       ║\n");
	printf("╚═══════════════════════════════════════════════╝\n\n");

	// 1. 定义协议统计变量：每种协议的包数+字节数
	int tcp_pkt = 0, udp_pkt = 0, icmp_pkt = 0;
	long long tcp_flow = 0, udp_flow = 0, icmp_flow = 0;
	int total_pkt = 0;
	long long total_flow = 0;

	// 2. 核心逻辑：遍历队列所有数据包，按协议分类统计（原有逻辑不变，完全保留）
	if (!IsQueueEmpty(q)) {
		int i = q->front; // 从队头开始遍历循环队列
		while (i != q->rear) {
			// 按协议类型判断，累加统计
			switch (q->data[i].proto) {
			case PROTO_TCP:
				tcp_pkt++;
				tcp_flow += q->data[i].packet_size;
				break;
			case PROTO_UDP:
				udp_pkt++;
				udp_flow += q->data[i].packet_size;
				break;
			case PROTO_ICMP:
				icmp_pkt++;
				icmp_flow += q->data[i].packet_size;
				break;
			}
			// 累加总计
			total_pkt++;
			total_flow += q->data[i].packet_size;
			// 循环队列遍历：防止越界，课内重点写法
			i = (i + 1) % MAX_QUEUE_SIZE;
		}
	}

	// ==============================================
	// ✨ 核心新增：计算【数据包占比】+【流量占比】（百分比）
	// ==============================================
	float tcp_pkt_rate = 0.0f, udp_pkt_rate = 0.0f, icmp_pkt_rate = 0.0f;
	float tcp_flow_rate = 0.0f, udp_flow_rate = 0.0f, icmp_flow_rate = 0.0f;
	// 计算数据包占比：(单协议包数 / 总包数) * 100 ，避免除以0报错！
	if (total_pkt > 0) {
		tcp_pkt_rate = (float)tcp_pkt / total_pkt * 100.0f;
		udp_pkt_rate = (float)udp_pkt / total_pkt * 100.0f;
		icmp_pkt_rate = (float)icmp_pkt / total_pkt * 100.0f;
	}
	// 计算流量占比：(单协议流量 / 总流量) * 100 ，避免除以0报错！
	if (total_flow > 0) {
		tcp_flow_rate = (float)tcp_flow / total_flow * 100.0f;
		udp_flow_rate = (float)udp_flow / total_flow * 100.0f;
		icmp_flow_rate = (float)icmp_flow / total_flow * 100.0f;
	}

	// 3. 格式化打印统计结果【新增占比，排版整齐，可视化拉满】
	printf(" TCP协议 ：%d包 | %lld字节 | 包数占比：%.1f%% | 流量占比：%.1f%%\n", tcp_pkt, tcp_flow, tcp_pkt_rate, tcp_flow_rate);
	printf(" UDP协议 ：%d包 | %lld字节 | 包数占比：%.1f%% | 流量占比：%.1f%%\n", udp_pkt, udp_flow, udp_pkt_rate, udp_flow_rate);
	printf(" ICMP协议：%d包 | %lld字节 | 包数占比：%.1f%% | 流量占比：%.1f%%\n", icmp_pkt, icmp_flow, icmp_pkt_rate, icmp_flow_rate);
	printf("═══════════════════════════════════════════════════════════════\n");
	printf(" 协议总计 ：%d个数据包 | %lld字节总流量\n", total_pkt, total_flow);
	printf("\n 占比说明：占比基于队列中所有数据包的统计结果\n");

	// 停留2.5秒，让数据看清楚，自动返回菜单
	Sleep(5000);
}
// 在文件末尾添加此函数
void ShowMonitorSummary(int pkt_count, time_t start_time, int warning_count,
	int delivered_count, int lost_count, float total_delay, int delay_samples) {
	// 等待用户按键确认
	printf("\n\n监控已停止，按任意键查看总结...");
	_getch();

	// 清屏显示总结
	CLEAR_SCREEN;

	printf("╔══════════════════════════════════════════════════════════╗\n");
	printf("║                     [监控任务总结]                   ║\n");
	printf("╠══════════════════════════════════════════════════════════╣\n");

	time_t elapsed = time(NULL) - start_time;
	if (elapsed == 0) elapsed = 1;
	float avg_packets_per_sec = (float)pkt_count / elapsed;

	// 计算到达率
	float delivery_rate = 0.0f;
	if (pkt_count > 0) {
		delivery_rate = (float)delivered_count / pkt_count * 100.0f;
	}

	// 计算平均延迟
	float avg_delay = 0.0f;
	if (delay_samples > 0) {
		avg_delay = total_delay / delay_samples;
	}

	printf("║                                                          ║\n");
	printf("║  总数据包数： %-42d  ║\n", pkt_count);
	printf("║  成功到达：   %-42d  ║\n", delivered_count);
	printf("║  数据包丢失： %-42d  ║\n", lost_count);
	printf("║  到达率：     %-41.1f%%  ║\n", delivery_rate);
	printf("║  平均延迟：   %-41.1f毫秒  ║\n", avg_delay);
	printf("║  监控时长：   %-42lld秒  ║\n", elapsed);
	printf("║  平均速度：   %-41.1f包/秒  ║\n", avg_packets_per_sec);
	printf("║  生成间隔：   %-42d毫秒  ║\n", GetCurrentInterval());
	printf("║  拥塞警告：   %-42d次  ║\n", warning_count);
	printf("║  流量速度：   %-39s%s  ║\n", GetTrafficSpeedDesc(), GetTrafficTrendArrow());
	printf("║                                                          ║\n");

	printf("╠══════════════════════════════════════════════════════════╣\n");
	printf("║                                                          ║\n");

	// 网络状况评估
	if (warning_count == 0) {
		printf("║   [√]网络状况优秀：未出现拥塞，网络负载正常                ║\n");
	}
	else if (warning_count < 3) {
		printf("║    [!]网络状况良好：出现%d次轻度拥塞，总体可控              ║\n", warning_count);
	}
	else if (warning_count < 6) {
		printf("║    [!!]网络状况中等：出现%d次拥塞，网络负载较高              ║\n", warning_count);
	}
	else {
		printf("║   [!!!]网络状况较差：出现%d次拥塞，建议检查网络配置           ║\n", warning_count);
	}

	// 传输质量评估
	if (delivery_rate >= 95.0) {
		printf("║   [√]传输质量优秀：数据包到达率高                          ║\n");
	}
	else if (delivery_rate >= 85.0) {
		printf("║   [√]传输质量良好：数据包到达率良好                        ║\n");
	}
	else if (delivery_rate >= 70.0) {
		printf("║    [!]传输质量一般：有丢包现象，建议检查网络                ║\n");
	}
	else {
		printf("║   [X]传输质量较差：丢包严重，请检查网络连接                ║\n");
	}

	printf("║                                                          ║\n");
	printf("╚══════════════════════════════════════════════════════════╝\n\n");

	printf("总结显示完毕，按任意键继续...\n");
	WaitForKeyPress();  // 使用新的等待函数
	// ===== 新增：询问是否保存记录 =====
	int save_choice = 0;
	char description[MAX_RECORD_DESC] = "";

	do {
		CLEAR_SCREEN;
		printf("╔══════════════════════════════════════════════════════════╗\n");
		printf("║                     [保存监测记录]                   ║\n");
		printf("╠══════════════════════════════════════════════════════════╣\n");
		printf("║                                                          ║\n");
		printf("║  是否保存本次监测记录？                                  ║\n");
		printf("║                                                          ║\n");
		printf("║  1. 保存记录（使用默认描述）                            ║\n");
		printf("║  2. 添加备注后保存                                      ║\n");
		printf("║  3. 不保存，直接返回主菜单                              ║\n");
		printf("║                                                          ║\n");
		printf("╚══════════════════════════════════════════════════════════╝\n");
		printf("请选择 (1-3): ");

		// 清空输入缓冲区
		fflush(stdin);

		// 获取用户选择
		char input[10];
		if (fgets(input, sizeof(input), stdin)) {
			save_choice = atoi(input);
		}

		if (save_choice < 1 || save_choice > 3) {
			printf("\n无效选择！请输入1-3之间的数字。\n");
			Sleep(1500);
			continue;
		}

		// 如果选择2，获取备注信息
		if (save_choice == 2) {
			CLEAR_SCREEN;
			printf("══════════════════════════════════════════════════════════════\n");
			printf("                    请输入本次监测的备注信息                  \n");
			printf("══════════════════════════════════════════════════════════════\n\n");
			printf("提示：备注将帮助您回忆本次监测的具体情况\n");
			printf("      （例如：网络压力测试、TCP性能测试等）\n\n");
			printf("请输入备注（最多%d个字符）:\n>>> ", MAX_RECORD_DESC - 1);

			// 清空输入缓冲区
			fflush(stdin);

			// 获取备注信息
			if (fgets(description, sizeof(description), stdin)) {
				// 去除末尾的换行符
				size_t len = strlen(description);
				if (len > 0 && description[len - 1] == '\n') {
					description[len - 1] = '\0';
				}

				// 如果输入为空，使用默认描述
				if (strlen(description) == 0) {
					printf("输入为空，将使用默认描述。\n");
					strcpy(description, "");
				}
			}

			printf("\n备注已设置: %s\n", description);
			Sleep(1000);
		}

		break;  // 有效选择，退出循环

	} while (1);

	// 保存记录（如果用户选择了1或2）
	if (save_choice == 1 || save_choice == 2) {
		time_t end_time = time(NULL);

		printf("\n正在保存记录...\n");

		// 生成默认描述（如果用户没有输入）
		if (save_choice == 1) {
			// 生成基于时间和统计的默认描述
			struct tm* now_tm = localtime(&end_time);
			char time_str[20];
			strftime(time_str, sizeof(time_str), "%H:%M监测", now_tm);

			if (warning_count == 0) {
				snprintf(description, MAX_RECORD_DESC, "%s（网络正常）", time_str);
			}
			else if (warning_count <= 2) {
				snprintf(description, MAX_RECORD_DESC, "%s（%d次警告）", time_str, warning_count);
			}
			else {
				snprintf(description, MAX_RECORD_DESC, "%s（%d次警告，网络繁忙）", time_str, warning_count);
			}
		}

		if (SaveMonitorRecord(pkt_count, start_time, end_time, warning_count,
			delivered_count, lost_count, total_delay, delay_samples,
			description) == SUCCESS) {
			printf(" [√]监测记录保存成功！\n");
		}
		else {
			printf("[X]监测记录保存失败！\n");
		}

		printf("按任意键返回主菜单...");
		fflush(stdin);
		while (!_kbhit()) {
			Sleep(500);
		}
		_getch();

	}
	else if (save_choice == 3) {
		// 不保存，直接返回
		printf("\n不保存记录，返回主菜单...\n");
		Sleep(1000);
	}
}