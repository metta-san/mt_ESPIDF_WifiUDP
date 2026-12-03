
#ifndef MT_ESPIDF_WIfIUDP_H
#define MT_ESPIDF_WIfIUDP_H

#include "lwip/sockets.h"

#ifdef __cplusplus
extern "C" {
#endif


typedef struct {
    char* ip;
    int port;
    int interval; // task interval (ms)
    int count; // If you set the value to -1, it will be sent an infinite number of times.
    bool is_task_created;
    int _delete_flag; // 1:削除命令 2:削除完了

    void (*task)(void*);
    void* tx_data;
    int tx_size;
}udp_sender_task_t;


typedef struct {
    bool is_task_created;
    char* ip;
    int port;
    int time_out; // ms
    int _delete_flag; // 1:削除命令 2:削除完了

    void (*task)(void*);
    void* rx_data;
    int rx_size;
    struct sockaddr_in source_addr;
}udp_server_task_t;



void udp_sender_task_create (udp_sender_task_t *udp_target);
void udp_server_task_create (udp_server_task_t *udp_target);

void udp_sender_task (void *pvParameters);
void udp_server_task (void *pvParameters);

void udp_sender_task_delete (udp_sender_task_t *conf);
void udp_server_task_delete (udp_server_task_t *conf);


#ifdef __cplusplus
}
#endif

#endif

