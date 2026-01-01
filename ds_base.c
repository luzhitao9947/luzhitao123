#include "common.h"
#include "traffic_struct.h"

// ===== 循环队列 所有核心函数实现（全部写全，无缺失） =====
// 队列初始化 (main里调用的核心函数，之前缺失的根源)
void InitQueue(PacketQueue* q) {
	q->front = 0;
	q->rear = 0;
	q->size = 0;
	memset(q->data, 0, sizeof(q->data));
}
// 判断队列是否为空
int IsQueueEmpty(PacketQueue* q) {
	return q->size == 0 ? TRUE : FALSE;
}
// 判断队列是否已满
int IsQueueFull(PacketQueue* q) {
	return q->size == MAX_QUEUE_SIZE ? TRUE : FALSE;
}
// 数据包入队（核心功能）
int EnQueue(PacketQueue* q, NetPacket pkt) {
	if (IsQueueFull(q)) {
		return FAIL;
	}
	q->data[q->rear] = pkt;
	q->rear = (q->rear + 1) % MAX_QUEUE_SIZE;
	q->size++;
	return SUCCESS;
}
// 数据包出队（核心功能）
int DeQueue(PacketQueue* q, NetPacket* pkt) {
	if (IsQueueEmpty(q)) {
		return FAIL;
	}
	*pkt = q->data[q->front];
	q->front = (q->front + 1) % MAX_QUEUE_SIZE;
	q->size--;
	return SUCCESS;
}