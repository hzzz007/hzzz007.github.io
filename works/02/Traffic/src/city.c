#include "city.h"

#include <stdio.h>
#include <string.h>

City cities[MAX_CITY];
int  city_count = 0;

/* 按城市名查找：找到返回数组下标，找不到返回 -1 */
int city_find_by_name(const char *name)
{
    int i;

    for (i = 0; i < city_count; i++) {
        if (strcmp(cities[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

/* 添加城市：成功返回新城市下标；名称为空、重名或数量已满返回 -1 */
int city_add(const char *name)
{
    if (name == NULL || name[0] == '\0') {
        return -1;
    }
    if (city_count >= MAX_CITY) {
        return -1;
    }
    if (city_find_by_name(name) >= 0) {
        return -1;                      /* 不允许重名 */
    }

    strncpy(cities[city_count].name, name, NAME_LEN - 1);
    cities[city_count].name[NAME_LEN - 1] = '\0';
    cities[city_count].id = city_count + 1;
    city_count++;

    return city_count - 1;
}

/* 按编号删除城市：后续城市前移并重排编号，成功返回 1，编号越界返回 0 */
int city_remove(int id)
{
    int i, k;

    if (id < 1 || id > city_count) {
        return 0;
    }

    i = id - 1;

    /* 后面的城市整体前移一位，保证数组仍然连续 */
    for (k = i; k < city_count - 1; k++) {
        cities[k] = cities[k + 1];
    }
    city_count--;

    /* 编号按新顺序重排 */
    for (k = 0; k < city_count; k++) {
        cities[k].id = k + 1;
    }

    return 1;
}

/* 打印全部城市（编号 + 名称），没有城市时给出提示 */
void city_print_all(void)
{
    int i;

    if (city_count == 0) {
        printf("（暂无城市，请先添加）\n");
        return;
    }

    printf("------ 城市列表 ------\n");
    for (i = 0; i < city_count; i++) {
        printf("%d. %s\n", cities[i].id, cities[i].name);
    }
}
