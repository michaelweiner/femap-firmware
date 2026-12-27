#include "tone.h"

#define VOICE_EN_Pin GPIO_PIN_2
#define VOICE_EN_GPIO_Port GPIOB

// samples generated with:
// ./pwm_sine.py -p 400e3 425 -w 4096 --plot -c -nt --scale 0.3
const uint16_t samples_dialtone[] = {
    2048, 2056, 2064, 2072, 2080, 2089, 2097, 2105, 2113, 2121, 2129, 2138,
    2146, 2154, 2162, 2170, 2179, 2187, 2195, 2203, 2211, 2219, 2227, 2235,
    2244, 2252, 2260, 2268, 2276, 2284, 2292, 2300, 2308, 2316, 2324, 2332,
    2340, 2348, 2356, 2364, 2372, 2380, 2388, 2395, 2403, 2411, 2419, 2427,
    2435, 2442, 2450, 2458, 2466, 2473, 2481, 2489, 2496, 2504, 2512, 2519,
    2527, 2534, 2542, 2549, 2557, 2564, 2572, 2579, 2586, 2594, 2601, 2608,
    2616, 2623, 2630, 2637, 2645, 2652, 2659, 2666, 2673, 2680, 2687, 2694,
    2701, 2708, 2715, 2722, 2729, 2736, 2742, 2749, 2756, 2762, 2769, 2776,
    2782, 2789, 2795, 2802, 2808, 2815, 2821, 2828, 2834, 2840, 2846, 2853,
    2859, 2865, 2871, 2877, 2883, 2889, 2895, 2901, 2907, 2913, 2919, 2924,
    2930, 2936, 2941, 2947, 2953, 2958, 2964, 2969, 2974, 2980, 2985, 2990,
    2996, 3001, 3006, 3011, 3016, 3021, 3026, 3031, 3036, 3041, 3046, 3050,
    3055, 3060, 3064, 3069, 3074, 3078, 3083, 3087, 3091, 3096, 3100, 3104,
    3108, 3112, 3116, 3120, 3124, 3128, 3132, 3136, 3140, 3144, 3147, 3151,
    3154, 3158, 3162, 3165, 3168, 3172, 3175, 3178, 3181, 3185, 3188, 3191,
    3194, 3197, 3199, 3202, 3205, 3208, 3210, 3213, 3216, 3218, 3221, 3223,
    3225, 3228, 3230, 3232, 3234, 3236, 3238, 3240, 3242, 3244, 3246, 3248,
    3250, 3251, 3253, 3255, 3256, 3257, 3259, 3260, 3262, 3263, 3264, 3265,
    3266, 3267, 3268, 3269, 3270, 3271, 3271, 3272, 3273, 3273, 3274, 3274,
    3275, 3275, 3276, 3276, 3276, 3276, 3276, 3276, 3276, 3276, 3276, 3276,
    3276, 3275, 3275, 3275, 3274, 3274, 3273, 3273, 3272, 3271, 3270, 3270,
    3269, 3268, 3267, 3266, 3265, 3263, 3262, 3261, 3260, 3258, 3257, 3255,
    3254, 3252, 3250, 3249, 3247, 3245, 3243, 3241, 3239, 3237, 3235, 3233,
    3231, 3229, 3227, 3224, 3222, 3219, 3217, 3214, 3212, 3209, 3206, 3204,
    3201, 3198, 3195, 3192, 3189, 3186, 3183, 3180, 3177, 3173, 3170, 3167,
    3163, 3160, 3156, 3153, 3149, 3145, 3142, 3138, 3134, 3130, 3126, 3122,
    3118, 3114, 3110, 3106, 3102, 3098, 3093, 3089, 3085, 3080, 3076, 3071,
    3067, 3062, 3058, 3053, 3048, 3043, 3038, 3034, 3029, 3024, 3019, 3014,
    3009, 3003, 2998, 2993, 2988, 2982, 2977, 2972, 2966, 2961, 2955, 2950,
    2944, 2939, 2933, 2927, 2921, 2916, 2910, 2904, 2898, 2892, 2886, 2880,
    2874, 2868, 2862, 2856, 2850, 2843, 2837, 2831, 2824, 2818, 2812, 2805,
    2799, 2792, 2786, 2779, 2772, 2766, 2759, 2752, 2746, 2739, 2732, 2725,
    2718, 2712, 2705, 2698, 2691, 2684, 2677, 2670, 2662, 2655, 2648, 2641,
    2634, 2627, 2619, 2612, 2605, 2597, 2590, 2583, 2575, 2568, 2561, 2553,
    2546, 2538, 2531, 2523, 2515, 2508, 2500, 2493, 2485, 2477, 2469, 2462,
    2454, 2446, 2439, 2431, 2423, 2415, 2407, 2399, 2392, 2384, 2376, 2368,
    2360, 2352, 2344, 2336, 2328, 2320, 2312, 2304, 2296, 2288, 2280, 2272,
    2264, 2256, 2248, 2240, 2231, 2223, 2215, 2207, 2199, 2191, 2183, 2174,
    2166, 2158, 2150, 2142, 2134, 2125, 2117, 2109, 2101, 2093, 2084, 2076,
    2068, 2060, 2052, 2043, 2035, 2027, 2019, 2011, 2002, 1994, 1986, 1978,
    1970, 1961, 1953, 1945, 1937, 1929, 1921, 1912, 1904, 1896, 1888, 1880,
    1872, 1864, 1855, 1847, 1839, 1831, 1823, 1815, 1807, 1799, 1791, 1783,
    1775, 1767, 1759, 1751, 1743, 1735, 1727, 1719, 1711, 1703, 1696, 1688,
    1680, 1672, 1664, 1656, 1649, 1641, 1633, 1626, 1618, 1610, 1602, 1595,
    1587, 1580, 1572, 1564, 1557, 1549, 1542, 1534, 1527, 1520, 1512, 1505,
    1498, 1490, 1483, 1476, 1468, 1461, 1454, 1447, 1440, 1433, 1425, 1418,
    1411, 1404, 1397, 1390, 1383, 1377, 1370, 1363, 1356, 1349, 1343, 1336,
    1329, 1323, 1316, 1309, 1303, 1296, 1290, 1283, 1277, 1271, 1264, 1258,
    1252, 1245, 1239, 1233, 1227, 1221, 1215, 1209, 1203, 1197, 1191, 1185,
    1179, 1174, 1168, 1162, 1156, 1151, 1145, 1140, 1134, 1129, 1123, 1118,
    1113, 1107, 1102, 1097, 1092, 1086, 1081, 1076, 1071, 1066, 1061, 1057,
    1052, 1047, 1042, 1037, 1033, 1028, 1024, 1019, 1015, 1010, 1006, 1002,
    997,  993,  989,  985,  981,  977,  973,  969,  965,  961,  957,  953,
    950,  946,  942,  939,  935,  932,  928,  925,  922,  918,  915,  912,
    909,  906,  903,  900,  897,  894,  891,  889,  886,  883,  881,  878,
    876,  873,  871,  868,  866,  864,  862,  860,  858,  856,  854,  852,
    850,  848,  846,  845,  843,  841,  840,  838,  837,  835,  834,  833,
    832,  830,  829,  828,  827,  826,  825,  825,  824,  823,  822,  822,
    821,  821,  820,  820,  820,  819,  819,  819,  819,  819,  819,  819,
    819,  819,  819,  819,  820,  820,  821,  821,  822,  822,  823,  824,
    824,  825,  826,  827,  828,  829,  830,  831,  832,  833,  835,  836,
    838,  839,  840,  842,  844,  845,  847,  849,  851,  853,  855,  857,
    859,  861,  863,  865,  867,  870,  872,  874,  877,  879,  882,  885,
    887,  890,  893,  896,  898,  901,  904,  907,  910,  914,  917,  920,
    923,  927,  930,  933,  937,  941,  944,  948,  951,  955,  959,  963,
    967,  971,  975,  979,  983,  987,  991,  995,  999,  1004, 1008, 1012,
    1017, 1021, 1026, 1031, 1035, 1040, 1045, 1049, 1054, 1059, 1064, 1069,
    1074, 1079, 1084, 1089, 1094, 1099, 1105, 1110, 1115, 1121, 1126, 1131,
    1137, 1142, 1148, 1154, 1159, 1165, 1171, 1176, 1182, 1188, 1194, 1200,
    1206, 1212, 1218, 1224, 1230, 1236, 1242, 1249, 1255, 1261, 1267, 1274,
    1280, 1287, 1293, 1300, 1306, 1313, 1319, 1326, 1333, 1339, 1346, 1353,
    1359, 1366, 1373, 1380, 1387, 1394, 1401, 1408, 1415, 1422, 1429, 1436,
    1443, 1450, 1458, 1465, 1472, 1479, 1487, 1494, 1501, 1509, 1516, 1523,
    1531, 1538, 1546, 1553, 1561, 1568, 1576, 1583, 1591, 1599, 1606, 1614,
    1622, 1629, 1637, 1645, 1653, 1660, 1668, 1676, 1684, 1692, 1700, 1707,
    1715, 1723, 1731, 1739, 1747, 1755, 1763, 1771, 1779, 1787, 1795, 1803,
    1811, 1819, 1827, 1835, 1843, 1851, 1860, 1868, 1876, 1884, 1892, 1900,
    1908, 1916, 1925, 1933, 1941, 1949, 1957, 1966, 1974, 1982, 1990, 1998,
    2006, 2015, 2023, 2031, 2039};

static TIM_HandleTypeDef *s_htim_dutycycle = NULL, *s_htim_dac = NULL;
static DAC_HandleTypeDef *s_hdac = NULL;
static OPAMP_HandleTypeDef *s_hopamp = NULL;

void init_dialtone(TIM_HandleTypeDef *htim_dutycycle,
                   TIM_HandleTypeDef *htim_dac, DAC_HandleTypeDef *hdac,
                   OPAMP_HandleTypeDef *hopamp)
{
    s_htim_dutycycle = htim_dutycycle;
    s_htim_dac = htim_dac;
    s_hdac = hdac;
    s_hopamp = hopamp;
}

void start_dialtone(enum dialtone_t type)
{
    HAL_TIM_PWM_Start(s_htim_dutycycle, TIM_CHANNEL_1);
    switch (type)
    {
    case DIALTONE_DEFAULT:
        s_htim_dutycycle->Instance->ARR = 1;
        s_htim_dutycycle->Instance->CCR1 = 2;
        break;
    case DIALTONE_GASSENBESETZTTON:
        s_htim_dutycycle->Instance->ARR = 479;
        s_htim_dutycycle->Instance->CCR1 = 239;
        break;
    default:
        HAL_TIM_PWM_Stop(s_htim_dutycycle, TIM_CHANNEL_1);
        return;
    }

    s_htim_dutycycle->Instance->CR1 &= ~TIM_CR1_CEN;
    s_htim_dutycycle->Instance->CNT = s_htim_dutycycle->Instance->ARR - 1;
    HAL_GPIO_WritePin(VOICE_EN_GPIO_Port, VOICE_EN_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
    HAL_TIM_PWM_Start(s_htim_dac, TIM_CHANNEL_1);
    HAL_DAC_Start_DMA(s_hdac, DAC_CHANNEL_1, (uint32_t *)samples_dialtone,
                      sizeof(samples_dialtone) / sizeof(samples_dialtone[0]),
                      DAC_ALIGN_12B_R);
    HAL_Delay(5);
    s_htim_dutycycle->Instance->CR1 |= TIM_CR1_CEN;
    HAL_OPAMP_Start(s_hopamp);
    HAL_GPIO_WritePin(VOICE_EN_GPIO_Port, VOICE_EN_Pin, GPIO_PIN_SET);
}

void stop_dialtone()
{
    HAL_OPAMP_Stop(s_hopamp);
    HAL_DAC_Stop_DMA(s_hdac, DAC_CHANNEL_1);
    HAL_TIM_PWM_Stop(s_htim_dac, TIM_CHANNEL_1);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(VOICE_EN_GPIO_Port, VOICE_EN_Pin, GPIO_PIN_RESET);
}

/*
 * Dial clicks: while the rotary dial runs back, the DAC output is stepped
 * between mid-scale and mid-scale + DIALCLICK_STEP following the NSI contact.
 * Each step is heard as a click in the handset, like on a real line.
 *
 * DAC1 is normally triggered by TIM4 (gated by TIM3), so for click mode the
 * channel is reconfigured without trigger, which makes DHR writes take effect
 * immediately. stop_dialclick() restores the TIM4 trigger for the dial tone
 * and easteregg paths.
 */
static void dac_set_trigger(uint32_t trigger)
{
    DAC_ChannelConfTypeDef sConfig = {0};

    sConfig.DAC_SampleAndHold = DAC_SAMPLEANDHOLD_DISABLE;
    sConfig.DAC_Trigger = trigger;
    sConfig.DAC_OutputBuffer = DAC_OUTPUTBUFFER_ENABLE;
    sConfig.DAC_ConnectOnChipPeripheral = DAC_CHIPCONNECT_DISABLE;
    sConfig.DAC_UserTrimming = DAC_TRIMMING_FACTORY;
    HAL_DAC_ConfigChannel(s_hdac, &sConfig, DAC_CHANNEL_1);
}

void start_dialclick(void)
{
    dac_set_trigger(DAC_TRIGGER_NONE);
    HAL_DAC_SetValue(s_hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, DIALCLICK_MID);
    HAL_DAC_Start(s_hdac, DAC_CHANNEL_1);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
    HAL_Delay(1);
    HAL_OPAMP_Start(s_hopamp);
    HAL_GPIO_WritePin(VOICE_EN_GPIO_Port, VOICE_EN_Pin, GPIO_PIN_SET);
}

void dialclick_set(int open)
{
    HAL_DAC_SetValue(s_hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R,
                     open ? (DIALCLICK_MID + DIALCLICK_STEP) : DIALCLICK_MID);
}

void stop_dialclick(void)
{
    HAL_DAC_SetValue(s_hdac, DAC_CHANNEL_1, DAC_ALIGN_12B_R, DIALCLICK_MID);
    HAL_OPAMP_Stop(s_hopamp);
    HAL_DAC_Stop(s_hdac, DAC_CHANNEL_1);
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(VOICE_EN_GPIO_Port, VOICE_EN_Pin, GPIO_PIN_RESET);
    dac_set_trigger(DAC_TRIGGER_T4_TRGO);
}
