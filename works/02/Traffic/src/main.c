#include <stdio.h>
#include <stdlib.h>

#include "util.h"
#include "city.h"
#include "trip.h"
#include "fileio.h"
#include "graph.h"
#include "query.h"

/* 提示输入城市名并查找：成功返回城市下标，不存在时提示并返回 -1 */
static int ask_city(const char *prompt)
{
    char name[NAME_LEN];
    int idx;

    printf("%s", prompt);
    read_line(name, sizeof(name));

    idx = city_find_by_name(name);
    if (idx < 0) {
        printf("城市「%s」不存在，请先到「城市管理」里添加。\n", name);
    }
    return idx;
}

/* 提示输入 HH:MM 时间：成功返回 1；直接回车表示取消，返回 0 */
static int ask_time(const char *prompt, int *minutes)
{
    char text[16];

    for (;;) {
        printf("%s（HH:MM，直接回车取消）：", prompt);
        read_line(text, sizeof(text));

        if (text[0] == '\0') {
            return 0;
        }
        if (parse_time(text, minutes)) {
            return 1;
        }
        printf("时间格式不对，示例：08:30\n");
    }
}

/* 添加一条火车路段或航班：依次询问编号、起终点、出发/到达时间和票价 */
static void menu_trip_add(int mode)
{
    char no[NO_LEN];
    int from, to, depart, arrive, price;

    printf("\n--- 添加%s线路 ---\n", mode_name(mode));

    printf("请输入%s号：", (mode == MODE_PLANE) ? "航班" : "车次");
    read_line(no, sizeof(no));
    if (no[0] == '\0') {
        printf("已取消。\n");
        return;
    }

    from = ask_city("起点城市：");
    if (from < 0) {
        return;
    }
    to = ask_city("终点城市：");
    if (to < 0) {
        return;
    }

    if (!ask_time("出发时间", &depart)) {
        return;
    }
    if (!ask_time("到达时间", &arrive)) {
        return;
    }

    price = read_int("票价（元）：");
    if (price < 0) {
        printf("票价不能为负数。\n");
        return;
    }

    if (trip_add(from, to, no, mode, depart, arrive, price) >= 0) {
        printf("添加成功。若该%s还有后续路段，请再次添加并输入同一编号。\n",
               (mode == MODE_PLANE) ? "航班" : "车次");
    } else {
        printf("添加失败：起终点相同、编号为空或重复、时间非法、数据已满。\n");
    }
}

/* 时刻表管理子菜单：查看、添加、删除线路，按城市查询 */
static void menu_trip(void)
{
    int choice;

    do {
        printf("\n========== 时刻表管理 ==========\n");
        printf("1. 查看火车时刻表\n");
        printf("2. 查看航班表\n");
        printf("3. 添加火车路段\n");
        printf("4. 添加航班\n");
        printf("5. 删除车次/航班\n");
        printf("6. 查询某城市相关线路\n");
        printf("7. 打印邻接表（调试）\n");
        printf("0. 返回主菜单\n");

        choice = read_int("请选择：");

        switch (choice) {
        case 1:
            trip_print_all(MODE_TRAIN);
            break;

        case 2:
            trip_print_all(MODE_PLANE);
            break;

        case 3:
            menu_trip_add(MODE_TRAIN);
            break;

        case 4:
            menu_trip_add(MODE_PLANE);
            break;

        case 5: {
            char no[NO_LEN];
            int removed;

            printf("请输入要删除的车次/航班号（整趟删除）：");
            read_line(no, sizeof(no));
            if (no[0] == '\0') {
                printf("已取消。\n");
                break;
            }

            removed = trip_remove_by_no(no);
            if (removed > 0) {
                printf("已删除 %d 条路段。\n", removed);
            } else {
                printf("没有找到该车次/航班。\n");
            }
            break;
        }

        case 6: {
            int idx = ask_city("请输入城市名：");
            int mode;

            if (idx < 0) {
                break;
            }

            mode = read_int("查看哪类？0=火车 1=飞机：");
            if (mode != MODE_TRAIN && mode != MODE_PLANE) {
                printf("无效选项。\n");
                break;
            }
            trip_print_by_city(idx, mode);
            break;
        }

        case 7: {
            Graph g;
            int mode = read_int("查看哪类？0=火车 1=飞机：");

            if (mode != MODE_TRAIN && mode != MODE_PLANE) {
                printf("无效选项。\n");
                break;
            }
            graph_build(&g, mode);
            printf("\n------ %s邻接表 ------\n", mode_name(mode));
            graph_print(&g);
            graph_free(&g);
            break;
        }

        case 0:
            break;

        default:
            printf("无效选项，请输入 0~7。\n");
            break;
        }
    } while (choice != 0);
}

/* 城市管理子菜单：查看、添加、删除城市（删除时级联清理相关线路） */
static void menu_city(void)
{
    int choice;

    do {
        printf("\n========== 城市管理 ==========\n");
        printf("1. 查看全部城市\n");
        printf("2. 添加城市\n");
        printf("3. 删除城市\n");
        printf("0. 返回主菜单\n");

        choice = read_int("请选择：");

        switch (choice) {
        case 1:
            city_print_all();
            break;

        case 2: {
            char name[NAME_LEN];
            printf("请输入城市名称：");
            read_line(name, sizeof(name));

            if (city_add(name) >= 0) {
                printf("添加成功。\n");
            } else {
                printf("添加失败：名称不能为空、不能重名、城市数量不能超过 %d 个。\n",
                       MAX_CITY);
            }
            break;
        }

        case 3: {
            int id = read_int("请输入要删除的城市编号：");
            int removed_trips;

            if (id < 1 || id > city_count) {
                printf("删除失败：编号不存在。\n");
                break;
            }

            /* 先删掉与这个城市相关的线路，再删城市，最后修正剩余线路的下标 */
            removed_trips = trip_remove_city(id - 1);
            city_remove(id);
            trip_shift_city(id - 1);

            printf("删除成功，同时删除了 %d 条相关线路（后续城市编号已重排）。\n",
                   removed_trips);
            city_print_all();
            break;
        }

        case 0:
            break;

        default:
            printf("无效选项，请输入 0~3。\n");
            break;
        }
    } while (choice != 0);
}

/* 数据导入/导出子菜单：从文件加载、保存到文件 */
static void menu_file(void)
{
    int choice;

    do {
        printf("\n========== 数据导入/导出 ==========\n");
        printf("1. 从文件加载（会覆盖当前数据）\n");
        printf("2. 保存到文件\n");
        printf("0. 返回主菜单\n");

        choice = read_int("请选择：");

        switch (choice) {
        case 1:
            if ((city_count > 0 || trip_count > 0) &&
                read_int("当前数据将被覆盖，确认？1=是 0=否：") != 1) {
                printf("已取消。\n");
                break;
            }
            printf("\n--- 从文件加载 ---\n");
            data_load();
            break;

        case 2:
            printf("\n--- 保存到文件 ---\n");
            data_save();
            break;

        case 0:
            break;

        default:
            printf("无效选项，请输入 0~2。\n");
            break;
        }
    } while (choice != 0);
}

/* 交通咨询：选择交通工具、决策原则、起终点，输出最优行程 */
static void menu_query(void)
{
    Graph g;
    int mode, rule, from, to, ok;

    printf("\n========== 交通咨询 ==========\n");

    mode = read_int("选择交通工具（0=火车 1=飞机）：");
    if (mode != MODE_TRAIN && mode != MODE_PLANE) {
        printf("无效选项。\n");
        return;
    }

    rule = read_int("选择决策原则（1=最快到达 2=最省钱 3=最少中转）：");
    if (rule < 1 || rule > 3) {
        printf("无效选项。\n");
        return;
    }

    from = ask_city("起点城市：");
    if (from < 0) {
        return;
    }
    to = ask_city("终点城市：");
    if (to < 0) {
        return;
    }

    if (from == to) {
        printf("起点和终点相同，无需出行。\n");
        return;
    }

    graph_build(&g, mode);
    if (rule == 1) {
        ok = query_fastest(&g, from, to);
    } else if (rule == 2) {
        ok = query_cheapest(&g, from, to);
    } else {
        ok = query_least_transfers(&g, from, to);
    }
    graph_free(&g);

    if (!ok) {
        printf("没有可用的%s班次能从「%s」到达「%s」。\n",
               mode_name(mode), cities[from].name, cities[to].name);
    }
}

/* 程序入口：显示主菜单，按选择进入城市管理 / 时刻表管理 / 数据导入导出 / 交通咨询 */
int main(void)
{
#ifdef _WIN32
    /* 让 Windows 控制台按 UTF-8 显示中文，避免乱码 */
    system("chcp 65001 > nul");
#endif

    int choice;

    printf("全国交通咨询模拟 v0.1\n");
    data_load();

    do {
        printf("\n========== 主菜单 ==========\n");
        printf("1. 城市管理\n");
        printf("2. 时刻表管理\n");
        printf("3. 数据导入/导出\n");
        printf("4. 交通咨询\n");
        printf("0. 退出\n");

        choice = read_int("请选择：");

        switch (choice) {
        case 1:
            menu_city();
            break;

        case 2:
            menu_trip();
            break;

        case 3:
            menu_file();
            break;

        case 4:
            menu_query();
            break;

        case 0:
            printf("程序结束。\n");
            break;

        default:
            printf("无效选项，请输入 0~4。\n");
            break;
        }
    } while (choice != 0);

    return 0;
}
