#ifndef TONE_H
#define TONE_H

#include "stm32l4xx_hal.h"
#include "stm32l4xx_hal_dac.h"
#include "stm32l4xx_hal_opamp.h"
#include "stm32l4xx_hal_tim.h"

enum dialtone_t
{
    DIALTONE_DEFAULT,
    DIALTONE_GASSENBESETZTTON
};
void init_dialtone(TIM_HandleTypeDef *htim_dutycycle,
                   TIM_HandleTypeDef *htim_dac, DAC_HandleTypeDef *hdac,
                   OPAMP_HandleTypeDef *hopamp);
void start_dialtone(enum dialtone_t type);
void stop_dialtone(void);

/* dial click levels (12 bit, 3.3 V Vref): 124 counts ~ 100 mV */
#define DIALCLICK_MID 2048u
#define DIALCLICK_STEP 124u
void start_dialclick(void);
void dialclick_set(int open);
void stop_dialclick(void);
#endif /* TONE_H */
