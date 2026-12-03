#include "main.h"
#include "shell.h"
#include "lwshell.h"
#include "lwrb/lwrb.h"
#include "shell_port.h"
#include "cmsis_os.h"
#include "shell/cmd/shell_cmd.h"
#include "shell_log_buffer.h"

uint8_t lwrbBuffer[RING_BUFFER_SIZE] = {0};
static lwrb_t rx_rb;

static osSemaphoreId_t uartRxSemaphore;

static osThreadId_t shellRcvTaskHandle;
const osThreadAttr_t shellRcvTask_attributes = {
  .name = "shellRcvTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

osMutexId_t shellTxMutex;
const osMutexAttr_t shellTxMutex_attributes = {
    .name = "shellTxMutex",
    .attr_bits = osMutexPrioInherit,
    .cb_mem = NULL,
    .cb_size = 0
};

static uint8_t rbReadBuffer[UART_RX_BUFFER_SIZE];

static void shellRcvTask(void *argument)
{
    (void)argument;
    bool previous_was_cr = false;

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
            if (input_count != 0)
            {
                lwshell_input(rbReadBuffer, input_count);
            }

            size_t log_size;
            bool got_log = shell_log_buffer_read(rbReadBuffer, sizeof(rbReadBuffer),
                                                &log_size);
            if (got_log)
            {
                shell_port_write_bytes((char *)rbReadBuffer, log_size);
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
    (void)shell;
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
