#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <sys/types.h>
#include <unistd.h>
#include "ingenic_uart.h"
#include <pthread.h>
#include "../alg/pp_buf.h"
#include "../crc/crc32.h"
#include "../tcp/tcp.h"
#include "../sadc/sadc.h"
#include <errno.h>
#include <stdlib.h>
#define DEBUG 0
#define  UART_PKT_LEN  72
unsigned char HeadUart[2] = {0x5A,0x5A};
#define BUFF_MAX_LEN  72
static ppbuf_t *p = NULL;

/**
 * @brief  发送, 接收数据测试
 * @param  uart_name: 输入参数, 串口名
 * @return 成功: 0
 *         失败: -1
 */
int send_data(const char *uart_name, char *uart_send,int uart_send_size)
{
    int ret = -1;
    ret = uart_write_data(uart_name, uart_send, uart_send_size);
    if (ret < 0) {
        printf("uart %s send data fail\n", uart_name);
        close_uart(uart_name);
        return -1;
    }
    ret = uart_clear_data(uart_name);
    if (0 != ret) {
        printf("uart %s clear data fail\n", uart_name);
        close_uart(uart_name);
        return -1;
    }
    return 0;
}

/*************************************************************************** 
  * @摘 要 ： 串口接收线程,将接收到串口的完整数据包加入乒乓队列
  * @参 数 ： *pdata
  * @返回值： 无
****************************************************************************/
void *CallBackUartt6_rcv(void *Pdata)
{
    int ret = 0;
    unsigned char buff[BUFF_MAX_LEN];
    unsigned char tembuff[BUFF_MAX_LEN];
    unsigned char UartByte = 0;
    int j = 0, i = 0;
    unsigned char recvlen = 0;
    unsigned char  Statusmachine = 0;
    unsigned char GetByte = 0;
    unsigned char half_pkt = 0;
    unsigned int calcrc32 = 0,tempcrc32 = 0;
    while(1)
    {
       if(!half_pkt)
       {
         bzero(tembuff,BUFF_MAX_LEN);  
       }
       bzero(buff,BUFF_MAX_LEN);
       i = 0;
        ret = uart_read_data("/dev/ttyS6", buff, BUFF_MAX_LEN, -1);   
        if(ret > 0)
        {   
            if(DEBUG)
            {
                for( j = 0 ; j < ret ; j++)
                {
                    printf(" %02x ",buff[j]);
                }
                printf("\n");
            }
        }
       while(1)
       {
           UartByte = buff[i];
           i++;
           switch(Statusmachine)
           {
               case 0 :
                    if(UartByte == HeadUart[recvlen])
                    {
                       recvlen++; 
                       if(recvlen >= 2)
                       {
                            Statusmachine = 1; 
                            GetByte = 2; 
                            recvlen = 0; 
                            for(j = 0 ; j < 2 ; j++)
                            {
                                tembuff[j] = HeadUart[j];
                            }
                            half_pkt = 1;
                       }
                    }
                    else
                    {
                      recvlen = 0;  
                      half_pkt = 1;
                    }
                    break;
                case 1 :
                    tembuff[GetByte] = UartByte;
                    GetByte++;
                    if(GetByte >= UART_PKT_LEN)
                    {
                        Statusmachine = 0;
                        half_pkt = 0;
                        if(DEBUG)
                        {
                            for(j = 0; j < ret ; j++)
                            {
                                if((j % 10 == 0)&& (j != 0))
                                {
                                    printf(" %02x ",tembuff[j]);
                                    printf("\n");
                                }
                                else
                                {
                                    printf(" %02x ",tembuff[j]); 
                                }
                            }
                        } 
                        if(DEBUG)
                        {
                            tempcrc32 = GetDword(tembuff,68);
                            calcrc32  =  crc32(tembuff,68);
                            printf("%x  , %x  \n",tempcrc32,calcrc32);
                        }
                        if(tempcrc32 == calcrc32)
                        {
                            //加锁
                            pthread_rwlock_wrlock(&g_rwlock);                            
                            if(ppbuf_get_full_signal(p,false)!= true)
                            {   
                                printf("put_index %d \n", p->put_index);
                                ppbuf_put_ping(p, tembuff, UART_PKT_LEN);
                            }
                            else
                            {
                                printf("------------full---------\n");
                                ppbuf_get_full_signal(p,true);
                                ret = ppbuf_put_ping(p, tembuff, UART_PKT_LEN);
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
                        }
                    }
                    else
                    {
                        half_pkt = 1;
                    }
                    break;
                default :
                    Statusmachine = 0; 
                    break;
                     

           }
            if(i >= ret)
            break;
       }
    
    }
}
/*************************************************************************** 
  * @摘 要 ： uart6线程入口函数
  * @参 数 ： *pdata pyckt ping_pong队列对象首地址
  * @返回值： 无
****************************************************************************/
void *uart_init(void *Pdata)
{
    int ret = -1;
    const char *uart6 = "/dev/ttyS6";
    pthread_t pid;
    p = (ppbuf_t *)Pdata;
    ret = open_uart(uart6, BAUD_115200, 8, 'n', 1);
    if (ret < 0) {
        perror("open uart6 fail\n");
        return NULL;
    }
    //创建接收线程
    ret = pthread_create(&pid,NULL,CallBackUartt6_rcv,NULL);
    if(ret <0)
    {
        printf("pthread creat err \n");
        return  NULL;
    }
   while(1)
   {

   }

    return NULL;

}


