#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
void app_main(void) {
    unsigned tick = 0;
    while (1) {
        printf("tick %u\n", ++tick);
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
