
#include <stdio.h>
#include <stdlib.h>
#include <linux/rtc.h>
#include <sys/types.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include <signal.h>
#include <errno.h>
#include <linux/watchdog.h>
#include "sadc/sadc.h"
#include "alg/pp_buf.h"
#include "tf/tf.h"
#include "tcp/tcp.h"
#include <pthread.h>
#include "uart/uart_test.h"
#include "auth/auth.h"
#include <sys/stat.h>
#define BUFF_MAXLEN (72*60*1)
pthread_rwlock_t g_rwlock;//声明读写锁
sem_t g_sem;
PPBUF_DECLEAR(yckt,BUFF_MAXLEN);
int main()
{
    int ret = -1; 
    pthread_t pid1;
    pthread_t pid2;
    pthread_t pid3;
    pthread_t pid4;
    pthread_t pid5;
    //挂载TF卡并创建文件
    tf_init();
    //初始化信号量
    sem_init(&g_sem, 0, 0);
    //初始化读写锁
    pthread_rwlock_init(&g_rwlock,NULL);
    //创建SADC数据采集线程
    ret = pthread_create(&pid1,NULL,sadc_init,&yckt); 
    if(ret <0)
    {
        printf("pthread creat err \n");
        return  -1;
    }
    //创建TF卡数据存储线程
    ret = pthread_create(&pid2,NULL,data_storeage,&yckt); 
    if(ret <0)
    {
        printf("pthread creat err \n");
        return  -1;
    }
    //创建网口数据采集线程
    ret = pthread_create(&pid3,NULL,tcp_init,&yckt); 
    if(ret <0)
    {
        printf("pthread creat err \n");
        return  -1;
    } 
    //创建串口数据采集线程
    ret = pthread_create(&pid4,NULL,uart_init,&yckt); 
    if(ret <0)
    {
        printf("pthread creat err \n");
        return  -1;
    } 
    ret = pthread_create(&pid5,NULL,log_auth,&yckt); 
    if(ret <0)
    {
        printf("pthread creat err \n");
        return  -1;
    } 
    pthread_join(pid1,NULL);
    pthread_join(pid2,NULL);
    pthread_join(pid3,NULL);
    pthread_join(pid4,NULL);
    pthread_join(pid5,NULL);
    while(1)
    {


    }

}
//20200301134652.txt