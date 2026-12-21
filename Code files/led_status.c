 #include<LPC21xx.h>
#include"funs.h"
#include"lcd.h"
#include"lcd_definesh.h"

void led_status(void)
{	
	float adc_val=adc();
	
	 // Active-Low LED on P0.0: ON between 6 PM - 6 AM or when dark (LDR > 1.9V)
	if(((HOUR>17) || (HOUR<7)) && (adc_val>1.5)){
			IOCLR0=(1<<0);								//turn on active-low led 
			CmdLCD(GOTO_LINE2_POS0);
			StrLCD("LED:ON ");
			
		}
		else{
			IOSET0=(1<<0);								//turn off active-low led 
			CmdLCD(GOTO_LINE2_POS0);
			StrLCD("LED:OFF");
		}
	
}
