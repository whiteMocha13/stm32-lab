#include "stm32f1xx.h"

void TIM2_IRQHandler(void)
{
    if (TIM2->SR & TIM_SR_UIF)
    {
        TIM2->SR &= ~TIM_SR_UIF;      // UIF 0'landı.
        GPIOC->ODR ^= GPIO_ODR_ODR13; // PC13 terslend,
    }
}

int main(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN; // GPIOC clock enable.
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN; // TIM2 is connected to the APB1
    GPIOC->CRH &= ~(0xFU << 20);        // Clear Port C pin mode register.
    GPIOC->CRH |= (0x2U << 20);         // Pin mode set as Output push&pull (b0010)

    TIM2->PSC = 799;            //             -> prescaler, 8 MHz / 800 = 10 kHz, 0.1 MS on a tick. Saat darbesi bütün registerlar için 0.1 ms'dir
    TIM2->ARR = 4999;           //             -> Tavan değer: 5000 tik * 0.1 ms = 500 ms
    TIM2->DIER |= TIM_DIER_UIE; // (1U << 0)  -> Taşma (Update) kesmesini aktifleştir
    NVIC_EnableIRQ(TIM2_IRQn);  //             -> NVIC üzerinde TIM2 kesme hattını aç
    TIM2->CR1 |= TIM_CR1_CEN;   // (1U << 0)  -> Sayacı başlat

    while (1)
    {
        __WFI();
    }
}
