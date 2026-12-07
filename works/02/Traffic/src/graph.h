#ifndef GRAPH_H
#define GRAPH_H

#include "city.h"
#include "trip.h"

/* 邻接表的边结点：一条可乘坐的路段 */
typedef struct EdgeNode {
    int  to;                   /* 终点城市下标 */
    char no[NO_LEN];           /* 车次号 / 航班号 */
    int  depart;               /* 出发时间（当天分钟数） */
    int  arrive;               /* 到达时间（小于 depart 表示次日） */
    int  price;                /* 票价 */
    struct EdgeNode *next;     /* 下一条出边 */
} EdgeNode;

/* 邻接表：每个城市一条出边链表 */
typedef struct {
    EdgeNode *first[MAX_CITY];
    int n;                     /* 顶点数 = 城市数 */
} Graph;

/* 用 trips[] 中指定交通工具的线路构建邻接表（先清空图） */
void graph_build(Graph *g, int mode);

/* 释放邻接表的全部结点 */
void graph_free(Graph *g);

/* 打印邻接表，用于检查建图结果 */
void graph_print(const Graph *g);

#endif
