#include "app.h"
#include "shell/shell.h"

#include "log.h"
LOG_MODULE_REGISTER(app, LOG_LEVEL_DBG);

void app_main()
{
    log_init();
    shell_init();
    return;
}
