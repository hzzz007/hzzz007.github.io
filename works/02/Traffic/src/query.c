#include "query.h"
#include "util.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* 若班次出发时间早于"已就绪时刻"，就顺延到之后最近的一班（可能跨多天） */
static int next_depart(int depart, int ready)
{
    while (depart < ready) {
        depart += 1440;
    }
    return depart;
}

/* 单段运行时长：到达时间小于出发时间表示次日到达 */
static int duration(int depart, int arrive)
{
    return (arrive >= depart) ? (arrive - depart)
                              : (arrive + 1440 - depart);
}

/* 按"城市序列 + 边序列"打印行程：cityPath 有 len+1 个城市，edgePath 有 len 条边 */
static void print_route(int start, int goal,
                        const int *cityPath, EdgeNode *const *edgePath, int len)
{
    int j;
    int start_time;
    int cur_time;
    int wait_sum = 0;
    int ride_sum = 0;
    int price_sum = 0;

    /* 总耗时从首段出发算起，首段之前不计等待 */
    start_time = edgePath[0]->depart;
    cur_time = start_time;

    printf("\n---------- 行程方案 ----------\n");
    printf("%s → %s\n", cities[start].name, cities[goal].name);
    {
        char text[32];
        format_time(start_time, text, sizeof(text));
        printf("首段出发：%s\n\n", text);
    }

    for (j = 0; j < len; j++) {
        EdgeNode *e = edgePath[j];
        int from = cityPath[j];
        int to = cityPath[j + 1];
        int depart = next_depart(e->depart, cur_time);
        int dur = duration(e->depart, e->arrive);
        int arrive = depart + dur;
        char dep_text[32];
        char arr_text[32];

        format_time(depart, dep_text, sizeof(dep_text));
        format_time(arrive, arr_text, sizeof(arr_text));

        printf("第 %d 段：%s  %s → %s  %s → %s  ￥%d\n",
               j + 1, e->no,
               cities[from].name, cities[to].name,
               dep_text, arr_text, e->price);

        wait_sum += depart - cur_time;
        ride_sum += dur;
        price_sum += e->price;
        cur_time = arrive;
    }

    printf("\n总耗时：%d 小时 %d 分（含中转等待）\n",
           (cur_time - start_time) / 60, (cur_time - start_time) % 60);
    printf("其中：乘车/飞行 %d 小时 %d 分，等待 %d 小时 %d 分\n",
           ride_sum / 60, ride_sum % 60, wait_sum / 60, wait_sum % 60);
    printf("总票价：￥%d\n", price_sum);
}

/* 用前驱数组从终点回溯出正序路径，再交给 print_route 输出 */
static void print_route_by_prev(int start, int goal,
                                const int *prevCity, EdgeNode **prevEdge)
{
    int cityPath[MAX_CITY];
    EdgeNode *edgePath[MAX_CITY];
    int len = 0;
    int cur = goal;
    int j;

    while (cur != start) {
        len++;
        cur = prevCity[cur];
    }

    cityPath[len] = goal;
    cur = goal;
    for (j = len; j > 0; j--) {
        edgePath[j - 1] = prevEdge[cur];
        cur = prevCity[cur];
        cityPath[j - 1] = cur;
    }

    print_route(start, goal, cityPath, edgePath, len);
}

/* 最快到达：Dijkstra 以"到达时刻"为比较键，松弛时先等下一班再加运行时长；可达返回 1 */
int query_fastest(const Graph *g, int start, int goal)
{
    int dist[MAX_CITY];        /* 最早到达时刻 */
    int visited[MAX_CITY];
    int prevCity[MAX_CITY];
    EdgeNode *prevEdge[MAX_CITY];
    int i, step, u;

    for (i = 0; i < g->n; i++) {
        dist[i] = INF;
        visited[i] = 0;
        prevCity[i] = -1;
        prevEdge[i] = NULL;
    }
    dist[start] = 0;

    for (step = 0; step < g->n; step++) {
        EdgeNode *e;

        /* 选未访问且到达时刻最早的城市 */
        u = -1;
        for (i = 0; i < g->n; i++) {
            if (!visited[i] && dist[i] < INF) {
                if (u < 0 || dist[i] < dist[u]) {
                    u = i;
                }
            }
        }
        if (u < 0) {
            break;               /* 剩下的城市都不可达 */
        }
        visited[u] = 1;

        for (e = g->first[u]; e != NULL; e = e->next) {
            int depart = next_depart(e->depart, dist[u]);
            int arrive = depart + duration(e->depart, e->arrive);

            if (arrive < dist[e->to]) {
                dist[e->to] = arrive;
                prevCity[e->to] = u;
                prevEdge[e->to] = e;
            }
        }
    }

    if (dist[goal] >= INF) {
        return 0;
    }

    print_route_by_prev(start, goal, prevCity, prevEdge);
    return 1;
}

/* 最省钱：Dijkstra 以累计票价为比较键，同票价取到达更早的方案；可达返回 1 */
int query_cheapest(const Graph *g, int start, int goal)
{
    int cost[MAX_CITY];        /* 累计票价 */
    int arrTime[MAX_CITY];     /* 该费用下的到达时刻 */
    int visited[MAX_CITY];
    int prevCity[MAX_CITY];
    EdgeNode *prevEdge[MAX_CITY];
    int i, step, u;

    for (i = 0; i < g->n; i++) {
        cost[i] = INF;
        arrTime[i] = INF;
        visited[i] = 0;
        prevCity[i] = -1;
        prevEdge[i] = NULL;
    }
    cost[start] = 0;
    arrTime[start] = 0;

    for (step = 0; step < g->n; step++) {
        EdgeNode *e;

        /* 选未访问且票价最低的城市；票价相同取到达更早的 */
        u = -1;
        for (i = 0; i < g->n; i++) {
            if (visited[i] || cost[i] >= INF) {
                continue;
            }
            if (u < 0 || cost[i] < cost[u] ||
                (cost[i] == cost[u] && arrTime[i] < arrTime[u])) {
                u = i;
            }
        }
        if (u < 0) {
            break;
        }
        visited[u] = 1;

        for (e = g->first[u]; e != NULL; e = e->next) {
            int candCost = cost[u] + e->price;
            int depart = next_depart(e->depart, arrTime[u]);
            int candArr = depart + duration(e->depart, e->arrive);

            if (candCost < cost[e->to] ||
                (candCost == cost[e->to] && candArr < arrTime[e->to])) {
                cost[e->to] = candCost;
                arrTime[e->to] = candArr;
                prevCity[e->to] = u;
                prevEdge[e->to] = e;
            }
        }
    }

    if (cost[goal] >= INF) {
        return 0;
    }

    print_route_by_prev(start, goal, prevCity, prevEdge);
    return 1;
}

/* ---------------- 最少中转 ---------------- */

/* 状态编号 = 城市下标 * 线路数 + 线路下标。
   同一车次继续乘坐不计中转，换乘另一趟记 1 次；
   求解用"反复松弛"（Bellman-Ford 思路），不需要队列或优先队列 */

/* 收集图中所有不同的车次/航班号，返回个数（lines 指向边结点里的字符串） */
static int collect_lines(const Graph *g, const char **lines)
{
    int count = 0;
    int u, i;

    for (u = 0; u < g->n; u++) {
        EdgeNode *e;

        for (e = g->first[u]; e != NULL; e = e->next) {
            for (i = 0; i < count; i++) {
                if (strcmp(lines[i], e->no) == 0) {
                    break;
                }
            }
            if (i == count) {
                lines[count] = e->no;
                count++;
            }
        }
    }
    return count;
}

/* 返回某个车次/航班号对应的线路下标 */
static int line_index(const char **lines, int count, const char *no)
{
    int i;

    for (i = 0; i < count; i++) {
        if (strcmp(lines[i], no) == 0) {
            return i;
        }
    }
    return -1;
}

/* 最少中转：状态 = (当前城市, 当前乘坐的车次/航班号)。
   换乘另一趟车记 1 次中转，继续乘坐同一趟车不计中转。

   求解方法：反复松弛（Bellman-Ford 思路）——
   把"当前城市 + 当前车次"看成一个状态，反复扫描所有状态的出边；
   只要某条边能让目标状态变得更优（中转更少，或中转相同但到达更早）就更新，
   直到一整轮扫描都没有任何更新为止，此时所有状态都达到最优。

   中转次数相同时取到达更早的方案。可达返回 1，并打印行程 */
int query_least_transfers(const Graph *g, int start, int goal)
{
    const char *lines[MAX_TRIP];  /* 图中出现过的不同车次号，由 collect_lines 填入 */
    int lineCount;                /* 不同车次号的个数，也是状态编码的"进制" */
    int total;                    /* 状态总数 = 城市数 × 车次数 */
    int *distT = NULL;            /* 每个状态的最少中转次数，初值 INF */
    int *distA = NULL;            /* 在该中转次数下的最早到达时刻（单位：分钟） */
    int *prevState = NULL;        /* 前驱状态编号，-1 表示该状态由起点直接上车得来 */
    EdgeNode **prevEdge = NULL;   /* 到达该状态所乘的那条边，用于打印和计算耗时 */
    int *cityPath = NULL;         /* 结果路径的城市序列（len+1 个） */
    EdgeNode **edgePath = NULL;   /* 结果路径的边序列（len 条） */
    int bestState = -1;           /* 终点城市中选中的状态编号，-1 表示不可达 */
    int len = 0;                  /* 结果路径的段数 */
    int i, u, line, state, j;     /* i/j：循环下标；u：城市；line：车次；state：状态编号 */
    int s;                        /* 当前正在扫描的状态编号 */
    int changed;                  /* 本轮扫描是否发生过更新；0 表示已经收敛 */
    EdgeNode *e;                  /* 邻接表遍历游标 */

    /* ---- 第 1 步：收集所有不同的车次号，建立"字符串编号 → 整数下标"的映射 ---- */
    lineCount = collect_lines(g, lines);
    if (lineCount == 0) {
        return 0;                 /* 图中没有任何线路，终点必然不可达 */
    }

    /* ---- 第 2 步：状态总数。状态编号 = 城市下标 × lineCount + 车次下标 ---- */
    total = g->n * lineCount;

    /* ---- 第 3 步：申请各个状态数组（长度依赖运行期数据，只能堆分配） ---- */
    distT = (int *)malloc(sizeof(int) * (size_t)total);
    distA = (int *)malloc(sizeof(int) * (size_t)total);
    prevState = (int *)malloc(sizeof(int) * (size_t)total);
    prevEdge = (EdgeNode **)malloc(sizeof(EdgeNode *) * (size_t)total);
    cityPath = (int *)malloc(sizeof(int) * (size_t)(total + 1));
    edgePath = (EdgeNode **)malloc(sizeof(EdgeNode *) * (size_t)total);

    /* 任意一个申请失败都统一走同一条清理路径（free(NULL) 是安全的空操作） */
    if (distT == NULL || distA == NULL || prevState == NULL ||
        prevEdge == NULL || cityPath == NULL || edgePath == NULL) {
        printf("内存不足，无法完成查询。\n");
        free(distT);
        free(distA);
        free(prevState);
        free(prevEdge);
        free(cityPath);
        free(edgePath);
        return 0;
    }

    /* ---- 第 4 步：所有状态先标记为"不可达" ---- */
    for (i = 0; i < total; i++) {
        distT[i] = INF;
        distA[i] = INF;
        prevState[i] = -1;
        prevEdge[i] = NULL;
    }

    /* ---- 第 5 步：首段初始化。从起点直接坐上的每趟车都算"已经上了车"，
               但第一次上车不算中转，所以中转次数记为 0 ---- */
    for (e = g->first[start]; e != NULL; e = e->next) {
        int li = line_index(lines, lineCount, e->no);   /* 这趟车对应哪个车次下标 */
        int arrive = next_depart(e->depart, 0)          /* 从第 0 分钟开始等它发车 */
                   + duration(e->depart, e->arrive);    /* 再加上路上运行时长 */
        int ns = e->to * lineCount + li;                /* 到达后所处的状态 */

        /* 同一个状态可能被多趟首班车命中，只保留"中转 0 次且到达最早"的那个 */
        if (distT[ns] > 0 || arrive < distA[ns]) {
            distT[ns] = 0;
            distA[ns] = arrive;
            prevState[ns] = -1;      /* -1 表示这是路径开头，回溯时到此结束 */
            prevEdge[ns] = e;
        }
    }

    /* ---- 第 6 步：核心——反复松弛，直到一整轮扫描都没有任何更新 ----
       每一轮把"所有已到达状态"的"所有出边"都尝试改进一次。
       每更新一次，就把该状态的最优值压得更低；中转次数和时间都有下界，
       所以不可能无限更新，最终一定收敛。 */
    do {
        changed = 0;                 /* 先假设本轮没有改动 */

        for (s = 0; s < total; s++) {
            /* 还没到达过的状态，无法用来改进别人，直接跳过 */
            if (distT[s] >= INF) {
                continue;
            }

            /* 把压缩的状态编号拆回 (城市, 车次) */
            u = s / lineCount;
            line = s % lineCount;

            /* 尝试乘坐从城市 u 出发的每一条边 */
            for (e = g->first[u]; e != NULL; e = e->next) {
                int nl = line_index(lines, lineCount, e->no);  /* 这条边属于哪趟车 */
                int nt = distT[s] + (nl != line ? 1 : 0);      /* 换了车次才 +1 次中转 */
                int na = next_depart(e->depart, distA[s])      /* 等到下一班可乘的车 */
                       + duration(e->depart, e->arrive);        /* 加上本段运行时长 */
                int ns = e->to * lineCount + nl;               /* 到达后所处的新状态 */

                /* 只有更优才更新：中转更少，或中转相同但到得更早 */
                if (nt < distT[ns] || (nt == distT[ns] && na < distA[ns])) {
                    distT[ns] = nt;
                    distA[ns] = na;
                    prevState[ns] = s;   /* 记住从哪里来，供最后回溯路径 */
                    prevEdge[ns] = e;
                    changed = 1;         /* 本轮有改进，还需要再扫一轮 */
                }
            }
        }
    } while (changed);

    /* ---- 第 7 步：终点对应"坐不同车到达"的多个状态，
               挑中转最少、同中转取最早到达的那一个 ---- */
    for (i = 0; i < lineCount; i++) {
        state = goal * lineCount + i;
        if (distT[state] >= INF) {
            continue;                /* 这个状态不可达 */
        }
        if (bestState < 0 ||
            distT[state] < distT[bestState] ||
            (distT[state] == distT[bestState] &&
             distA[state] < distA[bestState])) {
            bestState = state;
        }
    }

    /* 所有终点状态都不可达：清理后返回失败 */
    if (bestState < 0) {
        free(distT);
        free(distA);
        free(prevState);
        free(prevEdge);
        free(cityPath);
        free(edgePath);
        return 0;
    }

    /* ---- 第 8 步：沿 prevState 从终点往前数一遍，数出段数 len ---- */
    for (state = bestState; state >= 0; state = prevState[state]) {
        len++;
    }

    /* ---- 第 9 步：再走一遍，把边从后往前填，得到正序的边序列 ---- */
    state = bestState;
    for (j = len - 1; j >= 0; j--) {
        edgePath[j] = prevEdge[state];
        state = prevState[state];
    }

    /* ---- 第 10 步：由边序列推出城市序列：起点 + 每条边的终点 ---- */
    cityPath[0] = start;
    for (j = 0; j < len; j++) {
        cityPath[j + 1] = edgePath[j]->to;
    }

    /* ---- 第 11 步：打印行程 ---- */
    print_route(start, goal, cityPath, edgePath, len);

    /* 相邻两段的编号不同，才算一次中转 */
    {
        int trans = 0;

        for (j = 1; j < len; j++) {
            if (strcmp(edgePath[j]->no, edgePath[j - 1]->no) != 0) {
                trans++;
            }
        }
        printf("中转次数：%d 次（共 %d 段）\n", trans, len);
    }

    /* ---- 第 12 步：释放全部临时数组 ---- */
    free(distT);
    free(distA);
    free(prevState);
    free(prevEdge);
    free(cityPath);
    free(edgePath);
    return 1;
}
