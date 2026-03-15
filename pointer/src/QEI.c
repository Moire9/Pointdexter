/* 
 * @file    QEI.c
 * @brief   Quadrature Encoder sensing module
 * @author  Nivedita Kamath
 * @date    January 30, 2026
 * **************************************************************/


/*******************************************************************************
 * INCLUDES                                                                    *
 ******************************************************************************/
#include <Board.h>
#include <stdint.h>
#include "stm32f4xx_hal.h"
#include <stm32f4xx_hal_tim.h>
#include <stdio.h>
#include <QEI.h>
#include <Pwm.h>

static int position = 0;
static int prev_position = 0;
static int state = 0b00;
static int color = 0;
static int r = 0;
static int g = 0;
static int b = 100;


/**
 * @function QEI_GetPosition(void) 
 * @param none
 * @brief This function returns the current position of the Quadrature Encoder in degrees.      
*/
int QEI_GetPosition(void)
{
    int tick = 0;
    tick = (position / 100.0) * 23.0;
    return tick;
}

// Helper funcition to allow for rollover of degree values
void Wrap_Around() 
{
    if (position > 100) {
        position = 0;
    } 
    else if (position < 0) {
        position = 100;
    }
    return;
}
 
// Helper function to map degree to color and assign RGB values
void QEI_RGB() 
{
    switch (color) 
    {
    case (0): // color
        // RGB values for color
        r = 0;
        g = 0;
        b = 100;
        color = QEI_GetPosition(); // next position mapped to color
        break;
    case (1):
        r = 0;
        g = 25;
        b = 100;
        color = QEI_GetPosition();
        break;
    case (2):
        r = 0;
        g = 50;
        b = 100;
        color = QEI_GetPosition();
        break;
    case (3):
        r = 0;
        g = 75;
        b = 100;
        color = QEI_GetPosition();
        break;
    case (4):
        r = 0;
        g = 100;
        b = 100;
        color = QEI_GetPosition();
        break;
    case (5):
        r = 0;
        g = 100;
        b = 75;
        color = QEI_GetPosition();
        break;
    case (6):
        r = 0;
        g = 100;
        b = 50;
        color = QEI_GetPosition();
        break;
    case (7):
        r = 0;
        g = 100;
        b = 25;
        color = QEI_GetPosition();
        break;
    case (8):
        r = 0;
        g = 100;
        b = 0;
        color = QEI_GetPosition();
        break;
    case (9):
        r = 25;
        g = 100;
        b = 0;
        color = QEI_GetPosition();
        break;
    case (10):
        r = 50;
        g = 100;
        b = 0;
        color = QEI_GetPosition();
        break;
    case (11):
        r = 75;
        g = 100;
        b = 0;
        color = QEI_GetPosition();
        break;
    case (12):
        r = 100;
        g = 100;
        b = 0;
        color = QEI_GetPosition();
        break;
    case (13):
        r = 100;
        g = 75;
        b = 0;
        color = QEI_GetPosition();
        break;
    case (14):
        r = 100;
        g = 50;
        b = 0;
        color = QEI_GetPosition();
        break;
    case (15):
        r = 0;
        g = 25;
        b = 0;
        color = QEI_GetPosition();
        break;
    case (16):
        r = 100;
        g = 0;
        b = 0;
        color = QEI_GetPosition();
        break;
    case (17):
        r = 100;
        g = 0;
        b = 25;
        color = QEI_GetPosition();
        break;
    case (18):
        r = 100;
        g = 0;
        b = 50;
        color = QEI_GetPosition();
        break;
    case (19):
        r = 100;
        g = 0;
        b = 75;
        color = QEI_GetPosition();
        break;
    case (20):
        r = 100;
        g = 0;
        b = 100;
        color = QEI_GetPosition();
        break;
    case (21):
        r = 75;
        g = 0;
        b = 100;
        color = QEI_GetPosition();
        break;
    case (22):
        r = 50;
        g = 0;
        b = 100;
        color = QEI_GetPosition();
        break;
    case (23):
        r = 25;
        g = 0;
        b = 100;
        color = QEI_GetPosition();
        break;

    default:
        break;
    }
    // setting RGB values
    PWM_SetDutyCycle(PWM_0, r);  //r
    PWM_SetDutyCycle(PWM_1, g); //g
    PWM_SetDutyCycle(PWM_3, b); //b
    printf("COLOR%d,%d,%d\n", (100 - r) * 255 / 100, (100 - g) * 255 / 100, (100 - b) * 255 / 100);
}

void QEI_State() {
    char A = HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_4);  // channel A value
    char B = HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6);  // channel B value

    switch (state) {
        case(0b11):  // current state
            prev_position = position;
            if (A == 0 && B == 1) {  // CW increment
                position += 1;
                state = 0b01;
            }
            if (A == 1 && B == 0) {  // CCW decrement
                position -= 1;
                state = 0b10;
            }
            Wrap_Around(); // rollover if needed
            QEI_RGB();  // assign color based on state
            break;
        case(0b01):
            prev_position = position;
            if (A == 0 && B == 0) {
                position += 1;
                state = 0b00;
            }
            if (A == 1 && B == 1) {
                position -= 1;
                state = 0b11;
            }
            Wrap_Around();
            QEI_RGB();
            
            break;
        case(0b00):
            prev_position = position;
            if (A == 1 && B == 0) {
                position += 1;
                state = 0b10;
            }
            if (A == 0 && B == 1) {
                position -= 1;
                state = 0b01;
            }
            Wrap_Around();
            QEI_RGB();
            
            break;
        case(0b10):
            prev_position = position;
            if (A == 1 && B == 1) {
                position += 1;
                state = 0b11;
            }
            if (A == 0 && B == 0) {
                position -= 1;
                state = 0b00;
            }
            Wrap_Around();
            QEI_RGB();
            
            break;
        default:
            break;
    }
    return;
}

/**
 * @function QEI_Init(void)
 * @param none
 * @brief  Enables the external GPIO interrupt, anything
 *         else that needs to be done to initialize the module. 
 * @return none
*/
void QEI_Init(void){
    // Configure GPIO pins : PB4 PB5
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    // PB4 (Encoder A) 
    GPIO_InitStruct.Pin = GPIO_PIN_4;
    GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
    // PA6 (Encoder B) 
    GPIO_InitStruct.Pin = GPIO_PIN_6;
    GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING_FALLING;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    // EXTI interrupt init
    HAL_NVIC_SetPriority(EXTI4_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(EXTI4_IRQn);

    // the rest of the function goes here
    QEI_State(); 
}


/**
 * @Function QEI_ResetPosition(void) 
 * @param  none
 * @return none
 * @brief  Resets the encoder such that it starts counting from 0.
*/
void QEI_ResetPosition(){
    position = 0;
}


// external interrupt ISR for pin PB4
void EXTI4_IRQHandler(void) {
    // EXTI line interrupt detected 
    if(__HAL_GPIO_EXTI_GET_IT(GPIO_PIN_4) != RESET) {
        __HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_4); // clear interrupt flag
        QEI_State();
    }
}

