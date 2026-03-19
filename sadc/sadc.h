#ifndef SADC_H_
#define SADC_H_
#include <linux/rtc.h>
#include <sys/time.h>
#include <semaphore.h>
//协议
/*
struct rtc_time {  
    int tm_sec;  
    int tm_min;  
    int tm_hour;  
    int tm_mday;  
    int tm_mon;  
    int tm_year;  
    int tm_wday;  
    int tm_yday;  
    int tm_isdst;  
}; 
*/
typedef struct ad_record{
	unsigned short head;
	unsigned short FrameID;
	unsigned short SrcType;
	unsigned short DataLen;
	float Chn1;
	float Chn2;
	float Chn3;
	float Chn4;
	float Chn5;
	float Chn6;
	struct rtc_time rtc_tm;
	unsigned int crc32;
}ad_record_t;
pthread_rwlock_t g_rwlock;//声明读写锁
sem_t g_sem;
void *sadc_init(void *Pdata);
#endif