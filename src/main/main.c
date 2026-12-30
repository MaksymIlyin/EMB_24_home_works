#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "encoder.h"
#include "safe.h"

void app_main(void)
{
    encoder_init();
    safe_init();

    while (1) {

        safe_process();

        vTaskDelay(1);
    }
}
