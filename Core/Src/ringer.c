#include "stm32l4xx_hal.h"
#include "stm32l4xx_hal_tim.h"

// sample value generated with:
// ./stm32_tim18_sine.py --offset 0 --scale 0.99 --clk 16e6 --arr 1600 --mode CENTER_PWM_2 --twoout 25
// N = 200
static const uint16_t pwm_25hz_pos[] = {
    1575, 1525, 1476, 1426, 1377, 1328, 1279, 1230, 1182, 1134, 1087, 1040,  994,  948,  903,  859,
     815,  772,  730,  689,  649,  610,  571,  534,  498,  462,  428,  396,  364,  333,  304,  276,
     249,  224,  200,  178,  156,  137,  118,  101,   86,   72,   60,   49,   40,   32,   26,   21,
      18,   16,   16,   18,   21,   26,   32,   40,   49,   60,   72,   86,  101,  118,  137,  156,
     178,  200,  224,  249,  276,  304,  333,  364,  396,  428,  462,  498,  534,  571,  610,  649,
     689,  730,  772,  815,  859,  903,  948,  994, 1040, 1087, 1134, 1182, 1230, 1279, 1328, 1377,
    1426, 1476, 1525, 1575, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600,
    1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600,
    1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600,
    1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600,
    1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600,
    1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600,
    1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600,
};
// N = 200
static const uint16_t pwm_25hz_neg[] = {
    1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600,
    1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600,
    1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600,
    1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600,
    1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600,
    1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600, 1600,
    1600, 1600, 1600, 1600, 1575, 1525, 1476, 1426, 1377, 1328, 1279, 1230, 1182, 1134, 1087, 1040,
     994,  948,  903,  859,  815,  772,  730,  689,  649,  610,  571,  534,  498,  462,  428,  396,
     364,  333,  304,  276,  249,  224,  200,  178,  156,  137,  118,  101,   86,   72,   60,   49,
      40,   32,   26,   21,   18,   16,   16,   18,   21,   26,   32,   40,   49,   60,   72,   86,
     101,  118,  137,  156,  178,  200,  224,  249,  276,  304,  333,  364,  396,  428,  462,  498,
     534,  571,  610,  649,  689,  730,  772,  815,  859,  903,  948,  994, 1040, 1087, 1134, 1182,
    1230, 1279, 1328, 1377, 1426, 1476, 1525, 1575,
};



static TIM_HandleTypeDef *s_htim_dutycycle = NULL, *s_htim_pmos = NULL,
                         *s_htim_nmos = NULL;
static TIM_TypeDef *s_tim_dutycycle = NULL, *s_tim_pmos = NULL,
                   *s_tim_nmos = NULL;

void init_bell(TIM_HandleTypeDef *htim_dutycycle, TIM_HandleTypeDef *htim_pmos,
               TIM_HandleTypeDef *htim_nmos)
{
    s_htim_dutycycle = htim_dutycycle;
    s_tim_dutycycle = htim_dutycycle->Instance;
    s_htim_pmos = htim_pmos;
    s_tim_pmos = htim_pmos->Instance;
    s_htim_nmos = htim_nmos;
    s_tim_nmos = htim_nmos->Instance;

    // CC1/CC3 DMA requests on the update event (once per period with RCR=1)
    // instead of the value-dependent compare match.
    s_tim_nmos->CR2 |= TIM_CR2_CCDS;
}

void start_bell()
{
    static const size_t nmos_pwm_samples = sizeof(pwm_25hz_pos) / sizeof(pwm_25hz_pos[0]);
    uint8_t hv_retry_count = 0;

    s_tim_dutycycle->CNT = s_tim_dutycycle->ARR - 1;

    s_tim_nmos->CCR1 = s_tim_nmos->ARR+1;
    s_tim_nmos->CCR3 = s_tim_nmos->ARR+1;
    s_tim_nmos->EGR = TIM_EGR_UG;

    HAL_TIM_PWM_Start_DMA(s_htim_nmos, TIM_CHANNEL_1, (uint32_t *)pwm_25hz_pos,
                          nmos_pwm_samples);
    HAL_TIM_PWM_Start_DMA(s_htim_nmos, TIM_CHANNEL_3, (uint32_t *)pwm_25hz_neg,
                          nmos_pwm_samples);


    // Prime the DMA -> CCR preload -> CCR shadow pipeline while TIM1 is still
    // gated off: 1st UG fetches sample 0 into preload, 2nd UG makes it active
    // and fetches sample 1. Period 0 then starts with sample 0 on the pins.
    s_tim_nmos->EGR = TIM_EGR_UG;
    while (s_htim_nmos->hdma[TIM_DMA_ID_CC3]->Instance->CNDTR != nmos_pwm_samples - 1) {}  // let the DMA land
    s_tim_nmos->EGR = TIM_EGR_UG;
    HAL_TIM_PWM_Start(s_htim_pmos, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(s_htim_pmos, TIM_CHANNEL_3);
    s_tim_pmos->CCER |= TIM_CCER_CC1NE | TIM_CCER_CC3NE;

    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_SET);
    
    while (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_14) != GPIO_PIN_SET)
    {
        HAL_Delay(5);
        hv_retry_count++;
        if (hv_retry_count >= 100)
        {
            HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_RESET);
            return;
        }
    }
    HAL_Delay(10);

    HAL_TIM_PWM_Start(s_htim_dutycycle, TIM_CHANNEL_1);
}

void stop_bell()
{
    s_tim_pmos->CCER &= ~(TIM_CCER_CC1NE | TIM_CCER_CC3NE);
    s_tim_nmos->CCER &= ~(TIM_CCER_CC1E | TIM_CCER_CC3E);

    HAL_GPIO_WritePin(GPIOB, GPIO_PIN_13, GPIO_PIN_RESET);
    s_tim_dutycycle->CR1 &= ~TIM_CR1_CEN;
    HAL_TIM_PWM_Stop(s_htim_dutycycle, TIM_CHANNEL_1);
    s_tim_dutycycle->CNT = 0;

    HAL_TIM_PWM_Stop(s_htim_pmos, TIM_CHANNEL_1);
    HAL_TIM_PWM_Stop(s_htim_pmos, TIM_CHANNEL_3);
    s_tim_pmos->CNT = 0;

    HAL_TIM_PWM_Stop_DMA(s_htim_nmos, TIM_CHANNEL_1);
    HAL_TIM_PWM_Stop_DMA(s_htim_nmos, TIM_CHANNEL_3);
    s_tim_nmos->CNT = 0;
}
