#include "mcc_generated_files/system/system.h"
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

// ==== FSM States ====
typedef enum {
    S_WAIT = 0,
    S_OPENING1,
    S_OPENING2,
    S_OPENING3,
    S_HOLD,
    S_CLOSING1,
    S_CLOSING2,
    S_CLOSING3
} fsm_state_t;

// ==== Config ====
#define PWM_MAX_DUTY        1599
#define PWM_STEP            10
#define DUTY_LIMIT_MAX      1200
#define DUTY_LIMIT_MIN      300
#define HOLD_TIME_MS        5000
#define RISING_EDGE         1
#define RAMP_INTERVAL_MS    50

// ==== Globals ====
volatile uint32_t tick_ms = 0;
fsm_state_t state = S_WAIT;
uint32_t state_timer = 0;
uint32_t ramp_timer = 0;
uint16_t pwm_duty = 0;
uint8_t notch_counter = 0;
bool pendingOpening = false;

// ==== Function Prototypes ====
void TMR1_TickISR(void);
void SWITCH_ISR(void);
void SENSOR_ISR(void);
void enter_state(fsm_state_t s);
uint32_t elapsed_ms(void);
uint32_t elapsed_ramp_ms(void);
void reset_ramp_timer(void);
void set_motor_pwm(uint16_t duty1, uint16_t duty2);
void stop_motor(void);

// ==== ISRs ====
void TMR1_TickISR(void) {
    tick_ms++;
}

void SWITCH_ISR(void) {
    pendingOpening = true;
}

void SENSOR_ISR(void) {
    notch_counter++;
}

// ==== Motor Control ====
void set_motor_pwm(uint16_t duty1, uint16_t duty2) {
    if (duty1 > PWM_MAX_DUTY) duty1 = PWM_MAX_DUTY;
    if (duty2 > PWM_MAX_DUTY) duty2 = PWM_MAX_DUTY;
    PWM1_16BIT_SetSlice1Output1DutyCycleRegister(duty1);
    PWM2_16BIT_SetSlice1Output1DutyCycleRegister(duty2);
    PWM1_16BIT_LoadBufferRegisters();
    PWM2_16BIT_LoadBufferRegisters();
}

void stop_motor(void) {
    set_motor_pwm(0, 0);
}

// ==== FSM Control ====
void enter_state(fsm_state_t s) {
    state = s;
    state_timer = tick_ms;
    ramp_timer = tick_ms;
    printf("State: %d\r\n", s);
}

uint32_t elapsed_ms(void) {
    return tick_ms - state_timer;
}

uint32_t elapsed_ramp_ms(void) {
    return tick_ms - ramp_timer;
}

void reset_ramp_timer(void) {
    ramp_timer = tick_ms;
}

// ==== Main ====
int main(void) {
    SYSTEM_Initialize();
    UART1_Enable();

    PWM1_16BIT_WritePeriodRegister(PWM_MAX_DUTY);
    PWM2_16BIT_WritePeriodRegister(PWM_MAX_DUTY);
    PWM1_16BIT_LoadBufferRegisters();
    PWM2_16BIT_LoadBufferRegisters();
    stop_motor();

    INT1_SetInterruptHandler(SWITCH_ISR); // Push button
    INT0_SetInterruptHandler(SENSOR_ISR); // Optical sensor rising edge
    TMR1_OverflowCallbackRegister(TMR1_TickISR);

    INTERRUPT_GlobalInterruptEnable();
    enter_state(S_WAIT);

    while (1) {
        switch (state) {
            case S_WAIT:
                if (pendingOpening) {
                    pendingOpening = false;
                    pwm_duty = DUTY_LIMIT_MIN;
                    notch_counter = 0;
                    enter_state(S_OPENING1);
                }
                break;

            case S_OPENING1:
                if (elapsed_ramp_ms() >= RAMP_INTERVAL_MS && pwm_duty < DUTY_LIMIT_MAX) {
                    pwm_duty += PWM_STEP;
                    set_motor_pwm(pwm_duty, 0);
                    reset_ramp_timer();
                }
                if (notch_counter == 1) {
                    enter_state(S_OPENING2);
                }
                break;

            case S_OPENING2:
                set_motor_pwm(pwm_duty, 0);
                if (notch_counter == 2) {
                    enter_state(S_OPENING3);
                }
                break;

            case S_OPENING3:
                if (elapsed_ramp_ms() >= RAMP_INTERVAL_MS && pwm_duty > DUTY_LIMIT_MIN) {
                    pwm_duty -= PWM_STEP;
                    set_motor_pwm(pwm_duty, 0);
                    reset_ramp_timer();
                }
                if (notch_counter == 3) {
                    stop_motor();
                    enter_state(S_HOLD);
                }
                break;

            case S_HOLD:
                stop_motor();
                if (elapsed_ms() > HOLD_TIME_MS) {
                    pwm_duty = DUTY_LIMIT_MIN;
                    notch_counter = 0;
                    enter_state(S_CLOSING1);
                }
                break;

            case S_CLOSING1:
                if (elapsed_ramp_ms() >= RAMP_INTERVAL_MS && pwm_duty < DUTY_LIMIT_MAX) {
                    pwm_duty += PWM_STEP;
                    set_motor_pwm(0, pwm_duty);
                    reset_ramp_timer();
                }
                if (notch_counter == 1) {
                    enter_state(S_CLOSING2);
                }
                break;

            case S_CLOSING2:
                set_motor_pwm(0, pwm_duty);
                if (notch_counter == 2) {
                    enter_state(S_CLOSING3);
                }
                break;

            case S_CLOSING3:
                if (elapsed_ramp_ms() >= RAMP_INTERVAL_MS && pwm_duty > DUTY_LIMIT_MIN) {
                    pwm_duty -= PWM_STEP;
                    set_motor_pwm(0, pwm_duty);
                    reset_ramp_timer();
                }
                if (notch_counter == 3) {
                    stop_motor();
                    notch_counter = 0;
                    pendingOpening = false;
                    enter_state(S_WAIT);
                }
                break;

            default:
                stop_motor();
                enter_state(S_WAIT);
                break;
        }
    }
}