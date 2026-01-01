#include "common.h"
#include "traffic_struct.h"

// 小顶堆初始化（基础实现）
void InitMinHeap(MinHeap* hp) {
    hp->size = 0;
    memset(hp->data, 0, sizeof(hp->data)); // 清空堆数据
}