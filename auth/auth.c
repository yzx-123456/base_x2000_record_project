#include <string.h>
#include "../uart/ingenic_uart.h"
#include "../hash/hash.h"
#include <errno.h>
#include <stdio.h>	
#include <sys/types.h> 
#include <unistd.h>
#define BUFF_MAX_LEN 20
#define KEY_MAX_LEN  64
/**
 * @brief  发送, 接收数据测试
 * @param  uart_name: 输入参数, 串口名
 * @return 成功: 0
 *         失败: -1
 */
int uart_send_data(const char *uart_name, char *uart_send,int uart_send_size)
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
void *log_auth(void *Pdata)
{
    int ret = -1;
    static char i = 0;
    char len = 0 ;
    FILE *fp;
    const char *uart5 = "/dev/ttyS5";
   // char *uart5_buff = "123456789";
    const char ch = '\n';
    char buff[BUFF_MAX_LEN];
    char tmpbuff[BUFF_MAX_LEN];
    char key[KEY_MAX_LEN];
    char key2[KEY_MAX_LEN];
    char *ptr;
    bzero(buff,BUFF_MAX_LEN);
    bzero(tmpbuff,BUFF_MAX_LEN);
    bzero(key,KEY_MAX_LEN);
    ret = open_uart(uart5, BAUD_115200, 8, 'n', 1);
    if (ret < 0) {
        perror("open uart5 fail\n");
        return NULL;
    }
    fp = fopen("key.txt","r");
    //fread(fp,key2,64);
        // 使用 fseek 指向文件首地址
    fseek(fp, 0, SEEK_SET);
    fread(key2, KEY_MAX_LEN , 1, fp );
    printf("%s\n",key2);
    send_data(uart5, "please 8-20 log key press enter to over",40); 
    while(1)
    {       
        //ret = uart_send_data(uart5, uart5_buff,strlen(uart5_buff));
        len = uart_read_data("/dev/ttyS5", buff, BUFF_MAX_LEN, 3);
        if(len > 0) 
        {   
                     
            if(i > BUFF_MAX_LEN)
            {
                bzero(key,KEY_MAX_LEN);
                bzero(tmpbuff,BUFF_MAX_LEN);
                i = 0;
                len = 0;
                uart_send_data(uart5, "key err\n",8);
                continue;
            }
            memcpy(tmpbuff+i,buff,len);
            i += len; 
           // printf("buff: %s\n",buff);
            bzero(buff,BUFF_MAX_LEN);
            //printf("tmpbuff: %s\n",tmpbuff);


            len = 0;
            ptr = strchr(tmpbuff,ch);
            if(ptr != NULL) //zhao dao enter
            {
                printf("len %d\n",i);
                i = 0;
                len = 0;
                hash(tmpbuff, key);
                printf("key is : %s",key);                   
                if(0 == memcmp(key,key2,KEY_MAX_LEN))
                {

                    printf("log is ok \n");
                    system("./mnt/tf_card/1.sh");
                }
                bzero(buff,BUFF_MAX_LEN);
                bzero(tmpbuff,BUFF_MAX_LEN);
                bzero(key,KEY_MAX_LEN);
            }
        }
       //sleep(1);
          
    }
   
}