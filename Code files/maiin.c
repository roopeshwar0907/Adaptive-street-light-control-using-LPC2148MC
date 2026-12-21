#include<LPC21xx.h>
#include"funs.h"
#include"lcd.h"
#include"lcd_definesh.h"
#include"delay.h"
#include"kpm.h"
#include"edit.h"
volatile unsigned int flag=0;  		// Interrupt flag set to 1 by EINT0 ISR to enter RTC edit mode

int main(){
	
	InitLCD();               		// Initialize the 16x2 character LCD display
	init_eint();             		// Configure External Interrupt 0 (EINT0 on P0.1) for edge trigger
	init_rtc();              		// Initialize and start the Real-Time Clock (RTC)
	InitKPM();               		// Initialize GPIO pins for the 4x4 Matrix Keypad
	init_adc(1);             		// Initialize ADC0 Channel 0 (AD0.0 on P0.27) for LDR sensor

	IODIR0|=(1<<0);					// Configure Port 0 Pin 0 (P0.0) as an output for the LED
	
	while(1)
		{
			rtc_lcd();				// Read current HH:MM:SS from RTC and display on LCD Line 1
			
			if (flag == 1)          // Check if EINT0 button was pressed to request time edit
			{     	
            	edits();       		// Open interactive keypad menu to edit Hours, Minutes, or Seconds
            	flag = 0;      		// Clear interrupt flag after exiting edit mode
        	}
			
			led_status();			// Read LDR voltage, check time/light thresholds, and update LED & LCD
		}	
}



