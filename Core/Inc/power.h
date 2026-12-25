#ifndef POWER_H
#define POWER_H

#include "stm32l4xx_hal.h"

typedef enum
{
    POWER_CHARGER_NONE = 0, /* no charger IC responds on the bus */
    POWER_CHARGER_BQ25640,
    POWER_CHARGER_UNKNOWN, /* a device ACKs, but fails the identity checks */
} power_charger_t;

void power_init(I2C_HandleTypeDef *hi2c);
power_charger_t power_get_charger(void);
const char *power_charger_name(power_charger_t charger);

#endif /* POWER_H */
