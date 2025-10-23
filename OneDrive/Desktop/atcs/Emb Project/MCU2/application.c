/* 
 * File:   application.c
 * Author: Omar Hammad
 *Created: 25/07/2025 17:07:03
 */

#include "application.h"
#include "MCAL_Layer/SPI/hal_spi.h"
#include "MCAL_Layer/ADC/hal_adc.h"
#include "MCAL_Layer/usart/hal_usart.h"
#include "MCAL_Layer/EEPROM/hal_eeprom.h"
#include "MCAL_Layer/CCP/hal_ccp.h"
#include "MCAL_Layer/Timer2/hal_timr2.h"
#include "MCAL_Layer/Interrupt/mcal_external_interrupt.h"

void Timer0_DefaultInterruptHandler(void);
void usart_module_int_init(void);
void EUSART_RxDefaultInterruptHandler (void);

uint16 pot_res;
uint16 pot_res_percentage;
uint8 MCU1_Command;
volatile uint8 normal_temp_flag = 0;
volatile uint8 intermediate_temp_flag = 0;
volatile uint8 high_temp_flag = 0;
volatile uint8 emergency_state_flag = 0;
volatile uint8 abnormal_state_flag = 0;
volatile uint8 stop_machine_flag = 0;
volatile uint8 rec_uart_data;
timer2_t timer2_obj;
ccp_t ccp1_obj;
ccp_t ccp2_obj;
uint8 prev_state = 0xFF;
uint8 current_state = 0;
volatile uint8 timer0_abnormal_counter_500ms = 0;
uint8 state_set = 0;


interrupt_INTx_t INT0_obj = {
.EXT_InterruptHandler = NULL,
.edge = INTERRUPT_RISING_EDGE,
.source = INTERRUPT_EXTERNAL_INT0,
.priority = INTERRUPT_HIGH_PRIORITY,
.mcu_pin.port = PORTB_INDEX,
.mcu_pin.pin = GPIO_PIN0,
.mcu_pin.direction = GPIO_DIRECTION_INPUT,
};

timer0_t timer0_timer_obj = {
    .TMR0_InterruptHandler = Timer0_DefaultInterruptHandler,
    .timer0_mode = TIMER0_TIMER_MODE,
    .timer0_register_size = TIMER0_16BIT_REGISTER_MODE,
    .prescaler_enable = TIMER0_PRESCALER_ENABLE_CFG,
    .prescaler_value = TIMER0_PRESCALER_DIV_BY_16,
    .timer0_preload_value = 3036
};

adc_conf_t adc1 = {
.ADC_InterruptHandler = NULL,
.acquisition_time = ADC_12_TAD,
.adc_channel = ADC_CHANNEL_AN0,
.conversion_clock = ADC_CONVERSION_CLOCK_FOSC_DIV_16,
.result_format = ADC_RESULT_RIGHT,
.voltage_reference = ADC_VOLTAGE_REFERENCE_DISABLED


};

led_t led_red = {.port_name = PORTD_INDEX, .pin = GPIO_PIN0, .led_status = GPIO_LOW};
led_t led_yellow = {.port_name = PORTD_INDEX, .pin = GPIO_PIN1, .led_status = GPIO_LOW};
led_t led_green = {.port_name = PORTD_INDEX, .pin = GPIO_PIN2, .led_status = GPIO_LOW};
/*buzzer operates same as a led*/
led_t buezzer = {.port_name = PORTD_INDEX, .pin = GPIO_PIN3, .led_status = GPIO_LOW};




int main() { 
    led_initialize(&led_red);
    led_initialize(&led_yellow);
    led_initialize(&led_green);
    led_initialize(&buezzer);  
    ADC_Init(&adc1);
    Interrupt_INTx_Init(&INT0_obj);   
    usart_module_int_init();
    Timer0_Init(&timer0_timer_obj);
    
    ccp1_obj.ccp_inst = CCP1_INST;
    ccp1_obj.CCP1_InterruptHandler = NULL;
    ccp1_obj.ccp_mode = CCP_PWM_MODE_SELECTED;
    ccp1_obj.PWM_Frequency = 50;
    ccp1_obj.ccp_pin.port = PORTC_INDEX;
    ccp1_obj.ccp_pin.pin = GPIO_PIN2;
    ccp1_obj.ccp_pin.direction = GPIO_DIRECTION_OUTPUT;
    ccp1_obj.timer2_prescaler_value = CCP_TIMER2_PRESCALER_DIV_BY_1;
    ccp1_obj.timer2_postscaler_value = CCP_TIMER2_POSTSCALER_DIV_BY_1;
     CCP_Init(&ccp1_obj);
    
    ccp2_obj.ccp_inst = CCP2_INST;
    ccp2_obj.CCP1_InterruptHandler = NULL;
    ccp2_obj.ccp_mode = CCP_PWM_MODE_SELECTED;
    ccp2_obj.PWM_Frequency = 500;
    ccp2_obj.ccp_pin.port = PORTC_INDEX;
    ccp2_obj.ccp_pin.pin = GPIO_PIN1;
    ccp2_obj.ccp_pin.direction = GPIO_DIRECTION_OUTPUT;
    ccp2_obj.timer2_prescaler_value = CCP_TIMER2_PRESCALER_DIV_BY_1;
    ccp2_obj.timer2_postscaler_value = CCP_TIMER2_POSTSCALER_DIV_BY_1;
    CCP_Init(&ccp2_obj);
    
    timer2_obj.TMR2_InterruptHandler = NULL;
    timer2_obj.timer2_prescaler_value = TIMER2_PRESCALER_DIV_BY_1;
    timer2_obj.timer2_postscaler_value = TIMER2_POSTSCALER_DIV_BY_1;
    timer2_obj.timer2_preload_value = 0;
    Timer2_Init(&timer2_obj);
       
    CCP_PWM_Set_Duty(&ccp2_obj, 0);    
    CCP_PWM_Start(&ccp2_obj);
    CCP_PWM_Start(&ccp1_obj);
  //  CCP_PWM_Set_Duty(&ccp1_obj, 0);    
   // CCP_PWM_Start(&ccp1_obj);
    uint8 speed_value_send[5];
  
    while(1){
           /*checking on the flag set and do the functions of the state depending on the flag */
        if ( 1 == normal_temp_flag) {
            
            //CCP_PWM_Set_Duty(&ccp1_obj, 100);
       ADC_GetConversion_Blocking(&adc1,ADC_CHANNEL_AN0, &pot_res);
       pot_res_percentage = pot_res / 10;
       if (stop_machine_flag == 0) {
          CCP_PWM_Start(&ccp2_obj); 
       CCP_PWM_Set_Duty(&ccp2_obj, pot_res_percentage);
       }
       else if (stop_machine_flag == 1) {
       CCP_PWM_Stop(&ccp2_obj);
       }
       convert_uint16_to_string(pot_res_percentage,speed_value_send);
          
            led_turn_on(&led_green);
            led_turn_off(&led_red);
            led_turn_off(&led_yellow);
            led_turn_off(&buezzer);
            CCP_PWM_Stop(&ccp1_obj);      
        }
        else if (1 == intermediate_temp_flag) {
            // CCP_PWM_Set_Duty(&ccp1_obj,0);
           //  CCP_PWM_Stop(&ccp1_obj);
             
       ADC_GetConversion_Blocking(&adc1,ADC_CHANNEL_AN0, &pot_res);
       pot_res_percentage = pot_res / 10;
       if (stop_machine_flag == 0) {
           CCP_PWM_Start(&ccp2_obj);
       CCP_PWM_Set_Duty(&ccp2_obj, pot_res_percentage);
       }
       else if (stop_machine_flag == 1) {
       CCP_PWM_Stop(&ccp2_obj);
       }
       convert_uint16_to_string(pot_res_percentage,speed_value_send);
       
            led_turn_on(&led_yellow);
            led_turn_off(&led_red);
            led_turn_off(&led_green);
            led_turn_off(&buezzer);
            CCP_PWM_Stop(&ccp1_obj);                              
        }
        else if ( 1 == high_temp_flag) {
           //  CCP_PWM_Set_Duty(&ccp1_obj, 0);
       ADC_GetConversion_Blocking(&adc1,ADC_CHANNEL_AN0, &pot_res);
       pot_res_percentage = pot_res / 10;
       if (stop_machine_flag == 0) {
           CCP_PWM_Start(&ccp2_obj);
       CCP_PWM_Set_Duty(&ccp2_obj, pot_res_percentage);
       }
       else if (stop_machine_flag == 1) {
       CCP_PWM_Stop(&ccp2_obj);
       }
       convert_uint16_to_string(pot_res_percentage,speed_value_send);
          
            led_turn_on(&led_red);
            led_turn_off(&led_green);
            led_turn_off(&led_yellow);
            led_turn_off(&buezzer);
           CCP_PWM_Stop(&ccp1_obj);
                                      
        }        
        else if ( 1 == emergency_state_flag) {
            
             ADC_GetConversion_Blocking(&adc1,ADC_CHANNEL_AN0, &pot_res);
       pot_res_percentage = pot_res / 10;
      if (stop_machine_flag == 0) {
          CCP_PWM_Start(&ccp2_obj);
       CCP_PWM_Set_Duty(&ccp2_obj, pot_res_percentage);
       }
       else if (stop_machine_flag == 1) {
       CCP_PWM_Stop(&ccp2_obj);
       }
       convert_uint16_to_string(pot_res_percentage,speed_value_send);                 
            led_turn_on(&led_red);
            led_turn_off(&led_green);
            led_turn_off(&led_yellow);
            led_turn_on(&buezzer);
          //  CCP_PWM_Stop(&ccp1_obj);                                          
        }
        else if ( 1 == abnormal_state_flag) {          
          
              
              if (state_set == 1) {
              led_turn_off(&led_green);
            led_turn_off(&led_yellow);
            led_turn_on(&buezzer);
            CCP_PWM_Stop(&ccp2_obj);
            CCP_PWM_Start(&ccp1_obj);
            CCP_PWM_Start(&ccp1_obj);
            CCP_PWM_Set_Duty(&ccp1_obj, 0);
              state_set = 0;
              }
            
            CCP_PWM_Set_Duty(&ccp1_obj,100);
            led_turn_toggle(&led_red);
            
                                 
          
                               
        }
        
        else {/*nothing*/}              
    }          
    return (EXIT_SUCCESS);
}

void Timer0_DefaultInterruptHandler(void){
    
    if (abnormal_state_flag == 1) {
        timer0_abnormal_counter_500ms++;
    }
    else {
        timer0_abnormal_counter_500ms =0;
    }   
}

void usart_module_int_init(void){   
    usart_t usart_obj;
    usart_obj.baudrate = 9600;
    usart_obj.baudrate_gen_gonfig = BAUDRATE_ASYN_8BIT_lOW_SPEED;   
    usart_obj.usart_tx_cfg.usart_tx_enable = EUSART_ASYNCHRONOUS_TX_ENABLE;
    usart_obj.usart_tx_cfg.usart_tx_interrupt_enable = EUSART_ASYNCHRONOUS_INTERRUPT_TX_ENABLE;
    usart_obj.usart_tx_cfg.usart_tx_9bit_enable = EUSART_ASYNCHRONOUS_9Bit_TX_DISABLE;
    usart_obj.usart_rx_cfg.usart_rx_enable = EUSART_ASYNCHRONOUS_RX_ENABLE;
    usart_obj.usart_rx_cfg.usart_rx_interrupt_enable = EUSART_ASYNCHRONOUS_INTERRUPT_RX_ENABLE;
    usart_obj.usart_rx_cfg.usart_rx_9bit_enable = EUSART_ASYNCHRONOUS_9Bit_RX_DISABLE;
    usart_obj.EUSART_TxDefaultInterruptHandler = NULL;
    usart_obj.EUSART_RxDefaultInterruptHandler = EUSART_RxDefaultInterruptHandler;
    usart_obj.EUSART_FramingErrorHandler = NULL;
    usart_obj.EUSART_OverrunErrorHandler = NULL;   
     EUSART_ASYNC_Init(&usart_obj);
}

void EUSART_RxDefaultInterruptHandler (void){
    /*checking on the command ssent by MCU1 and set the flag of the state and clear the other flags*/
    EUSART_ASYNC_ReadByteNonBlocking(&MCU1_Command);
    if (MCU1_Command == CMD_ENTER_NORMAL_TEMP_STATE) {
            normal_temp_flag = 1; 
            intermediate_temp_flag = 0;
            high_temp_flag = 0;
            emergency_state_flag = 0;
            abnormal_state_flag = 0;
                     
        }
        else if (MCU1_Command == CMD_ENTER_INTERMEDIATE_TEMP_STATE) {
            normal_temp_flag = 0; 
            intermediate_temp_flag = 1;
            high_temp_flag = 0;
            emergency_state_flag = 0;
            abnormal_state_flag = 0;
            
        }
        else if (MCU1_Command == CMD_ENTER_HIGH_TEMP_STATE) {
            normal_temp_flag = 0; 
            intermediate_temp_flag = 0;
            high_temp_flag = 1;
            emergency_state_flag = 0;
            abnormal_state_flag = 0;
               
        }
        else if (MCU1_Command == CMD_ENTER_EMERGENCY_STATE) {
            normal_temp_flag = 0; 
            intermediate_temp_flag = 0;
            high_temp_flag = 0;
            emergency_state_flag = 1;
            abnormal_state_flag = 0;
            
        }
        else if (MCU1_Command == CMD_ENTER_ABNORMAL_STATE) {
            normal_temp_flag = 0; 
            intermediate_temp_flag = 0;
            high_temp_flag = 0;
            emergency_state_flag = 0;
            abnormal_state_flag = 1;
            
            state_set = 1;
        }
        else if (MCU1_Command == CMD_STOP_MACHINE) {       
            
            stop_machine_flag = 1;
        }
        else if (MCU1_Command == CMD_START_MACHINE){
                   
            
            stop_machine_flag = 0;
        }
}




Std_ReturnType convert_uint16_to_string(uint16 value, uint8 *str){
    Std_ReturnType ret = E_OK;
    uint8 Temp_String[6] = {0};
    uint8 DataCounter = 0;
    if(NULL == str){
        ret = E_NOT_OK;
    }
    else{    
        memset(str, ' ', 5);
        str[5] = '\0';
        sprintf((char *)Temp_String, "%i", value);
        while(Temp_String[DataCounter] != '\0'){
            str[DataCounter] = Temp_String[DataCounter]; 
            DataCounter++;
        }
    }
    return ret;
}

