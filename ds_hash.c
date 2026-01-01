#include "common.h"
#include "traffic_struct.h"

// 哈希表初始化（基础实现）
void InitHashTable(IpHashTable* ht) {
    // 把哈希表的每个桶初始化为空指针
    for (int i = 0; i < HASH_TABLE_SIZE; i++) {
        ht->table[i] = NULL;
    }
}