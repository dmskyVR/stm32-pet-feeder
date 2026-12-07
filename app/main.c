#include "bsp.h"
#include "scale.h"
#include "uart.h"
#include "commands.h"
#include "feeder.h"
#include "scheduler.h"


int main(void)
{
    BSP_init();
    Feeder_init();
    Scheduler_init();
    Scale_init();
    UART_sendStr("Pet Feeder: Initialized\r\n");
    while(1)
    {
        u32 now = BSP_getTicks();
        if(BSP_buttonPressed())
        {
            Feeder_requestFeed();
        }
        Commands_update();
        Scheduler_update(now);
        Scale_update(now);
        Feeder_update(now);
    }
    return 0;
}
