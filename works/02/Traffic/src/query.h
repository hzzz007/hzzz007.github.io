#ifndef QUERY_H
#define QUERY_H

#include "graph.h"

#define INF 0x3f3f3f3f

/* 最快到达：以"到达时刻"为比较键；可达返回 1，并打印行程 */
int query_fastest(const Graph *g, int start, int goal);

/* 最省钱：以票价为比较键，同票价取更早到达；可达返回 1，并打印行程 */
int query_cheapest(const Graph *g, int start, int goal);

/* 最少中转：以(中转次数, 到达时刻)为比较键，同车次连续行驶不算中转；可达返回 1 */
int query_least_transfers(const Graph *g, int start, int goal);

#endif
