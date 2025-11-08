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
? [2025] Microchip Technology Inc. and its subsidiaries.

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
#include <stdio.h>
#include "mcc_generated_files/system/system.h"
#include "mcc_generated_files/timer/tmr0.h"
#include "DHT.h"
#include "mcc_generated_files/uart/uart1.h"



/*
    Main application
 * 
  
*/
volatile uint8_t Temperature = 0;
volatile uint8_t Humidity = 0;

//void putch(char data)
//{
//    UART1_Write(data);
//}
/*void putch(char c)
{
    // Wait until TX buffer not full
    while(U1FIFO & 0x80)  // TXBE = 0 -> buffer full
        ;                 // do nothing
    U1TXB = c;            // Send character
}*/
//void TMR0_InterruptHandler(void)
//{
//    DHT_GetTemperature((double*)&Temperature);
//    DHT_GetHumidity((double*)&Humidity);
//    printf("Temp: %.1f°C  Hum: %.1f%%\r\n", Temperature, Humidity);
//    //LATDbits.LATD7 = !LATDbits.LATD7;
//}


/*int main(void)
{
    SYSTEM_Initialize();
    TRISDbits.TRISD7 = 0;  // set output or input
    LATDbits.LATD7 = 0;
    DHT_Setup();
    //TMR0_Initialize();
    // If using interrupts in PIC18 High/Low Priority Mode you need to enable the Global High and Low Interrupts 
    // If using interrupts in PIC Mid-Range Compatibility Mode you need to enable the Global Interrupts 
    // Use the following macros to: 
//    INTERRUPT_GlobalInterruptEnable(); 
//    TMR0_Start();
//    TMR0_OverflowCallbackRegister(TMR0_InterruptHandler);
    // Disable the Global Interrupts 
    //INTERRUPT_GlobalInterruptDisable(); 


    while(1)
    {
        if (DHT_GetTemperature(&Temperature) != DHT_Ok)
        {
            printf("Temperature read error!\r\n");
        }

        // Read humidity
        if (DHT_GetHumidity(&Humidity) != DHT_Ok)
        {
            printf("Humidity read error!\r\n");
        }

        // Print values (only if both reads succeeded)
        printf("Temp: %.1f°C  Hum: %.1f%%\r\n", Temperature, Humidity);

        __delay_ms(2000); // Wait 2 seconds before next reading
    }    
}*/

//#include "mcc_generated_files/mcc.h"

#define DHT11_PIN PORTBbits.RB0
#define DHT11_TRIS TRISBbits.TRISB0

void DHT11_Start(void);
uint8_t DHT11_CheckResponse(void);
uint8_t DHT11_ReadByte(void);

void main(void) {
    SYSTEM_Initialize();
    __delay_ms(1000); // Esperar estabilidad del sensor

    uint8_t hum_int, hum_dec, temp_int, temp_dec, checksum;

    while (1) {
        DHT11_Start();
        if (DHT11_CheckResponse()) {
            hum_int  = DHT11_ReadByte();
            hum_dec  = DHT11_ReadByte();
            temp_int = DHT11_ReadByte();
            temp_dec = DHT11_ReadByte();
            checksum = DHT11_ReadByte();

            if (checksum == (hum_int + hum_dec + temp_int + temp_dec)) {
                printf("Humedity: %d.%d %%  Temp: %d.%d C\r\n",
                        hum_int, hum_dec, temp_int, temp_dec);
            } else {
                printf("Error de checksum\r\n");
            }
        } else {
            printf("No responde DHT11\r\n");
        }

        __delay_ms(2000); // muestreo mínimo cada 1s
    }
}


void DHT11_Start(void) {
    DHT11_TRIS = 0;       // salida
    LATBbits.LATB0 = 0;   // poner a nivel bajo
    __delay_ms(20);       // mantener 18ms mínimo
    LATBbits.LATB0 = 1;   // subir nivel
    __delay_us(30);
    DHT11_TRIS = 1;       // pasar a entrada
}

uint8_t DHT11_CheckResponse(void) {
    __delay_us(40);
    if (!DHT11_PIN) {
        __delay_us(80);
        if (DHT11_PIN) {
            __delay_us(50);
            return 1;
        }
    }
    return 0;
}

uint8_t DHT11_ReadByte(void) {
    uint8_t i, data = 0;
    for (i = 0; i < 8; i++) {
        while (!DHT11_PIN);        // esperar inicio de bit
        __delay_us(30);
        if (DHT11_PIN) data |= (1 << (7 - i));
        while (DHT11_PIN);         // esperar fin del bit
    }
    return data;
}
