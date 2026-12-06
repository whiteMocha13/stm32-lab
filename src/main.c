#include "stm32f1xx.h"

int main(void)
{
    // Open GPIO and USART1 clock lines. (Both on APB2)
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN; // GPIOA clock enable.
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN; // USART1 clock enable. 

    // Alternate function push-pull(50MHz) applied to PA9(USART1_TX)

    GPIOA->CRH &= ~(0xFU << 4); // Clear old setting of PA9
    
 }
