#include "power.h"

#include <stdbool.h>
#include <stdio.h>

#define I2C_TIMEOUT_MS 10
#define I2C_READY_TRIALS 3

/* Filler for read buffers, so a failed read can never pass as valid data */
#define READ_FILLER 0xA5

/* BQ25640 (datasheet SLVSIK1) */
#define BQ25640_ADDR 0x6B
#define BQ25640_REG_VREG 0x04 /* 16 bit, little endian */
#define BQ25640_REG_PART_INFO 0x4D
#define BQ25640_PART_INFO 0x00
/* VREG: bits 15:12 and 2:0 reserved (read 0), bits 11:3 VREG.
 * Writes are clamped to 3500..4800 mV, so a real device always reads back in
 * range. */
#define BQ25640_VREG_RESERVED_MASK 0xF007
#define BQ25640_VREG_SHIFT 3
#define BQ25640_VREG_MIN 0x15E
#define BQ25640_VREG_MAX 0x1E0

typedef enum
{
    PROBE_ABSENT,   /* address not acknowledged */
    PROBE_MISMATCH, /* address acknowledged, but identity checks failed */
    PROBE_MATCH,
} probe_result_t;

static I2C_HandleTypeDef *power_hi2c;
static power_charger_t power_charger = POWER_CHARGER_NONE;

static HAL_StatusTypeDef reg_read(uint8_t addr, uint8_t reg, uint8_t *buf,
                                  uint16_t len)
{
    for (uint16_t i = 0; i < len; ++i)
    {
        buf[i] = READ_FILLER;
    }
    return HAL_I2C_Mem_Read(power_hi2c, addr << 1, reg, I2C_MEMADD_SIZE_8BIT,
                            buf, len, I2C_TIMEOUT_MS);
}

/*
 * A plain 0x00 from the part information register is not conclusive on its
 * own. Therefore:
 *  1. The address must be ACKed. An absent chip NACKs; SDA or SCL stuck low
 *     make the HAL report arbitration loss, busy or timeout.
 *  2. The part information read must succeed and return 0x00.
 *  3. VREG must have its reserved bits cleared and a value in the clamped
 *     range. This rejects a device that reads back all zeros or all ones.
 */
static probe_result_t bq25640_probe(void)
{
    uint8_t buf[2];

    if (HAL_I2C_IsDeviceReady(power_hi2c, BQ25640_ADDR << 1, I2C_READY_TRIALS,
                              I2C_TIMEOUT_MS) != HAL_OK)
    {
        return PROBE_ABSENT;
    }

    if (reg_read(BQ25640_ADDR, BQ25640_REG_PART_INFO, buf, 1) != HAL_OK)
    {
        iprintf("bq25640: part info read failed (err=%lx)\n",
                (unsigned long)HAL_I2C_GetError(power_hi2c));
        return PROBE_MISMATCH;
    }
    if (buf[0] != BQ25640_PART_INFO)
    {
        iprintf("bq25640: part info=%02x\n", buf[0]);
        return PROBE_MISMATCH;
    }

    if (reg_read(BQ25640_ADDR, BQ25640_REG_VREG, buf, 2) != HAL_OK)
    {
        iprintf("bq25640: vreg read failed (err=%lx)\n",
                (unsigned long)HAL_I2C_GetError(power_hi2c));
        return PROBE_MISMATCH;
    }
    uint16_t raw = (uint16_t)(buf[0] | (buf[1] << 8));
    uint16_t vreg = (raw & ~BQ25640_VREG_RESERVED_MASK) >> BQ25640_VREG_SHIFT;
    if ((raw & BQ25640_VREG_RESERVED_MASK) != 0 || vreg < BQ25640_VREG_MIN ||
        vreg > BQ25640_VREG_MAX)
    {
        iprintf("bq25640: vreg=%04x implausible\n", raw);
        return PROBE_MISMATCH;
    }

    return PROBE_MATCH;
}

static power_charger_t detect_charger(void)
{
    bool device_seen = false;

    switch (bq25640_probe())
    {
    case PROBE_MATCH:
        return POWER_CHARGER_BQ25640;
    case PROBE_MISMATCH:
        device_seen = true;
        break;
    case PROBE_ABSENT:
        break;
    }

    /* further charger variants are probed here */

    return device_seen ? POWER_CHARGER_UNKNOWN : POWER_CHARGER_NONE;
}

void power_init(I2C_HandleTypeDef *hi2c)
{
    power_hi2c = hi2c;
    power_charger = detect_charger();
    iprintf("charger=%s\n", power_charger_name(power_charger));
}

power_charger_t power_get_charger(void) { return power_charger; }

const char *power_charger_name(power_charger_t charger)
{
    switch (charger)
    {
    case POWER_CHARGER_NONE:
        return "none";
    case POWER_CHARGER_BQ25640:
        return "BQ25640";
    case POWER_CHARGER_UNKNOWN:
        return "unknown";
    }
    return "?";
}
