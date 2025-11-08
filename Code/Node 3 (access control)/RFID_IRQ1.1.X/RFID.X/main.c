#include "mcc_generated_files/system/system.h"
#include <xc.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

// ===================================================
// ==== MFRC522 Pin Macros ===========================
// ===================================================
#define MFRC522_CS_LAT      LATBbits.LATB0
#define MFRC522_CS_TRIS     TRISBbits.TRISB0
#define MFRC522_RST_LAT     LATBbits.LATB1
#define MFRC522_RST_TRIS    TRISBbits.TRISB1

// ===================================================
// ==== SPI Helper Functions =========================
// ===================================================
static inline void MFRC522_Write(uint8_t reg, uint8_t value)
{
    uint8_t tx[2] = { (uint8_t)((reg << 1) & 0x7E), value };
    MFRC522_CS_LAT = 0;
    SPI1_Host.Transfer(tx, NULL, 2);
    MFRC522_CS_LAT = 1;
}

static inline uint8_t MFRC522_Read(uint8_t reg)
{
    uint8_t tx[2] = { (uint8_t)(((reg << 1) & 0x7E) | 0x80), 0x00 };
    uint8_t rx[2];
    MFRC522_CS_LAT = 0;
    SPI1_Host.Transfer(tx, rx, 2);
    MFRC522_CS_LAT = 1;
    return rx[1];
}

static inline void MFRC522_FlushFIFO(void) { MFRC522_Write(0x0A, 0x80); }
static inline void MFRC522_ClearIRQs(void)
{
    MFRC522_Write(0x04, 0x7F); // ComIrqReg
    MFRC522_Write(0x05, 0x7F); // DivIrqReg
}

// ===================================================
// ==== Basic Init / Config ==========================
// ===================================================
static void MFRC522_Reset(void)
{
    MFRC522_RST_LAT = 0; __delay_ms(5);
    MFRC522_RST_LAT = 1; __delay_ms(50);
}

static void MFRC522_Init(void)
{
    MFRC522_CS_TRIS = 0;
    MFRC522_RST_TRIS = 0;
    MFRC522_CS_LAT = 1;
    MFRC522_RST_LAT = 1;
    //__delay_ms(50);

    // Soft reset
    MFRC522_Write(0x01, 0x0F);
    //__delay_ms(50);

    // Timer + Mode setup
    MFRC522_Write(0x2A, 0x8D);
    MFRC522_Write(0x2B, 0x3E);
    MFRC522_Write(0x2C, 30);
    MFRC522_Write(0x15, 0x40);
    MFRC522_Write(0x11, 0x3D);

    // Antenna ON
    uint8_t val = MFRC522_Read(0x14);
    if (!(val & 0x03))
        MFRC522_Write(0x14, val | 0x03);

    // Idle
    MFRC522_Write(0x01, 0x00);
}

static void MFRC522_EnableIRQ(void)
{
    MFRC522_ClearIRQs();
    MFRC522_Write(0x02, 0xA0); // Enable RxIRQ + IdleIRQ
    MFRC522_Write(0x03, 0x80); // Push-pull CMOS, active LOW
}

// ===================================================
// ==== Commands =====================================
// ===================================================
static void MFRC522_RequestA(void)
{
    MFRC522_ClearIRQs();
    MFRC522_FlushFIFO();
    MFRC522_Write(0x0D, 0x07); // BitFramingReg: 7 bits (REQA)
    MFRC522_Write(0x09, 0x26); // FIFODataReg: REQA
    MFRC522_Write(0x01, 0x0C); // Transceive
    MFRC522_Write(0x0D, 0x87); // StartSend
}

static bool MFRC522_Anticollision(uint8_t *uid)
{
    MFRC522_ClearIRQs();
    MFRC522_FlushFIFO();

    MFRC522_Write(0x0D, 0x00); // full byte frame
    MFRC522_Write(0x09, 0x93);
    MFRC522_Write(0x09, 0x20);
    MFRC522_Write(0x01, 0x0C);
    MFRC522_Write(0x0D, 0x80);

    for (uint8_t i = 0; i < 50; i++)
    {
        uint8_t irq = MFRC522_Read(0x04);
        if (irq & 0x30) break;
        __delay_ms(1);
    }

    uint8_t err = MFRC522_Read(0x06);
    if (err & 0x1B) return false;

    uint8_t fifoLevel = MFRC522_Read(0x0A);
    if (fifoLevel != 5) return false;

    uint8_t buf[5];
    for (uint8_t i = 0; i < 5; i++)
        buf[i] = MFRC522_Read(0x09);

    for (uint8_t i = 0; i < 4; i++)
        uid[i] = buf[i];

    printf("UID: %02X %02X %02X %02X (BCC=%02X)\r\n",
           buf[0], buf[1], buf[2], buf[3], buf[4]);
    return true;
}

// ===================================================
// ==== Interrupt Handling ===========================
// ===================================================
static volatile bool irqPending = false;
static volatile uint8_t irqFlags = 0;

void MFRC522_ISR(void)
{
    irqFlags = MFRC522_Read(0x04);  // ComIrqReg
    MFRC522_Write(0x04, 0x7F);      // Clear IRQs
    irqPending = true;
}

void TIMER0_ISR(void)
{
    MFRC522_RequestA();
}

// ===================================================
// ==== MAIN =========================================
// ===================================================
void main(void)
{
    SYSTEM_Initialize();
    UART1_Enable();
    SPI1_Host.Open(0); // SPI Mode 0

    // INT2 / RB2 setup
    ANSELBbits.ANSELB2 = 0;
    TRISBbits.TRISB2 = 1;
    WPUBbits.WPUB2 = 0;
    TMR0_OverflowCallbackRegister(TIMER0_ISR);
    INT2_SetInterruptHandler(MFRC522_ISR);
    INTERRUPT_GlobalInterruptEnable();

    printf("\r\n=== MFRC522 Interrupt-Driven UID Reader ===\r\n");

    MFRC522_Init();
    MFRC522_EnableIRQ();

    uint8_t uid[4];

    while (1)
    {

        if (irqPending)
        {
            TMR0_Stop();
            irqPending = false;
            uint8_t irq = irqFlags;
            uint8_t err = MFRC522_Read(0x06);

            // Check if valid RX
            if ((irq & 0x20) && !(err & 0x1B))
            {
                uint8_t fifo = MFRC522_Read(0x0A);
                if (fifo >= 2)
                {
                    uint8_t atqa1 = MFRC522_Read(0x09);
                    uint8_t atqa2 = MFRC522_Read(0x09);
                    printf("ATQA: %02X %02X\r\n", atqa1, atqa2);

                    if (MFRC522_Anticollision(uid))
                        printf(">> Card detected!\r\n");
                }
            }

            // Reset IRQ + set IDLE again
            MFRC522_Write(0x01, 0x00);
            MFRC522_ClearIRQs();
            MFRC522_FlushFIFO();
            TMR0_Start();

        }
    }
}
