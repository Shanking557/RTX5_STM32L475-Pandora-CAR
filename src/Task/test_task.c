#include "car.h"
#include "track_rx.h"

static void row(int y, char *text)
{
    LCD_ShowString(8, y, 224, 16, 16, text);
}

/* Set to 0 to restore the binary track/yaw display. */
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
static void calibration_ui(const TrackRx *r, uint32_t now, uint32_t hz, int online)
{
    static uint32_t pressed, sent, last, frames;
    static int holding, locked = 1, waiting;
    int down = HAL_GPIO_ReadPin(KEY0_GPIO_Port,KEY0_Pin) == GPIO_PIN_RESET;
    if (frames != r->cal_frames) {
        frames = r->cal_frames;
        last = now;
        waiting = 0;
    }
    int active = frames && (now-last < hz/2);
    if (!down) locked = holding = 0;
    else if (!online || active || waiting) locked = 1;
    else if (!locked) {
        if (!holding) { pressed = now; holding = 1; }
        if (now-pressed >= 2*hz) {
            locked = 1;
            sent = now;
            waiting = track_calibrate() ? 1 : 2;
        }
    }
    char text[32] = "White: hold KEY0 2s";
    if (!online) strcpy(text,"Check UART");
    else if (active) {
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
    } else if (waiting) {
        strcpy(text,waiting == 2 || now-sent > hz ? "NO ACK: check PA9" : "Starting...");
        if (now-sent > 3*hz) waiting = 0;
    }
    char padded[32];
    snprintf(padded,sizeof(padded),"%-26.26s",text);
    POINT_COLOR = active && r->cal_state >= 4 ? RED : DARKBLUE;
    row(180,padded);
}

static void draw(const TrackRx *r, int online)
{
    char text[32];
    POINT_COLOR = online ? DARKBLUE : RED;
    row(30, online ? "RX OK     " : r->frames ? "TIMEOUT   " :
            r->bytes ? "NO FRAME  " : "WAIT RX   ");
    POINT_COLOR = BLACK;
    for (unsigned i = 0; i < 8; ++i) {
        int black = (r->bits >> (7-i)) & 1;
        BACK_COLOR = !online ? LGRAYBLUE : black ? BLACK : WHITE;
        POINT_COLOR = online && black ? WHITE : BLACK;
        LCD_ShowString(12+28*i, 76, 16, 32, 32, !online ? "-" : black ? "1" : "0");
    }
    BACK_COLOR = WHITE;
    POINT_COLOR = BLACK;
    if (online) {
        int mag = abs((int)r->yaw);
        snprintf(text,sizeof(text),"Yaw %c%03d.%02d", r->yaw < 0 ? '-' : '+',mag/100,mag%100);
    } else {
        strcpy(text,"Yaw  ---.--");
    }
    LCD_ShowString(8,118,192,32,32,text);
    LCD_ShowString(195,130,32,16,16,"deg");
    snprintf(text,sizeof(text),"Frames %-10lu",(unsigned long)r->frames);
    row(158,text);

    snprintf(text,sizeof(text),"CRC %-8lu UART %-8lu",
             (unsigned long)(r->bad_crc % 100000000U),
             (unsigned long)(r->uart_errors % 100000000U));
    row(202,text);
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
    row(6,"TRACK RX    /    MOTOR OFF");
    LCD_ShowString(104,30,136,16,16,"PA10  115200");
    for (int i=0; i<8; ++i) {
        char name[] = {'S', (char)('8'-i), 0};
        LCD_ShowString(12+28*i,54,16,16,16,name);
    }

#endif
    track_rx_start();
    track_request_mode(ADC_TEST);
    uint32_t hz = osKernelGetTickFreq();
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
#if !ADC_TEST
        calibration_ui(&r,now,hz,online);
#endif
        osDelay((hz+19U)/20U);
    }
}

