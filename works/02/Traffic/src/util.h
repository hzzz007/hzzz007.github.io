#ifndef UTIL_H
#define UTIL_H

/* 读取一行文本（用 fgets 实现，自动去掉末尾换行符） */
void read_line(char *buf, int size);

/* 打印提示并读取一个整数，输入非法时会一直重问 */
int read_int(const char *prompt);

/* 解析 "HH:MM"（也接受 "H:MM"），成功返回 1，并写入 0~1439 的分钟数 */
int parse_time(const char *text, int *minutes);

/* 把分钟数格式化成 "HH:MM"；超过一天显示成 "次日 HH:MM" */
void format_time(int minutes, char *buf, int size);

#endif
