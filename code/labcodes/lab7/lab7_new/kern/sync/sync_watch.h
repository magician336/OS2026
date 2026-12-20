#ifndef __KERN_SYNC_SYNC_WATCH_H__
#define __KERN_SYNC_SYNC_WATCH_H__

#include <sem.h>

// Lab7 Challenge 1：每个受监视的互斥区共用一个静态或零初始化的记录。
typedef struct {
    const char *name;
    int owner;          // 0 表示空闲，idleproc 不参与互斥
} sync_watch_t;

// 对独占资源发起阻塞申请，成功后自动登记进入。
void sync_watch_down(sync_watch_t *watch, semaphore_t *mutex);

// 管程直接交接时使用。离开记录必须在释放资源或转交执行权之前清除。
void sync_watch_enter(sync_watch_t *watch);
void sync_watch_leave(sync_watch_t *watch);

#endif
