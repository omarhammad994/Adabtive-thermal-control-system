/* 
 * File:   application.c
 * Author: Omar Hammad
 *Created: 25/07/2025 17:05:42
 */

#include "application.h"


void btn_pressed_action (void);
void btn_pressed_action_2 (void);

void Timer0_DefaultInterruptHandler(void);
void usart_module_int_init(void);


uint16 lm35_res;
uint16 lm35_res_cels;
uint16 lm35_prev_res_cels;
volatile uint8 rec_uart_data;
uint8 prev_state = 0xFF;
uint8 current_state = 0;
uint8 temp_value_send[5];
uint8  emergency_timer_started = 0;
uint8 last_state;
uint8 current_state_init = 0;
uint8 emergency_timer_started_beg = 0;
timer2_t timer2_obj;
ccp_t ccp1_obj;
ccp_t ccp2_obj;
volatile uint8 timer0_emergency_counter_500ms =0;


 adc_conf_t adc1 = {
.ADC_InterruptHandler = NULL,
.acquisition_time = ADC_12_TAD,
.adc_channel = ADC_CHANNEL_AN0,
.conversion_clock = ADC_CONVERSION_CLOCK_FOSC_DIV_16,
.result_format = ADC_RESULT_RIGHT,
.voltage_reference = ADC_VOLTAGE_REFERENCE_DISABLED


};


interrupt_INTx_t INT0_obj = {
.EXT_InterruptHandler = btn_pressed_action,
.edge = INTERRUPT_RISING_EDGE,
.source = INTERRUPT_EXTERNAL_INT0,
.priority = INTERRUPT_HIGH_PRIORITY,
.mcu_pin.port = PORTB_INDEX,
.mcu_pin.pin = GPIO_PIN0,
.mcu_pin.direction = GPIO_DIRECTION_INPUT,
};

interrupt_INTx_t INT1_obj = {
.EXT_InterruptHandler = btn_pressed_action_2,
.edge = INTERRUPT_RISING_EDGE,
.source = INTERRUPT_EXTERNAL_INT1,
.priority = INTERRUPT_HIGH_PRIORITY,
.mcu_pin.port = PORTB_INDEX,
.mcu_pin.pin = GPIO_PIN1,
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






int main() { 
    /*MODULES INITIALIZE*/
    ADC_Init(&adc1);
    Interrupt_INTx_Init(&INT0_obj);
    Interrupt_INTx_Init(&INT1_obj);
    usart_module_int_init();
    Timer0_Init(&timer0_timer_obj);
    /*CCP MODULE INITIALIZE TO GENERATE PWM TO FAN*/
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
    /*TIMER2 MODULE INITIALIZE FOR CCP PWM MODE*/
    timer2_obj.TMR2_InterruptHandler = NULL;
    timer2_obj.timer2_prescaler_value = TIMER2_PRESCALER_DIV_BY_1;
    timer2_obj.timer2_postscaler_value = TIMER2_POSTSCALER_DIV_BY_1;
    timer2_obj.timer2_preload_value = 0;
    Timer2_Init(&timer2_obj);
    
   // EUSART_ASYNC_WriteStringNonBlocking("PROGRAM SET\r");
    /*MCU1 reads the state to check if abnormal or not*/
    
    
    
    /*ccp start*/
    CCP_PWM_Set_Duty(&ccp2_obj, PWM_ZERO_OUTPUT);  
    CCP_PWM_Start(&ccp2_obj);
    
    /*program start point*/
    Data_EEPROM_ReadByte (0xFF,&last_state);
    while(1){
/*convert temp analog data from AN0 to digital*/
    ADC_GetConversion_Blocking(&adc1,ADC_CHANNEL_AN0, &lm35_res);   
/*Convert ADC value to temperature in Celsius (LM35 outputs 10mV/°C, ADC step = 4.88mV)*/
    lm35_res_cels = lm35_res *4.88f;
    lm35_res_cels /= 10;      
/*convert lm35 readed value to sting to send it to MCU2*/
    convert_uint16_to_string(lm35_res_cels,temp_value_send); 
    
    if (last_state == STATE_ABNORMAL_MODE) {        
       
        EUSART_ASYNC_WriteStringNonBlocking("THE MACHINE TEMP IS TOO HIGH WAIT FOR COOL DOWN \r");
        
        /* wait for abnormal condtion routine to be done*/
        while (lm35_res_cels > HIGH_STATE_MAX_VALUE) {
            
            CCP_PWM_Set_Duty(&ccp2_obj, PWM_MAX_OUTPUT );
            /*convert temp analog data from AN0 to digital*/
              ADC_GetConversion_Blocking(&adc1,ADC_CHANNEL_AN0, &lm35_res);   
        /*Convert ADC value to temperature in Celsius (LM35 outputs 10mV/°C, ADC step = 4.88mV)*/
            lm35_res_cels = lm35_res *4.88f;
             lm35_res_cels /= 10;      
             /*convert lm35 readed value to sting to send it to MCU2*/
        convert_uint16_to_string(lm35_res_cels,temp_value_send);
             if ( lm35_prev_res_cels != lm35_res_cels ) {
        /*MCU1 will send temp to MCU2 in this format "Temperature:val"  */
        EUSART_ASYNC_WriteStringNonBlocking("Temperature:");
        EUSART_ASYNC_WriteStringNonBlocking(temp_value_send);
        EUSART_ASYNC_WriteStringNonBlocking("\r");            
        lm35_prev_res_cels = lm35_res_cels;
        }
    
        }
        if (lm35_res_cels <= HIGH_STATE_MAX_VALUE ) {
        current_state =   STATE_HIGH_TEMP;
        Data_EEPROM_WriteByte(0xFF,STATE_HIGH_TEMP);
        last_state = STATE_HIGH_TEMP;
        }
        
    }
       // EUSART_ASYNC_WriteStringNonBlocking("THE ABNORMAL CONDTION ROUTINE IS FINISHED \r");
        /* after abnormal condtion routine is done set back MCU2 to high temp state*/
       // current_state =   STATE_HIGH_TEMP;
   // }
   // else {
    /*NOTHING*/  
   // }
    
    
/*send sensor temp to MCU2 only when temprature change*/
    if ( lm35_prev_res_cels != lm35_res_cels ) {
        /*MCU1 will send temp to MCU2 in this format "Temperature:val"  */
        EUSART_ASYNC_WriteStringNonBlocking("Temperature:");
        EUSART_ASYNC_WriteStringNonBlocking(temp_value_send);
        EUSART_ASYNC_WriteStringNonBlocking("\r");            
        lm35_prev_res_cels = lm35_res_cels;
        }
/*check temprature value and set the state according to it (we will switch on current_state to set the state)*/
    if (lm35_res_cels < NORMAL_STATE_MAX_VALUE){
/*set pwm on the fan to zero duty (the fan will not move)*/
        CCP_PWM_Set_Duty(&ccp2_obj, PWM_ZERO_OUTPUT);
/*set MCU2 in normal state and write normal state in EEPROM*/        
        current_state = STATE_NORMAL_TEMP;    
        Data_EEPROM_WriteByte(0xFF,STATE_NORMAL_TEMP);
        }
    else if ((lm35_res_cels > INTERMEDIATE_STATE_MIN_VALUE )&&(lm35_res_cels < INTERMEDIATE_STATE_MAX_VALUE)) {
/*set pwm on the fan according to temprature value (*2.5 to match the percantage to get it to max speed at 40)*/     
        CCP_PWM_Set_Duty(&ccp2_obj, lm35_res_cels * 2.5 );
/*set MCU2 in intermediate state and write intermediate state in EEPROM*/          
        current_state = STATE_INTERMEDIATE_TEMP;
        Data_EEPROM_WriteByte(0xFF,STATE_INTERMEDIATE_TEMP);
        }
    else if ((lm35_res_cels > HIGH_STATE_MIN_VALUE )&&(lm35_res_cels < HIGH_STATE_MAX_VALUE )) {
/*set pwm on the fan to full duty (the fan will move with max speed)*/       
        CCP_PWM_Set_Duty(&ccp2_obj, PWM_MAX_OUTPUT );
/*set MCU2 in high state and write high state in EEPROM*/         
        current_state = STATE_HIGH_TEMP;
        Data_EEPROM_WriteByte(0xFF,STATE_HIGH_TEMP);
        emergency_timer_started = ZERO_INIT;
        }   
    else if (lm35_res_cels > HIGH_STATE_MAX_VALUE ) { 
/*set pwm on the fan to full duty (the fan will move with max speed)*/             
        CCP_PWM_Set_Duty(&ccp2_obj, PWM_MAX_OUTPUT );
/*set MCU2 in emergency and emergency high state in EEPROM*/          
        current_state = STATE_EMERGENCY_MODE;
        Data_EEPROM_WriteByte(0xFF,STATE_EMERGENCY_MODE);
/*set the timer to zero to begin counting once entered emergency mode (the if condtion to set it one time)*/        
        
/*if entered emergency state for 7 seconds MCU2 will enter ABNORMAL mode*/                                                  
        if (timer0_emergency_counter_500ms == 1) {
/*set pwm on the fan to full duty (the fan will move with max speed)*/                
            CCP_PWM_Set_Duty(&ccp2_obj, PWM_MAX_OUTPUT );
            timer0_emergency_counter_500ms = ZERO_INIT;
/*set MCU2 in ABNORMAL and write ABNORMAL state in EEPROM*/            
            current_state =   STATE_ABNORMAL_MODE;
            Data_EEPROM_WriteByte(0xFF,STATE_ABNORMAL_MODE);  
/*make MCU2 follow ABNORMAL state condtion immediatly (did not switch on current_state because MCU1 will reset after setting MCU2 in ABNORMAL state )*/            
            EUSART_ASYNC_WriteByteNonBlocking(CMD_ENTER_ABNORMAL_STATE);
            EUSART_ASYNC_WriteStringNonBlocking("ENTER ABNORMAL STATE\r");
            EUSART_ASYNC_WriteStringNonBlocking("SHUTTING DOWN THE MACHINE\r");  
/*reset MCU1 using watchdog timer*/            
            WDTCONbits.SWDTEN = 1;
/*make MCU1 do nothing until reset*/            
            while (1);               
                }
         else { /*NOTHING*/ }   
        }   
/*send commands to MCU2 on state change only using switching on current_state*/
    if (current_state != prev_state ) {
        switch (current_state) {
/*MCU2 will check on code (CMD_ENTER_NORMAL_TEMP_STATE) sent by MCU1 and act according to it (more efficent than checking on string)*/            
            case STATE_NORMAL_TEMP :                     
                EUSART_ASYNC_WriteByteNonBlocking(CMD_ENTER_NORMAL_TEMP_STATE);
                EUSART_ASYNC_WriteStringNonBlocking("ENTER NORMAL TEMP STATE\r");                   
                break;                    
            case STATE_INTERMEDIATE_TEMP : 
                EUSART_ASYNC_WriteByteNonBlocking(CMD_ENTER_INTERMEDIATE_TEMP_STATE);
                EUSART_ASYNC_WriteStringNonBlocking("ENTER INTERMEDIATE TEMP STATE\r");                   
                break;                    
            case STATE_HIGH_TEMP : 
                EUSART_ASYNC_WriteByteNonBlocking(CMD_ENTER_HIGH_TEMP_STATE);
                EUSART_ASYNC_WriteStringNonBlocking("ENTER HIGH TEMP STATE\r");                    
                break;
            case STATE_EMERGENCY_MODE : 
                EUSART_ASYNC_WriteByteNonBlocking(CMD_ENTER_EMERGENCY_STATE);
                EUSART_ASYNC_WriteStringNonBlocking("ENTER EMERGENCY STATE\r");                     
            break; 
                default: ;
            }
        prev_state = current_state;
        }           
    }       
    return (EXIT_SUCCESS);
}








/*INT0 ISR (when buttton is pressed turn off machine)*/
void btn_pressed_action (void) {
    /*ability to turn off machine only in high temp state*/
        
           EUSART_ASYNC_WriteByteNonBlocking(CMD_STOP_MACHINE);
           EUSART_ASYNC_WriteStringNonBlocking("STOP MACHINE\r");
       
}

void btn_pressed_action_2 (void) {
    /*ability to turn off machine only in high temp state*/               
        EUSART_ASYNC_WriteByteNonBlocking(CMD_START_MACHINE);
        EUSART_ASYNC_WriteStringNonBlocking("START MACHINE\r");      
}


/*timer0 ISR timer0_emergency_counter_500ms increments every 500 ms */
void Timer0_DefaultInterruptHandler(void){   
    if (current_state == STATE_EMERGENCY_MODE || current_state == STATE_ABNORMAL_MODE ) {
    timer0_emergency_counter_500ms++;                
    }
    else {
        timer0_emergency_counter_500ms = 0;
    }
}
/*usart module initialize*/
void usart_module_int_init(void){
    Std_ReturnType ret = E_NOT_OK;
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
    usart_obj.EUSART_RxDefaultInterruptHandler = NULL;
    usart_obj.EUSART_FramingErrorHandler = NULL;
    usart_obj.EUSART_OverrunErrorHandler = NULL;   
    ret = EUSART_ASYNC_Init(&usart_obj);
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