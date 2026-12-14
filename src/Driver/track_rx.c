#include "track_rx.h"
#include "main.h"

/* USART1 PA9 TX, PA10 RX, 115200 8N1. */
static volatile TrackRx rx;
static uint8_t frame[6];
static unsigned used;

static uint8_t frame_crc(void)
{
    uint8_t crc = 0;
    for (unsigned i = 1; i <= 4; ++i) {
        crc ^= frame[i];
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (uint8_t)((crc << 1) ^ ((crc & 0x80) ? 0x07 : 0));
    }
    return crc;
}

/* Commit only complete s1:0 ... s8:4095 CRLF lines. */
static unsigned field, phase, digits, value;
static uint16_t pending[8];

static void consume_adc(uint8_t b)
{
    if (b == 's') {
        if (phase != 4) field = 0;
        phase = 1;
        return;
    }
    switch (phase) {
    case 1:
        if (b == '1') field = 0;
        phase = (b == '1' + field) ? 2 : 0;
        break;
    case 2:
        digits = value = 0;
        phase = b == ':' ? 3 : 0;
        break;
    case 3:
        if (b >= '0' && b <= '9') {
            value = value * 10 + (b - '0');
            if (++digits > 4 || value > 4095) phase = 0;
        } else if (digits && b == (field == 7 ? '\r' : ' ')) {
            pending[field++] = (uint16_t)value;
            phase = field == 8 ? 5 : 4;
        } else phase = 0;
        break;
    case 4:
        phase = 0;
        break;
    case 5:
        if (b == '\n') {
            for (unsigned i = 0; i < 8; ++i) rx.adc[i] = pending[i];
            ++rx.adc_frames;
        }
        phase = 0;
        break;
    }
}

void track_request_mode(int adc_mode)
{
    if (USART1->ISR & USART_ISR_TXE) USART1->TDR = adc_mode ? 0xAEU : 0U;
}

int track_calibrate(void)
{
    extern UART_HandleTypeDef huart1;
    uint8_t command[2] = {0xCA,0x35};
    return HAL_UART_Transmit(&huart1,command,sizeof(command),10) == HAL_OK;
}

static void consume(uint8_t byte)
{
    ++rx.bytes;
    consume_adc(byte);
    if (!used && byte != 0xAA) return;
    frame[used++] = byte;
    if (used == 2 && byte != 3 && byte != 0xC1) {
        used = byte == 0xAA ? 1 : 0;
        return;
    }
    if (used != sizeof(frame)) return;
    if (frame_crc() == frame[5]) {
        if (frame[1] == 0xC1) {
            rx.cal_state = frame[2];
            rx.seconds = frame[3];
            rx.failed = frame[4];
            ++rx.cal_frames;
            used = 0;
            return;
        }
        rx.bits = frame[2];
        rx.yaw = (int16_t)(frame[3] | ((uint16_t)frame[4] << 8));
        ++rx.frames;
        used = 0;
        return;
    }

    /* Retain a partial header after a dropped byte. AA can be payload. */
    ++rx.bad_crc;
    used = 0;
    for (unsigned i = 1; i < sizeof(frame); ++i) {
        if (frame[i] == 0xAA && (i == 5 || frame[i+1] == 3 || frame[i+1] == 0xC1)) {
            while (i < sizeof(frame)) frame[used++] = frame[i++];
            break;
        }
    }
}

void USART1_IRQHandler(void)
{
    uint32_t flags = USART1->ISR;
    if (flags & (USART_ISR_ORE | USART_ISR_FE | USART_ISR_NE | USART_ISR_PE)) {
        if (flags & USART_ISR_RXNE) (void)USART1->RDR;
        USART1->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF | USART_ICR_PECF;
        ++rx.uart_errors;
        phase = 0;
        used = 0;
    } else if (flags & USART_ISR_RXNE) {
        consume((uint8_t)USART1->RDR);
    }
}

void track_rx_start(void)
{
    NVIC_DisableIRQ(USART1_IRQn);
    USART1->RQR = USART_RQR_RXFRQ;
    USART1->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF | USART_ICR_PECF;
    used = 0;
    phase = 0;
    NVIC_ClearPendingIRQ(USART1_IRQn);
    USART1->CR3 |= USART_CR3_EIE;
    USART1->CR1 |= USART_CR1_RXNEIE;
    NVIC_EnableIRQ(USART1_IRQn);
}

TrackRx track_rx_read(void)
{
    NVIC_DisableIRQ(USART1_IRQn);
    TrackRx copy = rx;
    NVIC_EnableIRQ(USART1_IRQn);
    return copy;
}

