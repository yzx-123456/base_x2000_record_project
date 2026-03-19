 
#include <sys/types.h> 
#include <sys/socket.h> 
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdio.h> 
#include <strings.h>
#include <string.h>
#include <pthread.h>
#include "../crc/crc32.h"
#include "tcp.h"
#include "../sadc/sadc.h"
#include "../alg/pp_buf.h"
#include <errno.h>
#include <stdlib.h>

#define SERVER_IP "192.168.43.101"  //服务器IP，根据自己的电脑主机修改
#define SERVER_PORT 8888
#define BUFF_MAX_LEN  512
int client_fd = -1;
#define DEBUG  0
#define  TCP_PKT_LEN  72
unsigned char HeadTcp[2] = {0x5A,0x5A};//数据头
static ppbuf_t *p = NULL;   
/*************************************************************************** 
  * @摘 要 ： 网口接收线程,将接收到网口的完整数据包加入乒乓队列
  * @参 数 ： *pdata
  * @返回值： 无
****************************************************************************/
void *receive(void *pdata)
{
    int ret = -1;
    unsigned char buff[BUFF_MAX_LEN];
    unsigned char tembuff[BUFF_MAX_LEN];
    int j = 0;
    int i = 0;
    unsigned char TcpByte = 0;
    unsigned char Statusmachine = 0; //状态机变量
    unsigned char recvlen = 0;
    unsigned short GetByte = 0;
    unsigned char half_pkt = 0;
    unsigned int calcrc32 = 0,tempcrc32 = 0;
    while(1)
    {
       if(!half_pkt) //接收到完整的一包数据则清除tembuff
       {
         bzero(tembuff,BUFF_MAX_LEN);  
       }
       bzero(buff,BUFF_MAX_LEN);//读取网口数据之前，先清除接收buff
       i = 0;
       ret = recv(client_fd,buff,BUFF_MAX_LEN,0);
       if(ret < 0)
       {
           perror("recv err");
       }
       if(DEBUG)//查看从网口驱动层中接收到的原始数据
       {
        for(j = 0; j < ret ; j++)
        {
            if((j % 10 == 0)&& (j != 0))
            {
                    printf(" %02x ",buff[j]);
                    printf("\n");
            }
            else
            {
                printf(" %02x ",buff[j]); 
            }
        }
       }
       while(1)
       {
           TcpByte = buff[i];//循环读取应用层从网口驱动层中读到的每个字节
           i++;
           switch(Statusmachine)
           {
               case 0 ://判断数据帧头
                    if(TcpByte == HeadTcp[recvlen])
                    {
                       recvlen++; 
                       if(recvlen >= 2)
                       {
                            Statusmachine = 1; 
                            GetByte = 2; 
                            recvlen = 0; 
                            for(j = 0 ; j < 2 ; j++)
                            {
                                tembuff[j] = HeadTcp[j];
                            }
                            half_pkt = 1; //防止只收到半包数据是0x5a 0x5a，从而清除temuff，导致丢包
                       }
                    }
                    else
                    {
                      recvlen = 0;  
                      half_pkt = 1;
                    }
                    break;
                case 1 : //接收固定帧长的数据，一旦接收一包，则进入帧校验，校验成功，存入乒乓buff
                    tembuff[GetByte] = TcpByte;
                    GetByte++;
                    if(GetByte >= TCP_PKT_LEN)
                    {
                        Statusmachine = 0;
                        half_pkt = 0;
                        if(DEBUG)
                        {
                            for(j = 0; j < TCP_PKT_LEN ; j++)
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
                                ppbuf_put_ping(p, tembuff, TCP_PKT_LEN);
                            }
                            else
                            {
                                printf("------------full---------\n");
                                ppbuf_get_full_signal(p,true);
                                ret = ppbuf_put_ping(p, tembuff, TCP_PKT_LEN);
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
  * @摘 要 ： 网口线程入口函数
  * @参 数 ： *pdata pyckt ping_pong队列对象首地址
  * @返回值： 无
****************************************************************************/
void *tcp_init(void *Pdata)
{
    struct sockaddr_in des_ser_addr;
    int ret = -1;
    pthread_t pid;
    client_fd = socket(AF_INET, SOCK_STREAM,0); //创建socket套接字
    if(client_fd <0)
    {
        perror("socket err");
        return NULL; 
    }
    p = (ppbuf_t *)Pdata;
    memset(&des_ser_addr,0,sizeof(des_ser_addr));
    des_ser_addr.sin_family = AF_INET;
    des_ser_addr.sin_addr.s_addr = inet_addr(SERVER_IP);
    des_ser_addr.sin_port = htons(SERVER_PORT);
    ret = connect(client_fd, (struct sockaddr *)&des_ser_addr,sizeof(des_ser_addr));//建立三次握手
    if(ret < 0)
    {
      perror("connect err \n");  
      return NULL;
    }
    ret = pthread_create(&pid,NULL,receive,NULL); //创建接收线程
    if(ret <0)
    {
        perror("pthread creat err \n");
        return  NULL;
    }

    while(1)
    {

    }
    return NULL;
}