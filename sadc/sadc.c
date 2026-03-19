 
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
#include "../alg/pp_buf.h"
#include "sadc.h"
#include "../crc/crc32.h"
#include <pthread.h>

#define ADC_MAGIC_NUMBER	'A'
#define ADC_ENABLE			_IO(ADC_MAGIC_NUMBER, 11)
#define ADC_DISABLE			_IO(ADC_MAGIC_NUMBER, 22)
#define ADC_SET_VREF		_IOW(ADC_MAGIC_NUMBER, 33, unsigned int)
#define DEBUG 0
static int fd,fd1,fd2,fd3,fd4,fd5;
static int wdt_fd = -1;
static ppbuf_t *p = NULL;
static ad_record_t ADCTxData; 
/*************************************************************************** 
  * @摘 要 ： 定时器回调函数，将采集到的ADC值组包之后存入乒乓buff
  * @参 数 ： 无
  * @返回值： 无
****************************************************************************/
void adc_get_record(void)
{
	int data;
	static unsigned short FrameID = 0;
	int fd = -1 ,ret = -1;
        struct rtc_time rtc_tm;
	float f_addata1 = 0,f_addata2 = 0,f_addata3 = 0;
	float f_addata4 = 0,f_addata5 = 0,f_addata6 = 0;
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
	read (fd, (char *)&data, sizeof(data));
	f_addata1 = data*10/1000;
	if(DEBUG)
	{
		printf("UTC:%d/%d/%d %d:%d:%d Voltage0 = %.3f\n", rtc_tm.tm_year+1900,rtc_tm.tm_mon+1,rtc_tm.tm_mday,rtc_tm.tm_hour,rtc_tm.tm_min,rtc_tm.tm_sec,data * 1.0 / 1000);
	}
	read (fd1, (char *)&data, sizeof(data));
	f_addata2 = data*10/1000.f;	
	read (fd2, (char *)&data, sizeof(data));
	f_addata3 = data*10/1000.f;	
	read (fd3, (char *)&data, sizeof(data));
	f_addata4 = data*10/1000.f;	
	read (fd4, (char *)&data, sizeof(data));
	f_addata5 = data*10/1000.f;	
	read (fd5, (char *)&data, sizeof(data));
	f_addata6 = data*10/1000.f;
       
	//组包
	ADCTxData.head    = 0xa5a5;
    ADCTxData.SrcType = 0x0001;
    ADCTxData.DataLen = 0x48; //72
    ADCTxData.FrameID =  FrameID;
	FrameID++;
	if(FrameID == 65536)
	{
	 FrameID = 0;  
	}
	ADCTxData.Chn1 = f_addata1;
	ADCTxData.Chn2 = f_addata2;
	ADCTxData.Chn3 = f_addata3;
	ADCTxData.Chn4 = f_addata4;
	ADCTxData.Chn5 = f_addata5;
    ADCTxData.Chn6 = f_addata6;
    ADCTxData.rtc_tm.tm_year = rtc_tm.tm_year+1900;
	ADCTxData.rtc_tm.tm_mon  = rtc_tm.tm_mon+1;
	ADCTxData.rtc_tm.tm_mday = rtc_tm.tm_mday;
	ADCTxData.rtc_tm.tm_hour = rtc_tm.tm_hour;
	ADCTxData.rtc_tm.tm_min  = rtc_tm.tm_min;
	ADCTxData.rtc_tm.tm_sec  = rtc_tm.tm_sec;
	ADCTxData.crc32 = crc32((unsigned char *)&ADCTxData, 68);
	//加锁
	pthread_rwlock_wrlock(&g_rwlock);
	
	if(ppbuf_get_full_signal(p,false)!= true)
    {   
		printf("put_index %d \n", p->put_index);
        ppbuf_put_ping(p, &ADCTxData, sizeof(ADCTxData));
    }
	else
	{
		printf("------------full---------\n");
  		ppbuf_get_full_signal(p,true);
		ret = ppbuf_put_ping(p, &ADCTxData, sizeof(ADCTxData));
		if(ret != 0)
		{
            printf("------------put err---------\n");

		}
		ret = sem_post(&g_sem);
		if(ret !=0)
		{
                        pthread_rwlock_unlock(&g_rwlock);
			perror("sem_post err");
			exit(errno);
		}
	}
    
	//解锁
    pthread_rwlock_unlock(&g_rwlock);
	//ioctl(wdt_fd,WDIOC_KEEPALIVE,NULL); //看门狗喂狗
	//可证明数据是否进入pingpong缓存
       
}
/*************************************************************************** 
  * @摘 要 ： sadc线程入口函数
  * @参 数 ： *pdata pyckt ping_pong队列对象首地址
  * @返回值： 无
****************************************************************************/
void *sadc_init(void *Pdata)
{
	unsigned int vref = 1800;
	char aux_name[25];
	p = (ppbuf_t *)Pdata;
	sprintf(aux_name, "/dev/ingenic_adc_aux_0");
	printf("ad_record_t size is %d\n", sizeof(ad_record_t));
	fd = open (aux_name,O_RDWR);
	if (fd < 0) {
		perror("open");
		return NULL;
	}
	ioctl(fd,ADC_SET_VREF,&vref);//设置ADC通道1参数

	sprintf(aux_name, "/dev/ingenic_adc_aux_1");
	fd1 = open (aux_name,O_RDWR);
	if (fd1 < 0) {
		perror("open");
		return NULL;
	}
	ioctl(fd1,ADC_SET_VREF,&vref);

	sprintf(aux_name, "/dev/ingenic_adc_aux_2");
	fd2 = open (aux_name,O_RDWR);
	if (fd2 < 0) {
		perror("open");
		return NULL;
	}
	ioctl(fd2,ADC_SET_VREF,&vref);

	sprintf(aux_name, "/dev/ingenic_adc_aux_3");
	fd3 = open (aux_name,O_RDWR);
	if (fd3 < 0) {
		perror("open");
		return NULL;
	}
	ioctl(fd3,ADC_SET_VREF,&vref);

	sprintf(aux_name, "/dev/ingenic_adc_aux_4");
	fd4 = open (aux_name,O_RDWR);
	if (fd4 < 0) {
		perror("open");
		return NULL;
	}
	ioctl(fd4,ADC_SET_VREF,&vref);

	sprintf(aux_name, "/dev/ingenic_adc_aux_5");
	fd5 = open (aux_name,O_RDWR);
	if (fd5 < 0) {
		perror("open");
		return NULL;
	}
	ioctl(fd5,ADC_SET_VREF,&vref);
    struct itimerval value;
    value.it_value.tv_sec = 1;
    value.it_value.tv_usec = 0;
    value.it_interval.tv_sec = 2;
    value.it_interval.tv_usec = 0;
    setitimer(ITIMER_PROF, &value, NULL);
     //set sigal
    struct sigaction act;
    act.sa_handler = adc_get_record;
    act.sa_flags = 0;
    sigemptyset(&act.sa_mask); 
    sigaction(SIGPROF,&act,NULL); //设置信号 SIGPROF 的处理函数为 adc_get_record

    int ret = -1,ops = -1,timeout =10;
    /* wdt_fd = open("/dev/watchdog",O_RDWR);
     if(wdt_fd == -1)
     {
        perror("open /dev/watchdog err");
        exit(errno);
     }
     ops = WDIOS_DISABLECARD;
     ret = ioctl(wdt_fd,WDIOC_SETOPTIONS,&ops);
    if(ret == -1)
     {
        perror("open WDIOS_DISABLECARD err");
        exit(errno);
     }
    ret = ioctl(wdt_fd,WDIOC_SETTIMEOUT,&timeout);
    if(ret == -1)
     {
        perror("open WDIOC_SETTIMEOUT err");
        exit(errno);
     }
     ops = WDIOS_ENABLECARD;
    ret = ioctl(wdt_fd,WDIOC_SETOPTIONS,&timeout);
    if(ret == -1)
     {
        perror("open WDIOC_SETTIMEOUT err");
        exit(errno);
     }
*/
    while(1);
}
