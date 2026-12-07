#ifndef TRIP_H
#define TRIP_H

#include "city.h"

#define MAX_TRIP 1000
#define NO_LEN   12

#define MODE_TRAIN 0
#define MODE_PLANE 1

/* 一条"路段"：列车的一段，或一个直飞航班 */
typedef struct {
    int  from;                 /* 起点城市下标 */
    int  to;                   /* 终点城市下标 */
    char no[NO_LEN];           /* 车次号 / 航班号 */
    int  mode;                 /* MODE_TRAIN 或 MODE_PLANE */
    int  depart;               /* 出发时间：当天分钟数 0~1439 */
    int  arrive;               /* 到达时间：小于 depart 表示次日到达 */
    int  price;                /* 票价（元） */
} Trip;

extern Trip trips[MAX_TRIP];
extern int  trip_count;

/* 添加一条线路：成功返回下标，失败返回 -1 */
int trip_add(int from, int to, const char *no, int mode,
             int depart, int arrive, int price);

/* 删除某条线路（按下标）：成功返回 1 */
int trip_remove_at(int index);

/* 删除整趟车/航班（同一编号的所有路段），返回删除条数 */
int trip_remove_by_no(const char *no);

/* 删除与某城市相关的全部线路，返回删除条数 */
int trip_remove_city(int city_idx);

/* 城市数组前移后，修正线路里的城市下标 */
void trip_shift_city(int removed_idx);

/* 打印某类线路（MODE_TRAIN / MODE_PLANE） */
void trip_print_all(int mode);

/* 打印与某城市相关（出发或到达）的线路 */
void trip_print_by_city(int city_idx, int mode);

/* 交通工具名称 */
const char *mode_name(int mode);

#endif
