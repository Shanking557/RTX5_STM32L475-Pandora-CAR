#include "car.h"
#include "track_rx.h"
#include "wheel_control.h"

static void row(int y, char *text)
{
    LCD_ShowString(8, y, 224, 16, 16, text);
}

/* Gyro bench test excludes drive_task and motor_Init from this build. */
#define GYRO_TEST 0
#if GYRO_TEST
#include "gyro_test.h"
#else
#define ADC_TEST 0

#if ADC_TEST
static void draw(const TrackRx *r, int online)
{
    char text[32];
    POINT_COLOR = online ? DARKBLUE : RED;
    row(30, online ? "ADC OK      " : r->adc_frames ? "TIMEOUT     " :
        r->frames ? "BINARY RX   " : r->bytes ? "NO ADC LINE " : "WAIT RX     ");
    POINT_COLOR = BLACK;
    for (unsigned i = 0; i < 8; ++i) {
        if (online)
            snprintf(text,sizeof(text),"S%u:%4u",i+1,(unsigned)r->adc[i]);
        else
            snprintf(text,sizeof(text),"S%u:----",i+1);
        LCD_ShowString(6+120*(i/4),54+32*(i%4),112,32,32,text);
    }
    snprintf(text,sizeof(text),"ADC frames %-10lu",(unsigned long)r->adc_frames);
    row(188,text);
    snprintf(text,sizeof(text),"UART errors %-10lu",(unsigned long)r->uart_errors);
    row(210,text);
}
#else
#include "gyro_sensor.h"
#include "line_control.h"

static Panel display;

static void drive_task(void *arg)
{
    (void)arg;
    static Controller c;
    c.ui.status = "READY V7";
    c.cal_lock = 1;
    wheel_encoder_init();
    motor_Stop();
    motor_Init();
    uint32_t tick = osKernelGetTickCount();
    for (;;) {
        GyroPanel g=gyro_snapshot();
        uint32_t now=osKernelGetTickCount();
        c.ui.imu_ok=g.ready && now-g.stamp<=30;
        c.ui.imu_state=g.ready ? "GYRO STALE" : g.state;
        c.ui.yaw_cd=(int)(g.angle*100.0f);
        c.ui.dps=(int)g.rate;
        control_step(&c,track_rx_read(),now,
                     HAL_GPIO_ReadPin(KEY0_GPIO_Port,KEY0_Pin)==GPIO_PIN_RESET,
                     HAL_GPIO_ReadPin(GPIOD,GPIO_PIN_9)==GPIO_PIN_RESET,Key2Press);
        display = c.ui;
        tick += 5;
        if (osDelayUntil(tick) != osOK) {
            halt_drive(&c,"TIMING");
            display = c.ui;
            osDelay(5);
            tick = osKernelGetTickCount();
        }
    }
}

static void draw(const Panel *u)
{
    const TrackRx *r = &u->rx;
    int online = u->online, active = u->cal, waiting = u->waiting;
    BACK_COLOR = WHITE;
    POINT_COLOR = u->running ? DARKBLUE : BLACK;
    char title[32];
    snprintf(title,sizeof(title),"%-12s %s", u->imu_ok ? u->status : u->imu_state,
             u->measuring ? "KEY2 SAVE    " : u->running ? "KEY1 STOP    " : (!online || !u->imu_ok || active || waiting) ? "LOCKED       " : "KEY1 START   ");
    row(6,title);
    char text[32];
    unsigned long secs = u->run_ms / 1000U;
    snprintf(text,sizeof(text),"%02lu:%02lu:%02lu.%lu %s",
             secs/3600, (secs/60)%60, secs%60, (unsigned long)(u->run_ms/100U%10U),
             !online ? "Check UART" : u->running ? "CONTINUOUS" : "White KEY0 2s");
    if (u->measuring) {
        strcpy(text,"16cm forward  KEY1 cancel");
    } else if (u->diagnostic) {
        char bits[9];
        for (int i=0;i<8;i++) bits[i]='0'+((u->cut_bits>>(7-i))&1);
        bits[8]=0;
        snprintf(text,sizeof(text),"A%d C%d E%d %s",u->advance,u->cut,u->seek_degrees,bits);
    } else if (online && !u->running && !strcmp(u->status,"LOST")) {
        char last[9];
        for (int i=0;i<8;i++) last[i]='0'+((u->last_bits>>(7-i))&1);
        last[8]=0;
        snprintf(text,sizeof(text),"LAST %s",last);
    } else if (!u->running) {
        snprintf(text,sizeof(text),"KEY2 16cm  %s %d",u->measured ? "SET" : "DEF",u->axle);
    } else if (u->seek) {
        snprintf(text,sizeof(text),"%02lu:%02lu.%lu  A %d/%d",secs/60,secs%60,
                 (unsigned long)(u->run_ms/100U%10U),u->advance,u->axle);
    }
    if (online && active) {
        switch (r->cal_state) {
        case 1: snprintf(text,sizeof(text),"WHITE: stay still %us",r->seconds); break;
        case 2: snprintf(text,sizeof(text),"SWEEP over line %us",r->seconds); break;
        case 3: strcpy(text,"SAVED"); break;
        case 4:
            strcpy(text,"RETRY S:");
            for (int i=0;i<8;++i) if (r->failed & (1U<<i)) {
                size_t n = strlen(text);
                text[n] = '1'+i;
                text[n+1] = 0;
            }
            break;
        case 5: strcpy(text,"FLASH ERROR"); break;
        }
    } else if (online && waiting) {
        strcpy(text,waiting == 2 ? "NO ACK: check PA9" : "Starting...");

    }
    char padded[32];
    snprintf(padded,sizeof(padded),"%-26.26s",text);
    POINT_COLOR = active && r->cal_state >= 4 ? RED : DARKBLUE;
    row(217,padded);
    int calibrating = waiting || (active && (r->cal_state == 1 || r->cal_state == 2));
    POINT_COLOR = online ? DARKBLUE : RED;
    row(26, online ? "RX OK     " : r->frames ? "TIMEOUT   " :
            r->bytes ? "NO FRAME  " : "WAIT RX   ");
    POINT_COLOR = BLACK;
    for (unsigned i = 0; i < 8; ++i) {
        int black = (r->bits >> (7-i)) & 1;
        BACK_COLOR = !online ? LGRAYBLUE : black ? BLACK : WHITE;
        POINT_COLOR = online && black ? WHITE : BLACK;
        LCD_ShowString(12+28*i, 66, 16, 32, 32, !online ? "-" : black ? "1" : "0");
    }
    BACK_COLOR = WHITE;
    POINT_COLOR = BLACK;
    TrackPreview p = preview(r->bits, online, calibrating);
    if (u->imu_ok)
        snprintf(text,sizeof(text),"G%+4d Z%+4d   ",u->yaw_cd/100,u->dps);
    else strcpy(text,"GYRO WAIT     ");
    LCD_ShowString(104,26,128,16,16,text);

    if (u->measuring) {
        snprintf(text,sizeof(text),"L%+6d  R%+6d ",u->tape_l,u->tape_r);
    } else if (u->diagnostic) {
        snprintf(text,sizeof(text),"%-10.10s Z%+4d ",u->stop_phase,u->stop_rate);
    } else if (u->seek) {
        POINT_COLOR = DARKBLUE;
        snprintf(text,sizeof(text),"%-5s %3d deg    ",u->seek < 0 ? "LEFT" : "RIGHT",u->seek_degrees);
    } else if (p.left || p.right) {
        int mag = abs(p.error10);
        POINT_COLOR = DARKBLUE;
        snprintf(text,sizeof(text),"ERR %c%d.%d  %-7s",
                 p.error10 < 0 ? '-' : p.error10 ? '+' : ' ',mag/10,mag%10,p.turn);
    } else {
        POINT_COLOR = RED;
        snprintf(text,sizeof(text),"ERR  ---  %-7s",p.turn);
    }
    snprintf(padded,sizeof(padded),"%-17.17s",text);
    LCD_ShowString(12,104,216,24,24,padded);
    POINT_COLOR = BLACK;
    if (u->diagnostic) {
        snprintf(text,sizeof(text),"PRE-STOP Seen%3d Mask%02X  ",u->seen_deg,(unsigned)u->seen_bits);
        row(132,text);
    } else row(132,"cnt/100ms  L         R   ");
    snprintf(text,sizeof(text),"Goal  %3d    %3d",u->diagnostic ? u->stop_gl : u->left,
             u->diagnostic ? u->stop_gr : u->right);
    LCD_ShowString(12,151,216,24,24,text);
    if (u->diagnostic) snprintf(text,sizeof(text),"Real  %3d    %3d",u->stop_l,u->stop_r);
    else if (u->running) snprintf(text,sizeof(text),"Real  %3d    %3d",u->actual_l,u->actual_r);
    else strcpy(text,"Real  ---    ---");
    LCD_ShowString(12,180,216,24,24,text);
}

#endif

void test_task(void *arg)
{
    (void)arg;
    LCD_Init();
    BACK_COLOR = WHITE;
    POINT_COLOR = DARKBLUE;
    LCD_Clear(WHITE);
#if ADC_TEST
    row(6,"TRACK ADC   /    MOTOR OFF");
    LCD_ShowString(112,30,120,16,16,"PA9/10 115200");
#else
    row(6,"Starting...");
    for (int i=0; i<8; ++i) {
        char name[] = {'S', (char)('8'-i), 0};
        LCD_ShowString(12+28*i,46,16,16,16,name);
    }

#endif
    track_rx_start();
    track_request_mode(ADC_TEST);
    uint32_t hz = osKernelGetTickFreq();
#if !ADC_TEST
    static const osThreadAttr_t attr = {
        .name="LineControl", .priority=osPriorityHigh, .stack_size=3072
    };
    display.status = display.imu_state = "WAIT";
    if (hz != 1000 || !gyro_start_task() || !osThreadNew(drive_task,NULL,&attr)) {
        motor_Stop();
        row(6,"INIT ERROR / MOTOR OFF");
        osThreadExit();
    }
    for (;;) {
        int32_t lock = osKernelLock();
        Panel snapshot = display;
        osKernelRestoreLock(lock);
        draw(&snapshot);
        osDelay(50);
    }
#else
    uint32_t last = 0, seen = 0, request = osKernelGetTickCount();
    for (;;) {
        TrackRx r = track_rx_read();
        uint32_t now = osKernelGetTickCount();
        uint32_t count = ADC_TEST ? r.adc_frames : r.frames;
        if (count != seen) {
            last = now;
            seen = count;
        }
        int online = seen && (now-last < (hz+4U)/5U);
        if (!online && now-request >= (hz+1U)/2U) {
            track_request_mode(ADC_TEST);
            request = now;
        }
        draw(&r, online);
        osDelay((hz+19U)/20U);
    }
#endif
}

#endif /* GYRO_TEST */
