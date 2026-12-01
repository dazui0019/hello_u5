#include "main.h"
#include "shell/cmd/cmd_led.h"
#include "shell/shell.h"
#include <string.h>

int32_t toggle_led(int32_t argc, char** argv)
{
    (void)argc;
    (void)argv;
    HAL_GPIO_TogglePin(LED0_GPIO_Port, LED0_Pin);
    return 0;
}

int32_t cmd_led_ctrl(int32_t argc, char **argv)
{
    if (argc != 2) {
        return -1;
    }

    GPIO_PinState pin_state;
    if (strcmp(argv[1], "0") == 0) {
        pin_state = GPIO_PIN_RESET;
    } else if (strcmp(argv[1], "1") == 0) {
        pin_state = GPIO_PIN_SET;
    } else {
        return -1;
    }

    HAL_GPIO_WritePin(LED0_GPIO_Port, LED0_Pin, pin_state);
    return 0;
}
