// [file name]: utils.c
#include "common.h"
#include <conio.h>  // 用于 _kbhit 和 _getch

// 清除输入缓冲区
void ClearInputBuffer() {
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

// 等待用户按键
void WaitForKeyPress() {
    printf("\n按任意键继续...");
    fflush(stdout);

    // 清除之前的输入
    fflush(stdin);

#ifdef _WIN32
    // Windows平台使用 _kbhit 和 _getch
    while (!_kbhit()) {
        Sleep(100);
    }
    _getch();
#else
    // 非Windows平台使用标准C函数
    getchar();
#endif
}

// 安全的整数输入函数
int GetIntInput(int min, int max, const char* prompt) {
    int value;
    char input[100];

    while (1) {
        if (prompt) printf("%s", prompt);

        if (fgets(input, sizeof(input), stdin)) {
            // 尝试转换为整数
            char* endptr;
            value = strtol(input, &endptr, 10);

            // 检查转换是否成功
            if (endptr == input || *endptr != '\n') {
                printf("输入无效！请输入一个整数。\n");
                continue;
            }

            // 检查范围
            if (value < min || value > max) {
                printf("输入超出范围！请输入 %d 到 %d 之间的整数。\n", min, max);
                continue;
            }

            return value;
        }
    }
}