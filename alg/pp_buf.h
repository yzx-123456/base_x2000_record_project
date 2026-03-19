#ifndef PP_BUF_H_
#define PP_BUF_H_
#include <stdbool.h>
typedef struct
{
    unsigned char *buff_data;
    unsigned char ping;
    unsigned char pong;
    int buff_size;
    int put_index;
    int get_index;
    bool full_signal;
}ppbuf_t;

int ppbuf_put_ping(ppbuf_t *p, void *data, int size);
int ppbuf_get_pong(ppbuf_t *p, void *data, int size);
unsigned char *ppbuf_get_addr(ppbuf_t* p, int *size);
bool ppbuf_get_full_signal(ppbuf_t *p, bool consume);
#define PPBUF_DECLEAR(name,size)                       \
        unsigned char ppbuf_mem_##name[size *2] = {0};  \
        ppbuf_t name = {                               \
                .buff_data = &ppbuf_mem_##name[0],     \
                .ping = 1 ,                            \
                .pong  = 0,                            \
                .buff_size = size,                     \
                .put_index = 0,                        \
                .get_index = 0,                        \
                .full_signal = false                   \
        }
#endif