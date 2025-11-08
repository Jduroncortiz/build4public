 /*
 * MAIN Generated Driver File
 * 
 * @file main.c
 * 
 * @defgroup main MAIN
 * 
 * @brief This is the generated driver implementation file for the MAIN driver.
 *
 * @version MAIN Driver Version 1.0.2
 *
 * @version Package Version: 3.1.2
*/

/*
© [2025] Microchip Technology Inc. and its subsidiaries.

    Subject to your compliance with these terms, you may use Microchip 
    software and any derivatives exclusively with Microchip products. 
    You are responsible for complying with 3rd party license terms  
    applicable to your use of 3rd party software (including open source  
    software) that may accompany Microchip software. SOFTWARE IS ?AS IS.? 
    NO WARRANTIES, WHETHER EXPRESS, IMPLIED OR STATUTORY, APPLY TO THIS 
    SOFTWARE, INCLUDING ANY IMPLIED WARRANTIES OF NON-INFRINGEMENT,  
    MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE. IN NO EVENT 
    WILL MICROCHIP BE LIABLE FOR ANY INDIRECT, SPECIAL, PUNITIVE, 
    INCIDENTAL OR CONSEQUENTIAL LOSS, DAMAGE, COST OR EXPENSE OF ANY 
    KIND WHATSOEVER RELATED TO THE SOFTWARE, HOWEVER CAUSED, EVEN IF 
    MICROCHIP HAS BEEN ADVISED OF THE POSSIBILITY OR THE DAMAGES ARE 
    FORESEEABLE. TO THE FULLEST EXTENT ALLOWED BY LAW, MICROCHIP?S 
    TOTAL LIABILITY ON ALL CLAIMS RELATED TO THE SOFTWARE WILL NOT 
    EXCEED AMOUNT OF FEES, IF ANY, YOU PAID DIRECTLY TO MICROCHIP FOR 
    THIS SOFTWARE.
*/
#include "mcc_generated_files/system/system.h"
#include "mcc_generated_files/adc/adc.h"
/*
    Main application
*/
#include <stdio.h>     // para printf

/*int main(void)
{
    SYSTEM_Initialize();

    INTERRUPT_GlobalInterruptEnable();

    uint16_t adcResult = 0;

    while(1)
    {
        adc_result_t result = ADC_ChannelSelectAndConvert(ADC_CHANNEL_ANA0);

        printf("ADC Result: %u\r\n", adcResult);

        __delay_ms(500);
    }
}*/

/*int main(void)
{
    SYSTEM_Initialize();                
    UART1_Enable();

    INTERRUPT_GlobalInterruptEnable(); 

    printf("UART funcionando.\r\n");

    while (1)
    {
        __delay_ms(1000);
        printf("Contador de segundos\r\n");
    }
}*/

int main(void)
{
    SYSTEM_Initialize();     // Inicializa reloj, ADC, UART, etc.

    INTERRUPT_GlobalInterruptEnable();  // Por si ADC o Timer usan interrupciones

    printf("Inicio del programa ADC + UART.\r\n");

    adc_result_t adcResult = 0;

    while (1)
    {
        // Selecciona el canal y realiza conversión bloqueante
        adcResult = ADC_ChannelSelectAndConvert(ADC_CHANNEL_ANA0); // usa RA0/AN0

        // Muestra el resultado
        printf("%u\r\n", adcResult);

        // Parpadea LED si tienes uno (por ejemplo RF3 en la Curiosity)
        IO_LED_Toggle();

        __delay_ms(500);
    }
}

