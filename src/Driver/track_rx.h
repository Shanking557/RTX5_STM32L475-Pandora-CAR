#ifndef TRACK_RX_H
#define TRACK_RX_H
#include <stdint.h>
typedef struct {
    uint32_t frames, bytes, bad_crc, uart_errors;
    uint32_t adc_frames;
    uint16_t adc[8];
    int16_t yaw; /* signed hundredths of a degree */
    uint8_t bits; /* bit 0 = S1 (right), bit 7 = S8 (left) */
    uint8_t cal_state, seconds, failed;
    uint32_t cal_frames;
} TrackRx;
int track_calibrate(void);
void track_request_mode(int adc_mode);
void track_rx_start(void);
TrackRx track_rx_read(void);
#endif
