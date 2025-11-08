#include "mcc_generated_files/system/system.h"

/*
    Main application
*/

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

//#include "mcc_generated_files/mcc.h"

/**
 * File: main.c
 * Target: PIC18F57Q43
 * Description:
 *  Comunicaci�n SPI con m�dulo MFRC522 (RFID)
 *  Lectura b�sica y detecci�n de tarjeta.
 *  Salida por USB-UART (printf).
 *
 *  Pines usados:
 *    RC3 - SCK1
 *    RC4 - SDI1 (MISO)
 *    RC5 - SDO1 (MOSI)
 *    RB0 - NSS / SDA  (Chip Select)
 *    RB1 - NRSTPD     (Reset activo en bajo)
 *    RB2 - IRQ (INT2) (opcional)
 *    VDD = 3.3V
 *    GND = GND com�n
 */

//#include "mcc_generated_files/mcc.h"
#include <stdio.h>
#include <stdbool.h>
#include <xc.h>

// ============ DEFINICIONES DE PINES ===================
#define MFRC522_CS_LAT      LATBbits.LATB0
#define MFRC522_CS_TRIS     TRISBbits.TRISB0
#define MFRC522_RST_LAT     LATBbits.LATB1
#define MFRC522_RST_TRIS    TRISBbits.TRISB1

// =======================================================
// ==== FUNCIONES DE BAJO NIVEL PARA SPI =================

void MFRC522_WriteRegister(uint8_t reg, uint8_t value)
{
    uint8_t txData[2];
    txData[0] = (reg << 1) & 0x7E; // bit0=0 ? escritura
    txData[1] = value;

    MFRC522_CS_LAT = 0;
    SPI1_Host.Transfer(txData, NULL, 2);
    MFRC522_CS_LAT = 1;
}

uint8_t MFRC522_ReadRegister(uint8_t reg)
{
    uint8_t txData[2];
    uint8_t rxData[2];

    txData[0] = ((reg << 1) & 0x7E) | 0x80; // bit7=1 ? lectura
    txData[1] = 0x00;

    MFRC522_CS_LAT = 0;
    SPI1_Host.Transfer(txData, rxData, 2);
    MFRC522_CS_LAT = 1;

    return rxData[1];
}


// =======================================================
// ==== FUNCIONES DE CONTROL DEL MFRC522 ================

void MFRC522_Reset(void)
{
    MFRC522_RST_LAT = 0;
    __delay_ms(1);
    MFRC522_RST_LAT = 1;
    __delay_ms(50);
}

void MFRC522_Init(void)
{
    MFRC522_CS_TRIS = 0;
    MFRC522_RST_TRIS = 0;
    MFRC522_CS_LAT = 1;
    MFRC522_RST_LAT = 1;

    __delay_ms(50);

    MFRC522_WriteRegister(0x01, 0x0F); // CommandReg: SoftReset
    __delay_ms(50);

    // Timer configuraci�n (valores t�picos)
    MFRC522_WriteRegister(0x2A, 0x8D); // TModeReg
    MFRC522_WriteRegister(0x2B, 0x3E); // TPrescalerReg
    MFRC522_WriteRegister(0x2C, 30);   // TReloadRegL

    MFRC522_WriteRegister(0x15, 0x40); // TxASKReg: 100% ASK
    MFRC522_WriteRegister(0x11, 0x3D); // ModeReg: preset CRC

    // Enciende antena si est� apagada
    uint8_t val = MFRC522_ReadRegister(0x14);
    if (!(val & 0x03))
        MFRC522_WriteRegister(0x14, val | 0x03);
}

// =======================================================
// ==== DETECCI�N SIMPLE DE TARJETA ======================

/*bool MFRC522_CheckCard(void)
{
    MFRC522_WriteRegister(0x0D, 0x07); // BitFramingReg: 7 bits Tx last
    MFRC522_WriteRegister(0x04, 0x26); // FIFODataReg: REQA
    MFRC522_WriteRegister(0x01, 0x0C); // CommandReg: Transceive
    MFRC522_WriteRegister(0x0D, 0x87); // StartSend bit

    __delay_ms(10);

    uint8_t irqReg = MFRC522_ReadRegister(0x04); // ComIrqReg
    if (irqReg & 0x30)
    {
        // Detecci�n confirmada (RXIRQ / IdleIRQ)
        return true;
    }
    return false;
}*/

bool MFRC522_CheckCard(void)
{
    uint8_t irqEn   = 0x77; // habilita Rx, Idle, etc.
    uint8_t waitIRq = 0x30; // bits a esperar: RxIRq y IdleIRq
    uint8_t n;

    // --- Preparar comunicaci�n ---
    MFRC522_WriteRegister(0x02, irqEn);      // CommIEnReg
    MFRC522_WriteRegister(0x04, 0x7F);       // ComIrqReg, limpia banderas
    MFRC522_WriteRegister(0x0A, 0x80);       // FIFOLevelReg, limpia FIFO

    // --- Enviar comando REQA (0x26) ---
    MFRC522_WriteRegister(0x09, 0x26);       // FIFODataReg
    MFRC522_WriteRegister(0x01, 0x0C);       // CommandReg = Transceive
    MFRC522_WriteRegister(0x0D, 0x87);       // BitFramingReg: iniciar env�o

    // --- Esperar respuesta ---
    for (n = 0; n < 200; n++)
    {
        uint8_t irqVal = MFRC522_ReadRegister(0x04); // ComIrqReg
        if (irqVal & waitIRq) break;
        __delay_ms(1);
    }

    // --- Comprobar si hubo respuesta ---
    uint8_t error = MFRC522_ReadRegister(0x06); // ErrorReg
    if (!(error & 0x1B)) // sin errores de CRC, buffer o colisi�n
    {
        uint8_t fifoLevel = MFRC522_ReadRegister(0x0A);
        if (fifoLevel > 0 && fifoLevel <= 16)
        {
            // Tarjeta realmente respondi� a REQA
            return true;
        }
    }
    return false;
}
// --- TransceiveCommand helper ---
bool MFRC522_Transceive(uint8_t *sendData, uint8_t sendLen, uint8_t *backData, uint8_t *backLen)
{
    uint8_t irqEn = 0x77;  // habilita interrupciones de Rx, Idle
    uint8_t waitIRq = 0x30;
    uint8_t n;

    MFRC522_WriteRegister(0x02, irqEn);   // CommIEnReg
    MFRC522_WriteRegister(0x04, 0x7F);    // ComIrqReg, limpia flags
    MFRC522_WriteRegister(0x0A, 0x80);    // FIFOLevelReg, limpia FIFO

    // cargar datos al FIFO
    for (n = 0; n < sendLen; n++)
        MFRC522_WriteRegister(0x09, sendData[n]);

    MFRC522_WriteRegister(0x01, 0x0C); // CommandReg = Transceive
    MFRC522_WriteRegister(0x0D, 0x80); // BitFramingReg: inicia env�o

    // espera respuesta o timeout
    for (n = 0; n < 200; n++) {
        uint8_t irqVal = MFRC522_ReadRegister(0x04); // ComIrqReg
        if (irqVal & waitIRq) break;
        __delay_ms(1);
    }

    uint8_t error = MFRC522_ReadRegister(0x06); // ErrorReg
    if (error & 0x1B)
        return false; // error de buffer/CRC/collision

    // leer respuesta del FIFO
    uint8_t fifoLevel = MFRC522_ReadRegister(0x0A);
    if (fifoLevel == 0 || fifoLevel > 16) return false;

    *backLen = fifoLevel;
    for (n = 0; n < fifoLevel; n++)
        backData[n] = MFRC522_ReadRegister(0x09);

    return true;
}

// --- Leer UID de 4 bytes ---
bool MFRC522_ReadUID(uint8_t *uid)
{
    uint8_t status;
    uint8_t backData[16];
    uint8_t backLen;

    uint8_t anticoll[] = {0x93, 0x20}; // anticollision nivel 1
    status = MFRC522_Transceive(anticoll, 2, backData, &backLen);

    if (!status || backLen != 5) return false;

    // Copiar los 4 bytes del UID (ignora BCC)
    for (uint8_t i = 0; i < 4; i++)
        uid[i] = backData[i];

    return true;
}


// =======================================================
// ==== INTERRUPCI�N POR RB2 (INT2 - IRQ MFRC522) ========

/*void INT2_ISR(void)
{
    printf("MFRC522 IRQ triggered!\r\n");
    PIR10bits.INT2IF = 0;  // bandera correcta para INT2 en PIC18F57Q43
}*/

void MFRC522_InterruptHandler(void)
{
    printf("MFRC522 IRQ triggered!\r\n");
}


// =======================================================
// ================== FUNCI�N PRINCIPAL ==================

void main(void)
{
    SYSTEM_Initialize();
    UART1_Enable();
    SPI1_Host.Open(0);
    INTERRUPT_GlobalInterruptEnable();

    printf("\r\n=== MFRC522 SPI Test ===\r\n");

    MFRC522_Init();

    while (1)
    {
     /*   if (MFRC522_CheckCard())
        {
            printf(">> Tarjeta detectada!\r\n");
        }
        else
        {
            printf("Esperando tarjeta...\r\n");
        }
        __delay_ms(500);
      * */
        
          if (MFRC522_CheckCard())
    {
        uint8_t uid[4];
        if (MFRC522_ReadUID(uid))
        {
            printf(">> UID: %02X %02X %02X %02X\r\n", uid[0], uid[1], uid[2], uid[3]);
        }
        else
        {
            printf(">> Detected card with not valid UID\r\n");
        }
        __delay_ms(1000);
    }
    else
    {
        printf("Waiting for a card...\r\n");
        __delay_ms(1000);
    }

    }
}
