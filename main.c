#include <stdint.h>

/* =====================================================================
 * CHANGE THIS ONE LINE FOR EACH DEVICE:
 *   1 = DEVICE 1 (Sender   - sends "HELLO" every 2 seconds)
 *   0 = DEVICE 2 (Receiver - beeps on startup & beeps when "HELLO" arrives)
 * ===================================================================== */
#define IS_SENDER 0

/* STM32F411 Hardware Registers */
#define RCC_CR        (*((volatile uint32_t *)0x40023800))
#define RCC_CFGR      (*((volatile uint32_t *)0x40023808))
#define RCC_AHB1ENR   (*((volatile uint32_t *)0x40023830))
#define RCC_APB1ENR   (*((volatile uint32_t *)0x40023840))
#define RCC_APB2ENR   (*((volatile uint32_t *)0x40023844))

#define GPIOA_MODER   (*((volatile uint32_t *)0x40020000))
#define GPIOA_AFRL    (*((volatile uint32_t *)0x40020020))
#define GPIOA_AFRH    (*((volatile uint32_t *)0x40020024))

#define GPIOC_MODER   (*((volatile uint32_t *)0x40020800))
#define GPIOC_ODR     (*((volatile uint32_t *)0x40020814))

#define USART2_SR     (*((volatile uint32_t *)0x40004400))
#define USART2_DR     (*((volatile uint32_t *)0x40004404))
#define USART2_BRR    (*((volatile uint32_t *)0x40004408))
#define USART2_CR1    (*((volatile uint32_t *)0x4000440C))

#define TIM1_CR1      (*((volatile uint32_t *)0x40010000))
#define TIM1_CCMR1    (*((volatile uint32_t *)0x40010018))
#define TIM1_CCER     (*((volatile uint32_t *)0x40010020))
#define TIM1_PSC      (*((volatile uint32_t *)0x40010028))
#define TIM1_ARR      (*((volatile uint32_t *)0x4001002C))
#define TIM1_CCR1     (*((volatile uint32_t *)0x40010034))
#define TIM1_BDTR     (*((volatile uint32_t *)0x40010044))

static void delay_ms(volatile uint32_t ms) {
    while (ms--) {
        for (volatile int i = 0; i < 2000; i++) __asm("nop");
    }
}

static void hc12_send_text(const char *msg) {
    while (*msg) {
        while (!(USART2_SR & (1 << 7)));
        USART2_DR = (uint8_t)(*msg++);
    }
}

static void speaker_beep(void) {
    for (int i = 0; i < 160; i++) {
        TIM1_CCR1 = 220;
        for (volatile int d = 0; d < 1200; d++);
        TIM1_CCR1 = 30;
        for (volatile int d = 0; d < 1200; d++);
    }
    TIM1_CCR1 = 128;
}

int main(void) {
    /* 0. Force exact 16 MHz internal clock (overrides CubeIDE PLL speed) */
    RCC_CR |= (1 << 0);                   // Ensure 16 MHz HSI is ON
    while (!(RCC_CR & (1 << 1)));         // Wait until HSI is ready
    RCC_CFGR = 0x00000000;                // Switch System & APB1 clock to exact 16 MHz

    /* 1. Turn on power clocks for GPIOA, GPIOC, USART2, and TIM1 */
    RCC_AHB1ENR |= (1 << 0) | (1 << 2);
    RCC_APB1ENR |= (1 << 17);
    RCC_APB2ENR |= (1 << 0);

    /* 2. Configure Blue LED (PC13) as Output */
    GPIOC_MODER &= ~(3 << (13 * 2));
    GPIOC_MODER |=  (1 << (13 * 2));
    GPIOC_ODR   |=  (1 << 13);

    /* 3. Configure PA2 (TX2) and PA3 (RX2) for HC-12 */
    GPIOA_MODER &= ~((3 << (2 * 2)) | (3 << (3 * 2)));
    GPIOA_MODER |=  ((2 << (2 * 2)) | (2 << (3 * 2)));
    GPIOA_AFRL  &= ~((0xF << (2 * 4)) | (0xF << (3 * 4)));
    GPIOA_AFRL  |=  ((7 << (2 * 4)) | (7 << (3 * 4)));

    /* 4. Exact 9600 baud at 16 MHz */
    USART2_BRR = (104 << 4) | 3;
    USART2_CR1 = (1 << 13) | (1 << 3) | (1 << 2);

#if IS_SENDER == 1
    /* ================= DEVICE 1: SENDER ================= */
    while (1) {
        GPIOC_ODR &= ~(1 << 13);
        hc12_send_text("HELLO\n");
        delay_ms(150);
        GPIOC_ODR |=  (1 << 13);
        delay_ms(1850);
    }

#else
    /* ================= DEVICE 2: RECEIVER ================= */
    GPIOA_MODER &= ~(3 << (8 * 2));
    GPIOA_MODER |=  (2 << (8 * 2));
    GPIOA_AFRH  &= ~(0xF << 0);
    GPIOA_AFRH  |=  (1 << 0);

    TIM1_PSC   = 0;
    TIM1_ARR   = 255;
    TIM1_CCR1  = 128;
    TIM1_CCMR1 = (6 << 4) | (1 << 3);
    TIM1_CCER  = (1 << 0);
    TIM1_BDTR  = (1 << 15);
    TIM1_CR1   = (1 << 0);

    /* Startup beep + LED flash to confirm Receiver is ready */
    GPIOC_ODR &= ~(1 << 13);
    speaker_beep();
    GPIOC_ODR |=  (1 << 13);

    while (1) {
        if (USART2_SR & (1 << 5)) {
            volatile uint8_t rx = (uint8_t)USART2_DR;
            (void)rx;

            GPIOC_ODR &= ~(1 << 13);
            speaker_beep();
            delay_ms(100);
            GPIOC_ODR |=  (1 << 13);

            while (USART2_SR & (1 << 5)) {
                (void)USART2_DR;
            }
        }
    }
#endif
}
