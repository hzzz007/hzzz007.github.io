#ifndef FILEIO_H
#define FILEIO_H

/* 三个数据文件名：放在程序运行目录下 */
#define CITY_FILE   "cities.txt"
#define TRAIN_FILE  "trains.txt"
#define FLIGHT_FILE "flights.txt"

/* 从三个文件加载全部数据（会先清空内存数据）；城市文件不存在时返回 0 */
int data_load(void);

/* 把当前内存数据写回三个文件；成功返回 1 */
int data_save(void);

#endif
