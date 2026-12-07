#ifndef CITY_H
#define CITY_H

#define MAX_CITY 100
#define NAME_LEN 20

typedef struct {
    int  id;                 /* 编号，从 1 开始，等于下标 + 1 */
    char name[NAME_LEN];     /* 城市名 */
} City;

extern City cities[MAX_CITY];
extern int  city_count;

/* 打印全部城市 */
void city_print_all(void);

/* 添加城市：成功返回新城市下标，失败返回 -1（空名/重名/已满） */
int city_add(const char *name);

/* 删除城市：成功返回 1，编号越界返回 0 */
int city_remove(int id);

/* 按名字查找，返回下标，找不到返回 -1 */
int city_find_by_name(const char *name);

#endif
