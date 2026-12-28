#include "bt_hfp.h"
#include "main.h"
#include "uart_debug.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define UART_BUFFER_SIZE 256
/* max. time to wait for queued relay bytes before sending an own command */
#define BT_SEND_RELAY_WAIT_MS 20U

/*
 * BT module startup sequence timing, determined on hardware with a warm reset
 * (phone connected before): lowest value passing + >= 200 ms margin, each
 * confirmed with 20 resets. Shorter values make the module's first connect
 * attempt start too early, which the phone rejects; the retry comes ~5 s later.
 */
#ifndef BT_INIT_PWR_MS
#define BT_INIT_PWR_MS 1075U /* power on, module held in reset (fail: 750) */
#endif
#ifndef BT_INIT_RESET_MS
#define BT_INIT_RESET_MS 1700U /* reset released, before EN (fail: 1375) */
#endif
#ifndef BT_INIT_EN_MS
#define BT_INIT_EN_MS 1325U /* EN pulse width (fail: 1000) */
#endif
/*
 * max. wait for the reconnect to the paired device after the EN pulse. The
 * first connect attempt starts ~0.8 s after EN and took up to 3.15 s. In ~3%
 * of warm resets the phone rejects the first attempt; that is deliberately not
 * waited for (busy tone), the module's own retry (AT+AUTOCONN) connects ~5 s
 * later and the next off-hook gives the dial tone.
 */
#ifndef BT_INIT_CONNECT_TIMEOUT_MS
#define BT_INIT_CONNECT_TIMEOUT_MS 4500U
#endif

static volatile uint8_t uart_buffer[UART_BUFFER_SIZE];
static volatile uint8_t uart_response[UART_BUFFER_SIZE];
static volatile uint8_t uart_response_ready = 0;
static volatile size_t uart_buffer_pos = 0;
static uint8_t dummy_buffer[10];
static uint8_t uart_response_nv[UART_BUFFER_SIZE];

static enum hfpstat_t hfpstat = HFPSTAT_UNSUPPORTED;
static enum hfpaudio_t hfpaudio = HFPAUDIO_DISCONNECTED;
static int audio_changed = 0;

static UART_HandleTypeDef *s_huart_at = NULL;
static UART_HandleTypeDef *s_huart_relay = NULL;

/* set while an own AT command is sent, relayed bytes are dropped meanwhile */
static volatile int relay_suspended = 0;

/* statistics, readable via GDB and printed by bt_hfp_print_stats() */
static volatile uint32_t relay_rx_count = 0;
static volatile uint32_t relay_drop_count = 0;
static volatile uint32_t uart_err_count = 0;

/* ------------------------------------------------------------------ */
/* Internal helpers                                                     */
/* ------------------------------------------------------------------ */

static size_t strcpy_v(uint8_t *psz_dest, const volatile uint8_t *psz_src,
                       size_t max)
{
    size_t ui = 0;
    while (ui < max)
    {
        psz_dest[ui] = psz_src[ui];
        if (psz_src[ui] == '\0')
        {
            break;
        }
        ++ui;
    }
    if (ui == max)
    {
        psz_dest[0] = '\0';
        ui = 0;
    }
    return ui;
}

/* ------------------------------------------------------------------ */
/* ISR callbacks                                                        */
/* ------------------------------------------------------------------ */

static void UART_RxISR_AT(UART_HandleTypeDef *huart)
{
    uint16_t uhdata;
    uint8_t uart_byte;

    uhdata = (uint16_t)READ_REG(huart->Instance->RDR);
    uart_byte = (uint8_t)(uhdata & 0xff);

    /* a corrupted byte (e.g. glitch while the module is in reset) would
     * prefix the next line and make it unparsable, so drop the line */
    if (huart->ErrorCode &
        (HAL_UART_ERROR_PE | HAL_UART_ERROR_FE | HAL_UART_ERROR_NE))
    {
        uart_buffer_pos = 0;
        return;
    }

    if (uart_byte == '\r')
    {
        /* do nothing */
    }
    else if (uart_byte == '\n')
    {
        if (uart_buffer_pos > 0)
        {
            for (size_t i = 0; i < uart_buffer_pos; ++i)
            {
                uart_response[i] = uart_buffer[i];
            }
            uart_response[uart_buffer_pos] = '\0';
            uart_response_ready = 1;
        }
        uart_buffer_pos = 0;
    }
    else if (uart_buffer_pos < sizeof(uart_buffer))
    {
        uart_buffer[uart_buffer_pos++] = uart_byte;
    }
    else /* overflow, discard the line */
    {
        uart_buffer_pos = 0;
    }
}

static void UART_RxISR_Relay(UART_HandleTypeDef *huart)
{
    /* always read RDR to clear RXNE */
    uint16_t uhdata = (uint16_t)READ_REG(huart->Instance->RDR);

    /*
     * HAL sets ErrorCode before calling RxISR, so a byte received with
     * parity, framing or noise error is detected here. Such bytes are most
     * likely caused by interference on an open RX line and must not reach the
     * BT module, as they would corrupt its AT line buffer.
     */
    if (relay_suspended ||
        (huart->ErrorCode &
         (HAL_UART_ERROR_PE | HAL_UART_ERROR_FE | HAL_UART_ERROR_NE)))
    {
        ++relay_drop_count;
        return;
    }
    ++relay_rx_count;
    uart_debug_relay_to_bt((uint8_t)(uhdata & 0xff));
}

static void restart_rx(UART_HandleTypeDef *huart,
                       void (*rx_isr)(UART_HandleTypeDef *))
{
    /* discard errors and data latched while reception was not running */
    __HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_PEF | UART_CLEAR_FEF |
                                     UART_CLEAR_NEF | UART_CLEAR_OREF);
    __HAL_UART_SEND_REQ(huart, UART_RXDATA_FLUSH_REQUEST);
    HAL_UART_Receive_IT(huart, dummy_buffer, sizeof(dummy_buffer));
    huart->RxISR = rx_isr;
}

/*
 * Overrun is a blocking error for HAL: reception has been stopped
 * (UART_EndRxTransfer) before this callback is called, so it has to be
 * restarted here. Other errors (PE, FE, NE) are non-blocking.
 */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    ++uart_err_count;
    if ((huart->ErrorCode & HAL_UART_ERROR_ORE) == 0U)
    {
        return;
    }
    if (huart == s_huart_at)
    {
        uart_buffer_pos = 0;
        restart_rx(huart, UART_RxISR_AT);
    }
    else if (huart == s_huart_relay)
    {
        restart_rx(huart, UART_RxISR_Relay);
    }
}

/* ------------------------------------------------------------------ */
/* Public API                                                           */
/* ------------------------------------------------------------------ */

/* delay while processing (and logging) lines received from the BT module */
static void delay_process(uint32_t ms)
{
    uint32_t start = HAL_GetTick();
    while ((HAL_GetTick() - start) < ms)
    {
        bt_hfp_process();
    }
}

void bt_hfp_init(UART_HandleTypeDef *huart_at, UART_HandleTypeDef *huart_relay)
{
    s_huart_at = huart_at;
    s_huart_relay = huart_relay;

    /* receive (and log) everything the module sends during startup */
    restart_rx(huart_at, UART_RxISR_AT);

    HAL_GPIO_WritePin(BT_PWR_GPIO_Port, BT_PWR_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(BT_RESET_GPIO_Port, BT_RESET_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(BT_EN_GPIO_Port, BT_EN_Pin, GPIO_PIN_RESET);
    delay_process(BT_INIT_PWR_MS);
    HAL_GPIO_WritePin(BT_RESET_GPIO_Port, BT_RESET_Pin, GPIO_PIN_SET);
    delay_process(BT_INIT_RESET_MS);
    HAL_GPIO_WritePin(BT_EN_GPIO_Port, BT_EN_Pin, GPIO_PIN_SET);
    delay_process(BT_INIT_EN_MS);
    HAL_GPIO_WritePin(BT_EN_GPIO_Port, BT_EN_Pin, GPIO_PIN_RESET);

    restart_rx(huart_relay, UART_RxISR_Relay);

    /* errors caused by the module startup are logged, but not counted */
    iprintf("(%08" PRIu32 ") bt init", HAL_GetTick());
    bt_hfp_print_stats();
    iprintf("\n");
    relay_rx_count = 0;
    relay_drop_count = 0;
    uart_err_count = 0;

    /* wait for the reconnect, so that the phone FSM starts with valid state */
    uint32_t start = HAL_GetTick();
    while ((hfpstat < HFPSTAT_CONNECTED) &&
           ((HAL_GetTick() - start) < BT_INIT_CONNECT_TIMEOUT_MS))
    {
        bt_hfp_process();
    }
    iprintf("(%08" PRIu32 ") bt connect %s after %" PRIu32 " ms\n",
            HAL_GetTick(), (hfpstat >= HFPSTAT_CONNECTED) ? "ok" : "timeout",
            HAL_GetTick() - start);
}

void bt_hfp_process(void)
{
    audio_changed = 0;
    if (uart_response_ready != 1)
    {
        return;
    }
    uart_response_ready = 0;

    size_t response_len =
        strcpy_v(uart_response_nv, uart_response, UART_BUFFER_SIZE);
    response_len = (response_len < UART_BUFFER_SIZE) ? response_len : 0;
    iprintf("(%08" PRIu32 ") recv='%s' (%u)\n", HAL_GetTick(), uart_response_nv,
            response_len);

    if ((response_len > 9) && (!memcmp(uart_response_nv, "+HFPSTAT=", 9)))
    {
        hfpstat = atoi((char *)&uart_response_nv[9]);
    }
    else if ((response_len > 10) &&
             (!memcmp(uart_response_nv, "+HFPAUDIO=", 10)))
    {
        enum hfpaudio_t new_audio = atoi((char *)&uart_response_nv[10]);
        if (new_audio != hfpaudio)
        {
            hfpaudio = new_audio;
            audio_changed = 1;
        }
    }
    iprintf("(%08" PRIu32 ") s=%u,a=%u\r\n", HAL_GetTick(), hfpstat, hfpaudio);
}

HAL_StatusTypeDef bt_hfp_send(const char *cmd)
{
    static const uint8_t crlf[] = "\r\n";
    HAL_StatusTypeDef status;
    uint32_t start = HAL_GetTick();

    /* keep relayed bytes from getting mixed into the command */
    relay_suspended = 1;
    while (!uart_debug_relay_idle() &&
           ((HAL_GetTick() - start) < BT_SEND_RELAY_WAIT_MS))
    {
    }

    /* leading CRLF terminates any partial line left in the module */
    status = HAL_UART_Transmit(s_huart_at, crlf, sizeof(crlf) - 1, 100);
    if (status == HAL_OK)
    {
        status = HAL_UART_Transmit(s_huart_at, (const uint8_t *)cmd,
                                   strlen(cmd), 100);
    }
    relay_suspended = 0;

    if (status != HAL_OK)
    {
        iprintf("(%08" PRIu32 ") send failed (%d)\n", HAL_GetTick(),
                (int)status);
    }
    return status;
}

void bt_hfp_print_stats(void)
{
    iprintf(
        " rx=%" PRIu32 " drop=%" PRIu32 " err=%" PRIu32 " dbg_drop=%" PRIu32,
        relay_rx_count, relay_drop_count, uart_err_count, uart_debug_dropped());
}

int bt_hfp_uart_done(void)
{
    return (uart_buffer_pos == 0) && (uart_response_ready == 0);
}

enum hfpstat_t bt_hfp_get_stat(void) { return hfpstat; }

enum hfpaudio_t bt_hfp_get_audio(void) { return hfpaudio; }

int bt_hfp_audio_changed(void) { return audio_changed; }
