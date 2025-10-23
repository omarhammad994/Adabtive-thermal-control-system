/* 
 * File:   application.h
 * Author: Omar Hammad
 */

#ifndef APPLICATION_H
#define	APPLICATION_H

/* Section : Includes */
#include "ECU_Layer/ecu_layer_init.h"
#include "MCAL_Layer/Timer0/hal_timr0.h"
#include "MCAL_Layer/SPI/hal_spi.h"
#include "MCAL_Layer/ADC/hal_adc.h"
#include "MCAL_Layer/usart/hal_usart.h"
#include "MCAL_Layer/EEPROM/hal_eeprom.h"
#include "MCAL_Layer/CCP/hal_ccp.h"
#include "MCAL_Layer/Timer2/hal_timr2.h"
#include "MCAL_Layer/Interrupt/mcal_external_interrupt.h"
#include <xc.h>

/* Section: Macro Declarations */

/*temp is lower than 20 */
#define STATE_NORMAL_TEMP  0

/*  temp is between 20 and 40 */
#define STATE_INTERMEDIATE_TEMP 1

/*  temp is between 40 and 50 */
#define STATE_HIGH_TEMP 2

/*  temp is higher than 50 */
#define STATE_EMERGENCY_MODE 3

/*  temp is higher than 50 for 14 seconds */
#define STATE_ABNORMAL_MODE 4


/*commands sent to MCU2*/
#define CMD_ENTER_NORMAL_TEMP_STATE       (uint8)0x01
#define CMD_ENTER_INTERMEDIATE_TEMP_STATE (uint8)0x02
#define CMD_ENTER_HIGH_TEMP_STATE         (uint8)0x03
#define CMD_ENTER_EMERGENCY_STATE         (uint8)0x04
#define CMD_ENTER_ABNORMAL_STATE          (uint8)0x05
#define CMD_STOP_MACHINE                  (uint8)0x06
#define CMD_START_MACHINE                 (uint8)0x07


/*max/min states for every state*/
#define NORMAL_STATE_MAX_VALUE       20
#define INTERMEDIATE_STATE_MIN_VALUE 20
#define INTERMEDIATE_STATE_MAX_VALUE 40
#define HIGH_STATE_MIN_VALUE         40
#define HIGH_STATE_MAX_VALUE         50

/*duty cycle modes*/
#define PWM_FULL_DUTY 100
#define PWM_MAX_OUTPUT PWM_FULL_DUTY
#define PWM_ZERO_DUTY 0
#define PWM_ZERO_OUTPUT PWM_ZERO_DUTY



/* Section: Macro Functions Declarations */

/* Section: Data Type Declarations */

/* Section: Function Declarations */


#endif	/* APPLICATION_H */

