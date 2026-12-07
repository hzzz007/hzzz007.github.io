#include "fileio.h"
#include "city.h"
#include "trip.h"
#include "util.h"

#include <stdio.h>
#include <string.h>

/* 从文件读一行，并去掉行尾的 \r\n；读到文件结尾返回 0 */
static int read_line_file(FILE *fp, char *buf, int size)
{
    size_t len;

    if (fgets(buf, size, fp) == NULL) {
        return 0;
    }

    len = strlen(buf);
    while (len > 0 && (buf[len - 1] == '\n' || buf[len - 1] == '\r')) {
        buf[--len] = '\0';
    }
    return 1;
}

/* 空行和 # 开头的注释行都跳过 */
static int line_is_skip(const char *line)
{
    return line[0] == '\0' || line[0] == '#';
}

/* 加载城市：成功返回 1；文件不存在返回 0，bad 累计格式错误行数 */
static int load_cities(int *bad)
{
    FILE *fp = fopen(CITY_FILE, "r");
    char line[128];
    char name[NAME_LEN];
    int idx;

    if (fp == NULL) {
        printf("未找到 %s，本次从空数据开始。\n", CITY_FILE);
        return 0;
    }

    while (read_line_file(fp, line, sizeof(line))) {
        if (line_is_skip(line)) {
            continue;
        }
        /* 每行格式：编号 名称，编号只用于人工阅读，加载时按出现顺序重新编号 */
        if (sscanf(line, "%d %19s", &idx, name) != 2) {
            (*bad)++;
            continue;
        }
        if (city_add(name) < 0) {
            (*bad)++;
        }
    }

    fclose(fp);
    return 1;
}

/* 加载某类线路：文件不存在返回 0，bad 累计格式错误行数 */
static int load_trips(const char *path, int mode, int *bad)
{
    FILE *fp = fopen(path, "r");
    char line[256];
    char no[NO_LEN];
    char dep_text[8];
    char arr_text[8];
    int from, to, depart, arrive, price;

    if (fp == NULL) {
        printf("未找到 %s，跳过。\n", path);
        return 0;
    }

    while (read_line_file(fp, line, sizeof(line))) {
        if (line_is_skip(line)) {
            continue;
        }
        /* 每行格式：编号 起点 终点 出发 到达 票价（城市编号从 1 开始） */
        if (sscanf(line, "%11s %d %d %7s %7s %d",
                   no, &from, &to, dep_text, arr_text, &price) != 6) {
            (*bad)++;
            continue;
        }
        if (!parse_time(dep_text, &depart) || !parse_time(arr_text, &arrive)) {
            (*bad)++;
            continue;
        }
        if (from < 1 || from > city_count || to < 1 || to > city_count) {
            (*bad)++;
            continue;
        }
        if (trip_add(from - 1, to - 1, no, mode, depart, arrive, price) < 0) {
            (*bad)++;
        }
    }

    fclose(fp);
    return 1;
}

/* 从三个文件加载全部数据：先清空内存，再读城市和两类线路；城市文件缺失返回 0 */
int data_load(void)
{
    int bad = 0;
    int before;

    city_count = 0;
    trip_count = 0;

    if (!load_cities(&bad)) {
        return 0;
    }
    printf("已加载城市 %d 个。\n", city_count);

    before = trip_count;
    load_trips(TRAIN_FILE, MODE_TRAIN, &bad);
    printf("已加载火车路段 %d 条。\n", trip_count - before);

    before = trip_count;
    load_trips(FLIGHT_FILE, MODE_PLANE, &bad);
    printf("已加载航班 %d 条。\n", trip_count - before);

    if (bad > 0) {
        printf("另有 %d 行格式错误或数据非法，已跳过。\n", bad);
    }
    return 1;
}

/* 保存某一类线路：成功返回 1 */
static int save_trips(const char *path, int mode)
{
    FILE *fp = fopen(path, "w");
    int i;

    if (fp == NULL) {
        printf("无法写入 %s。\n", path);
        return 0;
    }

    if (mode == MODE_TRAIN) {
        fprintf(fp, "# 车次 起点 终点 出发 到达 票价\n");
    } else {
        fprintf(fp, "# 航班 起点 终点 出发 到达 票价\n");
    }

    for (i = 0; i < trip_count; i++) {
        char dep[8];
        char arr[8];

        if (trips[i].mode != mode) {
            continue;
        }
        format_time(trips[i].depart, dep, sizeof(dep));
        format_time(trips[i].arrive, arr, sizeof(arr));
        fprintf(fp, "%s %d %d %s %s %d\n",
                trips[i].no, trips[i].from + 1, trips[i].to + 1,
                dep, arr, trips[i].price);
    }

    fclose(fp);
    return 1;
}

/* 把当前城市和线路写回三个文件（覆盖原内容），全部成功返回 1 */
int data_save(void)
{
    FILE *fp = fopen(CITY_FILE, "w");
    int i;
    int ok;

    if (fp == NULL) {
        printf("无法写入 %s。\n", CITY_FILE);
        return 0;
    }
    fprintf(fp, "# 城市编号 名称\n");
    for (i = 0; i < city_count; i++) {
        fprintf(fp, "%d %s\n", i + 1, cities[i].name);
    }
    fclose(fp);

    ok = save_trips(TRAIN_FILE, MODE_TRAIN);
    if (!save_trips(FLIGHT_FILE, MODE_PLANE)) {
        ok = 0;
    }

    if (ok) {
        printf("已保存：城市 %d 个，线路 %d 条。\n", city_count, trip_count);
    }
    return ok;
}
