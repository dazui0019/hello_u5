#include "main.h"
#include "shell.h"
#include "lwshell.h"
#include "lwrb/lwrb.h"
#include "shell_port.h"
#include "cmsis_os.h"
#include "shell/cmd/shell_cmd.h"
#include "shell_log_buffer.h"
#include <string.h>

static const char shell_prompt[] = "uart:~$ ";
static const lwshell_t *shell_instance;
static bool terminal_mode = false;

static uint8_t lwrbBuffer[RING_BUFFER_SIZE] = {0};
static lwrb_t rx_rb;

static osSemaphoreId_t uartRxSemaphore;

static osThreadId_t shellRcvTaskHandle;
const static osThreadAttr_t shellRcvTask_attributes = {
  .name = "shellRcvTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

static osMutexId_t shellTxMutex;
const static osMutexAttr_t shellTxMutex_attributes = {
    .name = "shellTxMutex",
    .attr_bits = osMutexPrioInherit,
    .cb_mem = NULL,
    .cb_size = 0
};

static uint8_t rbReadBuffer[UART_RX_BUFFER_SIZE];

static void shell_print_input_line(void)
{
    if (!terminal_mode)
    {
        return;
    }

    shell_port_write(shell_prompt);
    if (shell_instance != NULL && shell_instance->buff_ptr != 0U)
    {
        shell_port_write_bytes(shell_instance->buff, shell_instance->buff_ptr);
    }
}

static void shell_print_log(const char *log, size_t log_size)
{
    if (terminal_mode)
    {
        shell_port_write("\r\x1B[2K");
    }
    shell_port_write_bytes(log, log_size);
    shell_print_input_line();
}

/* 终端模式切换 */
static int32_t shell_cmd_terminal(int32_t argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "on") == 0)
    {
        terminal_mode = true;
    }
    else if (argc == 2 && strcmp(argv[1], "off") == 0)
    {
        terminal_mode = false;
    }
    else
    {
        shell_port_write("Usage: terminal on|off\r\n");
        return -1;
    }

    shell_port_write(terminal_mode ? "Terminal mode on\r\n" : "Terminal mode off\r\n");
    return 0;
}

static void shellRcvTask(void *argument)
{
    (void)argument;
    bool previous_was_cr = false;
    shell_print_input_line();

    for (;;)
    {
        if (osSemaphoreAcquire(uartRxSemaphore, osWaitForever) != osOK)
        {
            continue;
        }

        for (;;)
        {
            size_t count = lwrb_read(&rx_rb, rbReadBuffer, sizeof(rbReadBuffer));

            size_t input_count = 0;
            for (size_t i = 0; i < count; ++i)
            {
                const uint8_t byte = rbReadBuffer[i];
                if (byte != '\n' || !previous_was_cr)
                {
                    rbReadBuffer[input_count++] = (byte == '\r') ? '\n' : byte;
                }
                previous_was_cr = (byte == '\r');
            }

            /* 处理回车, 终端模式下回车后需要重新打印prompt */
            size_t start = 0;
            for (size_t i = 0; i < input_count; ++i)
            {
                if (rbReadBuffer[i] == '\n')
                {
                    lwshell_input(&rbReadBuffer[start], i - start + 1U);
                    shell_print_input_line();
                    start = i + 1U;
                }
            }
            if (start < input_count)
            {
                lwshell_input(&rbReadBuffer[start], input_count - start);
            }

            /* 处理日志输出, 终端模式下需要重绘 */
            size_t log_size;
            bool got_log = shell_log_buffer_read(rbReadBuffer, sizeof(rbReadBuffer),
                                                &log_size);
            if (got_log)
            {
                shell_print_log((const char *)rbReadBuffer, log_size);
            }

            if (count == 0 && !got_log)
            {
                break;
            }
        }
    }
}

static void shell_output(const char *str, lwshell_t *shell)
{
    shell_instance = shell;
    if (str[0] == '\n' && str[1] == '\0')
    {
        str = "\r\n";
    }
    shell_port_write(str);
}

bool shell_log_submit(const void *log, size_t size)
{
    if (uartRxSemaphore == NULL || !shell_log_buffer_write(log, size)) {
        return false;
    }

    (void)osSemaphoreRelease(uartRxSemaphore);
    return true;
}

void shell_init()
{
    lwrb_init(&rx_rb, lwrbBuffer, sizeof(lwrbBuffer));

    if (!shell_log_buffer_init()) {
        return;
    }

    if(lwshellOK != lwshell_init())
    {
        return;
    }

    lwshell_register_cmd("led_sw", toggle_led, "toggle led.");
    lwshell_register_cmd("led_ctrl", cmd_led_ctrl, "led contrl.");
    lwshell_register_cmd("terminal", shell_cmd_terminal, "terminal on|off");

    if (lwshell_set_output_fn(shell_output) != lwshellOK) {
        return;
    }

    uartRxSemaphore = osSemaphoreNew(1U, 0U, NULL);
    if (uartRxSemaphore == NULL)
    {
        return;
    }

    shellTxMutex = osMutexNew(&shellTxMutex_attributes);
    if (shellTxMutex == NULL)
    {
        return;
    }

    shellRcvTaskHandle = osThreadNew(shellRcvTask, NULL, &shellRcvTask_attributes);
    if (shellRcvTaskHandle == NULL)
    {
        return;
    }

    shell_port_init(&rx_rb, uartRxSemaphore);
}
