/* 
 
 * File:   application.h
 * Author: Omar Hammad
 *Created: 25/07/2025 17:08:33
 */

#ifndef APPLICATION_H
#define	APPLICATION_H

/* Section : Includes */
#include "ECU_Layer/ecu_layer_init.h"
#include "MCAL_Layer/Timer0/hal_timr0.h"

/* Section: Macro Declarations */
#define STATE_NORMAL_TEMP  0
#define STATE_INTERMEDIATE_TEMP 1
#define STATE_HIGH_TEMP 2
#define STATE_VERY_HIGH_TEMP 3
#define STATE_ABNORMAL 4

#define CMD_ENTER_NORMAL_TEMP_STATE (uint8) 0x01
#define CMD_ENTER_INTERMEDIATE_TEMP_STATE (uint8)0x02
#define CMD_ENTER_HIGH_TEMP_STATE (uint8)0x03
#define CMD_ENTER_EMERGENCY_STATE (uint8)0x04
#define CMD_ENTER_ABNORMAL_STATE (uint8)0x05
#define CMD_STOP_MACHINE         (uint8) 0x06
#define CMD_BACK_FROM_ABNORMAL_STATE (uint8) 0x07
#define CMD_START_MACHINE                 (uint8)0x07
#define SERVO_PIN RC2
/*duty cycle modes*/
#define PWM_FULL_DUTY 100
#define PWM_MAX_OUTPUT PWM_FULL_DUTY
#define PWM_ZERO_DUTY 0
#define PWM_ZERO_OUTPUT PWM_ZERO_DUTY

/* Section: Macro Functions Declarations */

/* Section: Data Type Declarations */

/* Section: Function Declarations */
void application_intialize(void);

#endif	/* APPLICATION_H */

