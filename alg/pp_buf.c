#include "pp_buf.h"
#include <string.h>
#include <stdio.h>
int ppbuf_put_ping(ppbuf_t *p, void *data, int size)
{
    unsigned char *ptr = NULL;
    if(p == NULL || data == NULL || size == 0)
    {
        printf("input paramter err \n");
        return -1;
    }
    else
    {
        if(size >(p->buff_size - p->put_index))
        {
            printf("no enough space \n");
             return -1;
        }
        int position = (p->ping)*(p->buff_size)+(p->put_index);
        ptr = p->buff_data;
        memcpy(&ptr[position],data,size);
        p->put_index = p->put_index + size;
        p->full_signal = (p->put_index >= p->buff_size)?true:false; 
        return 0;
    }

}

int ppbuf_get_pong(ppbuf_t *p, void *data, int size)
{
    unsigned char *ptr = NULL;
    if(p == NULL || data == NULL || size == 0)
    {
        printf("input paramter err \n");
        return -1;
    }
        else
    {
        if(size >(p->buff_size - p->get_index))
        {
             printf("no enough space \n");
             int n = p->get_index;
             printf("get_index len %d \n",n);
             return -1;
        }
        int position = (p->pong)*(p->buff_size)+(p->get_index);
        ptr = p->buff_data;
        memcpy(data,&ptr[position],size);
        p->get_index = p->get_index + size;
        return 0;
    }

}

bool ppbuf_get_full_signal(ppbuf_t *p, bool consume)
{
  bool ret = (p != NULL) ? p->full_signal :false;
  if((consume != false)&&(ret != false))
  {
      p->full_signal = false;
      p->ping = p->ping ^ p->pong;
      p->pong = p->pong ^ p->ping;
      p->ping = p->ping ^ p->pong;
      p->get_index = 0;
      p->put_index = 0;
  }
  return ret;
}

unsigned char *ppbuf_get_addr(ppbuf_t* p, int *size)
{
    if(p == NULL ||  size == 0)
    {
        printf("input paramter err \n");
        return NULL;
    }
        else
    {
        return ((unsigned char *)&p->buff_data[(p->pong)*(p->buff_size)]);
    }

}