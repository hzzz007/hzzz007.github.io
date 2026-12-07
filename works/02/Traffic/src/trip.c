#include "trip.h"
#include "util.h"

#include <stdio.h>
#include <string.h>

Trip trips[MAX_TRIP];
int  trip_count = 0;

/* 返回交通工具的中文名：0 -> "火车"，1 -> "飞机" */
const char *mode_name(int mode)
{
    return (mode == MODE_PLANE) ? "飞机" : "火车";
}

/* 把一条线路的到达时间转成字符串：若早于出发时间，说明跨天，按"次日"格式显示 */
static void format_arrive(const Trip *t, char *buf, int size)
{
    int arrive = t->arrive;

    if (arrive < t->depart) {
        arrive += 1440;
    }
    format_time(arrive, buf, size);
}

/* 添加一条线路（火车路段或航班）：成功返回新下标；参数非法、重复或已满返回 -1 */
int trip_add(int from, int to, const char *no, int mode,
             int depart, int arrive, int price)
{
    int i;

    if (from < 0 || from >= city_count || to < 0 || to >= city_count) {
        return -1;
    }
    if (from == to) {
        return -1;
    }
    if (no == NULL || no[0] == '\0' || strlen(no) >= NO_LEN) {
        return -1;
    }
    if (mode != MODE_TRAIN && mode != MODE_PLANE) {
        return -1;
    }
    if (depart < 0 || depart > 1439 || arrive < 0 || arrive > 1439) {
        return -1;
    }
    if (price < 0 || depart == arrive) {
        return -1;
    }
    if (trip_count >= MAX_TRIP) {
        return -1;
    }

    /* 同一车次、同一路段的重复录入不算新数据 */
    for (i = 0; i < trip_count; i++) {
        if (trips[i].mode == mode &&
            strcmp(trips[i].no, no) == 0 &&
            trips[i].from == from &&
            trips[i].to == to) {
            return -1;
        }
    }

    trips[trip_count].from = from;
    trips[trip_count].to = to;
    strncpy(trips[trip_count].no, no, NO_LEN - 1);
    trips[trip_count].no[NO_LEN - 1] = '\0';
    trips[trip_count].mode = mode;
    trips[trip_count].depart = depart;
    trips[trip_count].arrive = arrive;
    trips[trip_count].price = price;

    trip_count++;
    return trip_count - 1;
}

/* 按下标删除一条线路：后面的元素前移，成功返回 1，下标越界返回 0 */
int trip_remove_at(int index)
{
    int k;

    if (index < 0 || index >= trip_count) {
        return 0;
    }

    for (k = index; k < trip_count - 1; k++) {
        trips[k] = trips[k + 1];
    }
    trip_count--;

    return 1;
}

/* 按车次/航班号删除整趟线路（所有路段），返回实际删除的条数 */
int trip_remove_by_no(const char *no)
{
    int i = 0;
    int removed = 0;

    while (i < trip_count) {
        if (strcmp(trips[i].no, no) == 0) {
            trip_remove_at(i);
            removed++;
        } else {
            i++;
        }
    }

    return removed;
}

/* 删除与某城市相关（起点或终点）的全部线路，返回实际删除的条数 */
int trip_remove_city(int city_idx)
{
    int i = 0;
    int removed = 0;

    while (i < trip_count) {
        if (trips[i].from == city_idx || trips[i].to == city_idx) {
            trip_remove_at(i);
            removed++;
        } else {
            i++;
        }
    }

    return removed;
}

/* 城市数组前移后，把所有线路里大于被删下标的城市下标各减 1，保证指向正确 */
void trip_shift_city(int removed_idx)
{
    int i;

    for (i = 0; i < trip_count; i++) {
        if (trips[i].from > removed_idx) {
            trips[i].from--;
        }
        if (trips[i].to > removed_idx) {
            trips[i].to--;
        }
    }
}

/* 打印指定交通工具（火车或飞机）的全部线路，无数据时给出提示 */
void trip_print_all(int mode)
{
    int i;
    int found = 0;
    char dep[32];
    char arr[32];

    printf("\n------ %s时刻表 ------\n", mode_name(mode));

    for (i = 0; i < trip_count; i++) {
        Trip *t = &trips[i];

        if (t->mode != mode) {
            continue;
        }

        format_time(t->depart, dep, sizeof(dep));
        format_arrive(t, arr, sizeof(arr));

        printf("[%d] %s  %s -> %s  %s -> %s  ￥%d\n",
               i + 1, t->no,
               cities[t->from].name, cities[t->to].name,
               dep, arr, t->price);
        found = 1;
    }

    if (!found) {
        printf("（暂无数据）\n");
    }
}

/* 打印与某城市相关（出发或到达）的指定交通工具线路，无数据时给出提示 */
void trip_print_by_city(int city_idx, int mode)
{
    int i;
    int found = 0;
    char dep[32];
    char arr[32];

    if (city_idx < 0 || city_idx >= city_count) {
        return;
    }

    printf("\n------ %s 相关%s线路 ------\n",
           cities[city_idx].name, mode_name(mode));

    for (i = 0; i < trip_count; i++) {
        Trip *t = &trips[i];

        if (t->mode != mode) {
            continue;
        }
        if (t->from != city_idx && t->to != city_idx) {
            continue;
        }

        format_time(t->depart, dep, sizeof(dep));
        format_arrive(t, arr, sizeof(arr));

        printf("[%d] %s  %s -> %s  %s -> %s  ￥%d\n",
               i + 1, t->no,
               cities[t->from].name, cities[t->to].name,
               dep, arr, t->price);
        found = 1;
    }

    if (!found) {
        printf("（暂无数据）\n");
    }
}
