/* bsp/board/board.h */

#ifndef BOARD_BOARD_H
#define BOARD_BOARD_H

/* Blue Pill: what depends on the board and its wiring, not on the chip. */

#define CONFIG_HSE_FREQ_HZ 8000000UL  /* 8 MHz crystal */
#define CONFIG_SYSCLK_HZ   72000000UL /* 72 MHz */

/* AFIO_MAPR remaps: value = field value; a missing line keeps the default pins. */
/* #define CONFIG_STM32_SPI1_REMAP   1 */ /* NSS PA15, SCK PB3, MISO PB4, MOSI PB5 */
/* #define CONFIG_STM32_I2C1_REMAP   1 */ /* SCL PB8, SDA PB9 */
/* #define CONFIG_STM32_USART1_REMAP 1 */ /* TX PB6, RX PB7 */
/* #define CONFIG_STM32_TIM1_REMAP   1 */ /* BKIN PA6, CH1N PA7, CH2N PB0, CH3N PB1 */
/* #define CONFIG_STM32_TIM2_REMAP   1 */ /* 1: CH1 PA15 CH2 PB3; 2: CH3 PB10 CH4 PB11; 3: both */
/* #define CONFIG_STM32_TIM3_REMAP   2 */ /* CH1 PB4, CH2 PB5 */
/* #define CONFIG_STM32_CAN_REMAP    2 */ /* RX PB8, TX PB9 */
/* #define CONFIG_STM32_SWJ_CFG      2 */ /* 0 JTAG+SWD, 1 without NJTRST, 2 SWD only (default) */

/* PC13, active low; starts off. Pass it to the chip/gpio.h functions. */
#define BOARD_LED                                                                      \
    (GPIO_CFG_OUTPUT | GPIO_CFG_CNF_OUTPP | GPIO_CFG_MODE_2MHZ | GPIO_CFG_OUTPUT_SET | \
     GPIO_CFG_PORTC | GPIO_CFG_PIN13)

/* Balancing robot PCB v3: two A4988 drivers. STEP1 is TIM2_CH1 (PA0) and STEP2 is TIM3_CH1 (PA6),
 * both configured by tim_oc_config(). */

/* Common enable, active low; starts off. The PCB pulls it low, so the motors are powered from
 * reset until this pin is configured: do it first. */
#define BOARD_MOTOR_EN                                                                 \
    (GPIO_CFG_OUTPUT | GPIO_CFG_CNF_OUTPP | GPIO_CFG_MODE_2MHZ | GPIO_CFG_OUTPUT_SET | \
     GPIO_CFG_PORTA | GPIO_CFG_PIN7)

/* Common A4988 RESET, active low; starts released. */
#define BOARD_MOTOR_RST                                                                \
    (GPIO_CFG_OUTPUT | GPIO_CFG_CNF_OUTPP | GPIO_CFG_MODE_2MHZ | GPIO_CFG_OUTPUT_SET | \
     GPIO_CFG_PORTA | GPIO_CFG_PIN5)

/* Direction: 1 left, 2 right. */
#define BOARD_MOTOR_DIR1                                                                 \
    (GPIO_CFG_OUTPUT | GPIO_CFG_CNF_OUTPP | GPIO_CFG_MODE_2MHZ | GPIO_CFG_OUTPUT_CLEAR | \
     GPIO_CFG_PORTA | GPIO_CFG_PIN1)
#define BOARD_MOTOR_DIR2                                                                 \
    (GPIO_CFG_OUTPUT | GPIO_CFG_CNF_OUTPP | GPIO_CFG_MODE_2MHZ | GPIO_CFG_OUTPUT_CLEAR | \
     GPIO_CFG_PORTB | GPIO_CFG_PIN1)

/* Microstep select of both drivers; MS1 = 1, MS2 = 1, MS3 = 0 gives 1/8 step. */
#define BOARD_MOTOR_MS1                                                                \
    (GPIO_CFG_OUTPUT | GPIO_CFG_CNF_OUTPP | GPIO_CFG_MODE_2MHZ | GPIO_CFG_OUTPUT_SET | \
     GPIO_CFG_PORTB | GPIO_CFG_PIN13)
#define BOARD_MOTOR_MS2                                                                \
    (GPIO_CFG_OUTPUT | GPIO_CFG_CNF_OUTPP | GPIO_CFG_MODE_2MHZ | GPIO_CFG_OUTPUT_SET | \
     GPIO_CFG_PORTB | GPIO_CFG_PIN14)
#define BOARD_MOTOR_MS3                                                                  \
    (GPIO_CFG_OUTPUT | GPIO_CFG_CNF_OUTPP | GPIO_CFG_MODE_2MHZ | GPIO_CFG_OUTPUT_CLEAR | \
     GPIO_CFG_PORTB | GPIO_CFG_PIN12)

#endif /* BOARD_BOARD_H */
