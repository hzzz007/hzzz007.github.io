#include "graph.h"
#include "util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 用 trips[] 中指定交通工具的线路构建邻接表：先清空顶点数组，再用头插法逐条加边 */
void graph_build(Graph *g, int mode)
{
    int i;

    g->n = city_count;
    for (i = 0; i < MAX_CITY; i++) {
        g->first[i] = NULL;
    }

    for (i = 0; i < trip_count; i++) {
        EdgeNode *e;

        if (trips[i].mode != mode) {
            continue;
        }

        e = (EdgeNode *)malloc(sizeof(EdgeNode));
        if (e == NULL) {
            printf("内存不足，邻接表未建完。\n");
            return;
        }

        e->to = trips[i].to;
        strncpy(e->no, trips[i].no, NO_LEN - 1);
        e->no[NO_LEN - 1] = '\0';
        e->depart = trips[i].depart;
        e->arrive = trips[i].arrive;
        e->price = trips[i].price;

        /* 头插法：新边放在链表最前面，顺序不影响算法结果 */
        e->next = g->first[trips[i].from];
        g->first[trips[i].from] = e;
    }
}

/* 释放邻接表的全部边结点，并把顶点数组与顶点数清零 */
void graph_free(Graph *g)
{
    int i;

    for (i = 0; i < MAX_CITY; i++) {
        EdgeNode *e = g->first[i];

        while (e != NULL) {
            EdgeNode *next = e->next;
            free(e);
            e = next;
        }
        g->first[i] = NULL;
    }
    g->n = 0;
}

/* 按城市逐个打印出边（终点、编号、出发/到达时间、票价），用于检查建图结果 */
void graph_print(const Graph *g)
{
    int i;

    for (i = 0; i < g->n; i++) {
        EdgeNode *e = g->first[i];

        printf("%s", cities[i].name);
        if (e == NULL) {
            printf("（无出边）\n");
            continue;
        }

        for (; e != NULL; e = e->next) {
            char dep[32];
            char arr[32];
            int arrive = e->arrive;

            if (arrive < e->depart) {
                arrive += 1440;      /* 跨天到达 */
            }
            format_time(e->depart, dep, sizeof(dep));
            format_time(arrive, arr, sizeof(arr));

            printf("  → %s %s %s~%s ￥%d",
                   cities[e->to].name, e->no, dep, arr, e->price);
        }
        printf("\n");
    }
}
