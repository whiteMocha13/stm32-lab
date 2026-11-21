#include "stm32f1xx.h"

static void delay_cycles(volatile uint32_t count){
    while(count--){
        __NOP();
    }
}
int main(void){ 
    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;

    GPIOC->CRH &= ~(0xFU << 20);
    GPIOC->CRH |=  (0x2U << 20);

    while (1){
    GPIOC->ODR ^= (1U << 13);
    delay_cycles(200000);
    }
}
