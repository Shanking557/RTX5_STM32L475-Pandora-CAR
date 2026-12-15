#ifndef WHEEL_CONTROL_H
#define WHEEL_CONTROL_H
#include "car.h"
#define ENCODER_LEFT_TIMER TIM3
#define ENCODER_RIGHT_TIMER TIM4
#define ENCODER_LEFT_SIGN (-1)
#define ENCODER_RIGHT_SIGN 1

typedef struct {
    uint16_t prev;
    unsigned idle_ms;
    int total, ref, pwm, speed, goal;
    float filtered, integral;
} Wheel;

typedef struct {
    Wheel left, right;
    unsigned skew_ms;
} WheelPair;

void wheel_encoder_init(void);
void wheels_start(WheelPair *p, int target);
const char *wheels_sample(WheelPair *p, int left, int right, unsigned ms);
#endif
