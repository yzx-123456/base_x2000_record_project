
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
#include <sys/stat.h> 
#include <sys/types.h> 
#include <sys/mount.h>
#include <semaphore.h>
#include "../sadc/sadc.h"
#include "../alg/pp_buf.h"
#include <pthread.h>
/*************************************************************************** 
  * @摘 要 ： SD卡挂载
  * @参 数 ： 无
  * @返回值： 无
****************************************************************************/
int sd_mount(void)
{   //mmcblk2 tf card
    int ret = -1;
    ret = mount("dev/sda1","/mnt/tf_card","vfat",0,"");
    if(ret >= 0)
    {
        return 0;    
    }
    else
    {
        perror("mount err");
        return -1;

    }
}
/*************************************************************************** 
  * @摘 要 ： SD卡卸载
  * @参 数 ： 无
  * @返回值： 无
****************************************************************************/
int sd_unmount(void)
{  //mmcblk2  tf card
    int ret = -1;
    ret = umount2("/mnt/sda1", MNT_DETACH);
    if (ret == 0) {//mmcblk2
        remove("sda1");
    }


}

char ss[50];
int tf_init(void)
{
    FILE *fp;
	int fd = -1 ,ret = -1;
    struct rtc_time rtc_tm;
    mkdir("/mnt/tf_card",777);
    ret = sd_mount();
    if(ret != 0)
    {
         perror("mount err");
        return -1;
    }
    fd = open("/dev/rtc0",O_RDWR);
    if(fd == -1)
    {
        perror("open /dev/rtc0 err");
        exit(errno);
    }
    ret = ioctl(fd,RTC_RD_TIME,&rtc_tm);
    if(ret == -1)
    {
        perror("ioctl RTC_RD_TIME");
        exit(errno);
    }
	close(fd);
    sprintf(ss, "mnt/tf_card/%4.4d%2.2d%2.2d%2.2d%2.2d%2.2d.txt", (1900+rtc_tm.tm_year),(1+rtc_tm.tm_mon), rtc_tm.tm_mday, rtc_tm.tm_hour, rtc_tm.tm_min, rtc_tm.tm_sec);
    printf("file is : %s\n", ss);
    fp=fopen(ss,"w+");
    if(fp == NULL)
    {
         perror("open txt err");
         return -1;
    }
   // fwrite("0123456789",10,1,fp);
    fflush(fp);
    fclose(fp);
}
#define BUFF_MAXLEN (72*60*1)
/*************************************************************************** 
  * @摘 要 ： SD卡线程入口函数
  * @参 数 ： *pdata pyckt ping_pong队列对象首地址,收到信号之后，将满的那个乒乓buff
             数据读出，存入TF卡
  * @返回值： 无
****************************************************************************/
void *data_storeage(void *Pdata)
{
    FILE *fp;
    unsigned char rd_buff[BUFF_MAXLEN];
    ppbuf_t *p = (ppbuf_t *)Pdata;
    while(1)
    {
        sem_wait(&g_sem); //等待信号量
        printf("file is : %s\n",ss);
        fp=fopen(ss,"a+");
        if(fp == NULL)
        {
            perror("open txt err");
            return NULL;
        }
        printf("------------write---------\n");
        //上锁
        pthread_rwlock_rdlock(&g_rwlock);
        ppbuf_get_pong(p, &rd_buff, BUFF_MAXLEN);
        printf("get_index %d \n",p->get_index);
        fwrite(rd_buff, BUFF_MAXLEN , 1, fp );
        fflush(fp);
        //解锁
        pthread_rwlock_unlock(&g_rwlock);
        fclose(fp);
    }

}