#include "wheel_control.h"

void wheel_encoder_init(void)
{
    GPIO_InitTypeDef gpio={0};
    __HAL_RCC_GPIOD_CLK_ENABLE(); __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_TIM4_CLK_ENABLE(); __HAL_RCC_TIM3_CLK_ENABLE();
    /* Right PD12/PD13 TIM4 CH1/2; left PC6/PC7 TIM3 CH1/2.
       Former IR sensor wiring must be disconnected from these pins. */
    gpio.Pin=GPIO_PIN_12|GPIO_PIN_13;
    gpio.Mode=GPIO_MODE_AF_PP; gpio.Pull=GPIO_PULLUP;
    gpio.Speed=GPIO_SPEED_FREQ_LOW; gpio.Alternate=GPIO_AF2_TIM4;
    HAL_GPIO_Init(GPIOD,&gpio);
    gpio.Pin=GPIO_PIN_6|GPIO_PIN_7; gpio.Alternate=GPIO_AF2_TIM3;
    HAL_GPIO_Init(GPIOC,&gpio);
    TIM_TypeDef *timers[2]={TIM4,TIM3};
    for (int i=0;i<2;i++) {
        TIM_TypeDef *t=timers[i];
        t->CR1=0; t->CCER=0; t->PSC=0; t->ARR=65535;
        /* TI1/TI2 inputs, digital filter 6, encoder mode 3 (x4). */
        t->CCMR1=TIM_CCMR1_CC1S_0|TIM_CCMR1_CC2S_0|(6U<<4)|(6U<<12);
        t->SMCR=TIM_SMCR_SMS_0|TIM_SMCR_SMS_1;
        t->EGR=TIM_EGR_UG; t->CNT=0;
        t->CCER=TIM_CCER_CC1E|TIM_CCER_CC2E; t->CR1=TIM_CR1_CEN;
    }
}

/* The references are counts/100 ms measured at 25% duty on the stand. */
#define REF_PWM 25
#define MAX_PWM 25
#define KP 0.30f
#define KI 1.20f

static void update_pi(Wheel *w, int target, int speed, unsigned ms)
{
    /* PI operates on speed along the commanded direction. Change direction
       only after a zero-output interval, never reuse the previous integral. */
    w->goal = target;
    if (target == 0) {
        w->pwm = 0;
        w->integral = w->filtered = 0;
        return;
    }
    int sign = target < 0 ? -1 : 1;
    target *= sign;
    speed *= sign;
    w->filtered += 0.5f * (speed - w->filtered);
    float error = (target - w->filtered) * REF_PWM / w->ref;
    float feed = (float)target * REF_PWM / w->ref;
    float integral = w->integral + KI * error * (ms / 1000.0f);
    float out = feed + KP * error + integral;
    if (!((out > MAX_PWM && error > 0) || (out < 0 && error < 0)))
        w->integral = integral;
    w->pwm = sign * (out <= 0 ? 0 : out >= MAX_PWM ? MAX_PWM : (int)(out + 0.5f));
}

void wheels_start(WheelPair *p, int target)
{
    *p = (WheelPair){0};
    p->left.ref = 185;
    p->right.ref = 169;
    p->left.prev = ENCODER_LEFT_TIMER->CNT;
    p->right.prev = ENCODER_RIGHT_TIMER->CNT;
    update_pi(&p->left, target, 0, 0);
    update_pi(&p->right, target, 0, 0);
}

static int read_speed(Wheel *w, uint16_t now, int sign, unsigned ms)
{
    int delta = sign * (int16_t)(now - w->prev);
    w->prev = now;
    w->total += delta;
    w->idle_ms = w->goal && (w->goal > 0 ? delta <= 0 : delta >= 0) ? w->idle_ms + ms : 0;
    w->speed = delta * 100 / (int)ms;
    return w->speed;
}

const char *wheels_sample(WheelPair *p, int left, int right, unsigned ms)
{
    if (ms < 35 || ms > 65) return "TIMING";
    int l = read_speed(&p->left, ENCODER_LEFT_TIMER->CNT, ENCODER_LEFT_SIGN, ms);
    int r = read_speed(&p->right, ENCODER_RIGHT_TIMER->CNT, ENCODER_RIGHT_SIGN, ms);
    if ((p->left.goal > 0 && l < -2) || (p->left.goal < 0 && l > 2)) return "L REVERSE";
    if ((p->right.goal > 0 && r < -2) || (p->right.goal < 0 && r > 2)) return "R REVERSE";
    if (p->left.goal * left < 0 || p->right.goal * right < 0) return "DIR CHANGE";
    if (p->left.idle_ms >= 300) return "L NO PULSES";
    if (p->right.idle_ms >= 300) return "R NO PULSES";
    if (abs(l) > 160 || abs(r) > 160) return "OVERSPEED";
    /* Compare with the goals applied during the interval just measured. */
    int expected = p->left.goal - p->right.goal;
    int gap = abs((l-r)-expected)>40;
    if (p->left.goal*p->right.goal<0) {
        /* A symmetric loaded pivot can be slower on both sides. Guard
         * asymmetry and severe underspeed separately from straight motion. */
        int mismatch = (abs(l)-abs(r))-(abs(p->left.goal)-abs(p->right.goal));
        gap = abs(mismatch)>40 || 2*abs(l)<abs(p->left.goal) ||
              2*abs(r)<abs(p->right.goal) || abs(l)>abs(p->left.goal)+40 ||
              abs(r)>abs(p->right.goal)+40;
    }
    p->skew_ms = gap ? p->skew_ms + ms : 0;
    if (p->skew_ms >= 200) return "WHEEL GAP";
    update_pi(&p->left, left, l, ms);
    update_pi(&p->right, right, r, ms);
    return NULL;
}

