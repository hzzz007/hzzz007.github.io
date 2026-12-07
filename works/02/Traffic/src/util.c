#include "util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 输入已结束（重定向的文件读完，或键盘按 Ctrl+Z）：用于避免读整数时死循环 */
static int input_eof = 0;

/* 从键盘读取一整行文字：最多 size-1 个字符，自动去掉末尾回车；输入过长时丢弃多余字符 */
void read_line(char *buf, int size)
{
    size_t len;  /*从键盘读入一整行文字，去掉末尾的回车，安全地放进你给的缓冲区*/

    if (fgets(buf, size, stdin) == NULL) {
        input_eof = 1;
        buf[0] = '\0';
        return;
    }

    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        /* 正常情况：把换行符换成字符串结束符 */
        buf[len - 1] = '\0';
    } else {
        /* 输入太长，缓冲区装不下剩下的字符，要把它们丢掉 */
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {
            /* 空循环：只是把多余字符吃掉 */
        }
    }
}

/* 打印提示并读取一个整数：输入非法时一直重问，返回用户输入的合法整数 */
int read_int(const char *prompt)
{
    char buf[64];
    char *end;
    long value;

    for (;;) {
        printf("%s", prompt);
        read_line(buf, sizeof(buf));

        if (input_eof) {
            printf("\n");
            return 0;          /* 输入已结束，按"退出/返回"处理 */
        }

        value = strtol(buf, &end, 10);
        if (end != buf && *end == '\0') {
            return (int)value;
        }
        printf("输入无效，请输入一个整数。\n");
    }
}

/* 把 "HH:MM" 解析成当天的分钟数（0~1439）：成功返回 1，格式或范围非法返回 0 */
int parse_time(const char *text, int *minutes)
{
    int hour = 0;
    int minute = 0;
    char tail = 0;

    /* 格式串里的空格用于跳过末尾空白，%c 用来检查是否还有多余字符 */
    if (sscanf(text, "%d:%d %c", &hour, &minute, &tail) != 2) {
        return 0;
    }
    if (hour < 0 || hour > 23 || minute < 0 || minute > 59) {
        return 0;
    }

    *minutes = hour * 60 + minute;
    return 1;
}

/* 把分钟数格式化成 "HH:MM"：超过一天时显示 "次日 HH:MM" 或 "%d天后 HH:MM" */
void format_time(int minutes, char *buf, int size)
{
    int day = minutes / 1440;
    int rest = minutes % 1440;

    if (day == 0) {
        snprintf(buf, (size_t)size, "%02d:%02d", rest / 60, rest % 60);
    } else if (day == 1) {
        snprintf(buf, (size_t)size, "次日 %02d:%02d", rest / 60, rest % 60);
    } else {
        snprintf(buf, (size_t)size, "%d天后 %02d:%02d",
                 day, rest / 60, rest % 60);
    }
}
