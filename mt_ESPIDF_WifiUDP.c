
#include "mt_ESPIDF_WifiUDP.h"
#include "mt_ESPIDF_WifiController.h"

#include <string.h>
#include <unistd.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "lwip/sockets.h"
#include "lwip/netdb.h"
#include "arpa/inet.h"

#include "esp_log.h"

static const char *TAG = "udp";



//=================================================
// 送信タスク作成
void udp_sender_task_create (udp_sender_task_t *udp_target)
{
    if (!udp_target->is_task_created) xTaskCreate(udp_sender_task, "udp_sender", 4096, udp_target, 5, NULL);
}

// 受信タスク作成
void udp_server_task_create (udp_server_task_t *udp_target)
{
    if (!udp_target->is_task_created) xTaskCreate(udp_server_task, "udp_server", 4096, udp_target, 5, NULL);
}



//=================================================
// 送信タスク停止
void udp_sender_task_delete (udp_sender_task_t *conf)
{
    conf->_delete_flag = 1;
    while (conf->_delete_flag == 2);
}
// 受信タスク停止
void udp_server_task_delete (udp_server_task_t *conf)
{
    conf->_delete_flag = 1;
    while (conf->_delete_flag == 2);
}



//================================================= tx
// UDP送信タスク定義
void udp_sender_task (void *pvParameters)
{
    // 引数をparamポインタに格納
    udp_sender_task_t *param = ((udp_sender_task_t*)pvParameters);

    // タスク定義フラグを立てる
    param->is_task_created = true;

    // 外部タスク関数をtaskに代入
    void (*task)(void*) = param->task;

    // socket設定
    struct sockaddr_in dest_addr = {};
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(param->port);
    dest_addr.sin_addr.s_addr = inet_addr(param->ip);

    // socket作成
    int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
    if (sock < 0) {
        ESP_LOGE(TAG, "Socket creation failed");
        param->is_task_created = false;
        vTaskDelete(NULL);
    }
    
    ESP_LOGI(TAG, "UDP_SENDER_TASK_START");

    while (getWifiStatus() || param->count != 0)
    {
        if (param->_delete_flag == 1) {
            param->_delete_flag = 2;
            break;
        }
        // 送信データ作成 (外部関数)
        task(param);

        // UDP送信
        int len = sendto(sock, param->tx_data, param->tx_size, 0, (struct sockaddr *)&dest_addr, sizeof(dest_addr));

        if (len < 0) ESP_LOGE(TAG, "UDP send faled\n");

        if (param->count < 0) param->count--;

        vTaskDelay(pdMS_TO_TICKS(param->interval));
    }

    ESP_LOGW(TAG, "UDP_SENDER_TASK_END");

    close(sock);
    param->is_task_created = false;
    vTaskDelete(NULL);
}



//================================================= rx
// UDP受信タスク定義
void udp_server_task (void *pvParameters)
{
    // 引数をparamポインタに格納
    udp_server_task_t *param = ((udp_server_task_t*)pvParameters);

    param->is_task_created = true;

    // 外部タスク関数をtaskに代入
    void (*task)(void*) = param->task;

    // socket設定
    struct sockaddr_in dest_addr;
    dest_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(param->port);

    // socket作成
    int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
    if (sock < 0) {
        ESP_LOGE(TAG, "Socket creation failed");
        param->is_task_created = false;
        vTaskDelete(NULL);
        return;
    }

    int err = bind(sock, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
    if (err < 0) {
        ESP_LOGE(TAG, "Socket unable to bind: errno %d", errno);
        close(sock);
        param->is_task_created = false;
        vTaskDelete(NULL);
        return;
    }

    struct timeval tv = {
        .tv_sec = 0,
        .tv_usec = param->time_out*1000
    };

    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    //struct sockaddr_storage source_addr;
    struct sockaddr_in source_addr;
    socklen_t socklen;
    
    ESP_LOGI(TAG, "UDP_SERVER_TASK_START");


    while (getWifiStatus())
    {
        

        socklen = sizeof(source_addr);
        // UDPパケットの受信待機（ブロッキング）
        int len = recvfrom(sock, param->rx_data, param->rx_size, 0, (struct sockaddr *)&source_addr, &socklen);

        if (param->_delete_flag == 1) {
            param->_delete_flag = 2;
            break;
        }

        if (len < 0) {
            ESP_LOGW(TAG, "UDP serve faled");
            continue;
        }
        else {
            while (1) {
                int later_len = recvfrom(sock, param->rx_data, param->rx_size, MSG_DONTWAIT, (struct sockaddr *)&source_addr, &socklen);
                if (later_len < 0) break;
            }
            
        }


        param->source_addr = source_addr;

        task(param);
    }

    ESP_LOGW(TAG, "UDP_SERVER_TASK_END");

    close(sock);
    param->is_task_created = false;
    vTaskDelete(NULL);
}
