#ifndef GYRO_SENSOR_H
#define GYRO_SENSOR_H
#include "icm20608.h"
extern I2C_HandleTypeDef hi2c3;

enum { CAL_SAMPLES=200, PERIOD_MS=10 };
typedef struct {
    const char *state;
    uint8_t id;
    int count, errors, ready;
    uint32_t stamp;
    float bias, rate, angle;
} GyroPanel;
static GyroPanel panel = { .state="START" };

static int imu_read(uint8_t reg, uint8_t *data, uint16_t size)
{
    return HAL_I2C_Mem_Read(&hi2c3, MPU_ADDR<<1, reg, I2C_MEMADD_SIZE_8BIT,
                            data, size, 5) == HAL_OK;
}

static int imu_write(uint8_t reg, uint8_t value)
{
    return HAL_I2C_Mem_Write(&hi2c3, MPU_ADDR<<1, reg, I2C_MEMADD_SIZE_8BIT,
                             &value, 1, 5) == HAL_OK;
}

static int imu_start(void)
{
    panel.id = 0;
    if (!imu_read(MPU_DEVICE_ID_REG,&panel.id,1)) return 0;
    if (panel.id != 0xae && panel.id != 0xaf) return -1;
    if (!imu_write(MPU_PWR_MGMT1_REG,0x80)) return 0;
    osDelay(120);
    if (!imu_write(MPU_PWR_MGMT1_REG,1) || !imu_write(MPU_PWR_MGMT2_REG,0)) return 0;
    osDelay(100);
    uint8_t range;
    return imu_write(MPU_CFG_REG,3) && imu_write(MPU_GYRO_CFG_REG,8) &&
           imu_write(MPU_SAMPLE_RATE_REG,9) &&
           imu_read(MPU_GYRO_CFG_REG,&range,1) && range == 8;
}

static void gyro_sample(void *arg)
{
    (void)arg;
    for (;;) {
        panel.ready=0;
        panel.count=0;
        panel.angle=panel.rate=panel.bias=0;
        int ok=imu_start();
        if (ok!=1) {
            panel.state=ok<0 ? "BAD ID" : "I2C ERROR";
            ++panel.errors;
            osDelay(1000);
            continue;
        }
        osDelay(200);
        panel.state="HOLD STILL";
        int sum=0, lo=32767, hi=-32768;
        float prev=0;
        uint32_t tick=osKernelGetTickCount(), last=tick;
        for (;;) {
            uint8_t data[2];
            if (!imu_read(MPU_GYRO_ZOUTH_REG,data,2)) {
                panel.state="I2C ERROR";
                break;
            }
            uint32_t now=osKernelGetTickCount(), dt=now-last;
            last=now;
            if (dt>30) { panel.state="SAMPLE GAP"; break; }
            int z=(int16_t)(((uint16_t)data[0]<<8)|data[1]);
            if (panel.count<CAL_SAMPLES) {
                if (z<lo) lo=z;
                if (z>hi) hi=z;
                if (abs(z)>655 || hi-lo>131) {
                    sum=panel.count=0;
                    lo=32767; hi=-32768;
                } else {
                    sum+=z;
                    if (++panel.count==CAL_SAMPLES) {
                        panel.bias=sum/(65.5f*CAL_SAMPLES);
                        panel.state="READY";
                        panel.stamp=now;
                        panel.ready=1;
                    }
                }
            } else {
                panel.rate=z/65.5f-panel.bias;
                panel.angle+=(prev+panel.rate)*0.0005f*dt;
                prev=panel.rate;
                panel.stamp=now;
#if GYRO_TEST
                if (HAL_GPIO_ReadPin(KEY0_GPIO_Port,KEY0_Pin)==GPIO_PIN_RESET)
                    panel.angle=0;
#else
                if (panel.angle>=180) panel.angle-=360;
                if (panel.angle< -180) panel.angle+=360;
#endif
            }
            tick+=PERIOD_MS;
            if (osDelayUntil(tick)!=osOK) { panel.state="SAMPLE GAP"; break; }
        }
        panel.ready=0;
        ++panel.errors;
        osDelay(1000);
    }
}

static GyroPanel gyro_snapshot(void)
{
    int32_t lock=osKernelLock();
    GyroPanel g=panel;
    osKernelRestoreLock(lock);
    return g;
}

static int gyro_start_task(void)
{
    static const osThreadAttr_t attr={
        .name="Gyro", .priority=osPriorityAboveNormal, .stack_size=2048
    };
    return osKernelGetTickFreq()==1000 && osThreadNew(gyro_sample,NULL,&attr)!=NULL;
}
#endif
