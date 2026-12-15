/* Standalone ICM20608 bench mode. Never enable PWM. */
#ifndef GYRO_TEST_H
#define GYRO_TEST_H
#include "gyro_sensor.h"

static void value_row(int y, const char *label, float value)
{
    char text[32];
    int v=(int)(value*100+(value<0?-0.5f:0.5f));
    snprintf(text,sizeof(text),"%-5s %c%6d.%02d   ",label,v<0?'-':'+',abs(v)/100,abs(v)%100);
    row(y,text);
}

void test_task(void *arg)
{
    (void)arg;
    motor_Stop();
    LCD_Init();
    BACK_COLOR=WHITE;
    POINT_COLOR=DARKBLUE;
    LCD_Clear(WHITE);
    row(6,"GYRO TEST / MOTOR OFF");
    row(210,"KEY0: zero   KEY1: disabled");
    if (!gyro_start_task()) {
        row(36,"INIT ERROR");
        osThreadExit();
    }
    for (;;) {
        GyroPanel g=gyro_snapshot();
        char text[32];
        POINT_COLOR=g.count==CAL_SAMPLES ? DARKBLUE : RED;
        snprintf(text,sizeof(text),"ID %02X  %-12s %3d%%", (unsigned)g.id,g.state,g.count*100/CAL_SAMPLES);
        row(36,text);
        POINT_COLOR=BLACK;
        if (g.count==CAL_SAMPLES && !strcmp(g.state,"READY")) {
            value_row(70,"Bias",g.bias);
            value_row(102,"Z dps",g.rate);
            value_row(134,"Deg",g.angle);
        } else {
            row(70,"Bias     ---        ");
            row(102,"Z dps    ---        ");
            row(134,"Deg      ---        ");
        }
        snprintf(text,sizeof(text),"Errors %d",g.errors);
        row(174,text);
        osDelay(100);
    }
}
#endif
