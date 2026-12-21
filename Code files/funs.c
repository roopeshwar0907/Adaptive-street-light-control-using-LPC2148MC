#include<LPC214x.h>
#include"lcd.h"
#include"lcd_definesh.h"
#include"kpm.h"
#include"delay.h"





void init_rtc(void){
	
	/*
	SFR:CCR
        31:5           4             3:2         1               0
    ----------------------------------------------------------------------
    |          |                |          |            |                |
    | RESERVED |     CLKSRC     | RESERVED |   CTCRST   |     CLKEN      |
    | (Unused) | (Clock Source) | (Unused) | (CTC Reset)| (Clock Enable) |
    |          |                |          |            |                |
    ----------------------------------------------------------------------

    Bit 0      (CLKEN)    : 1 = Enable RTC time counters
                            0 = Disable RTC time counters (freezes time)

    Bit 1      (CTCRST)   : 1 = Reset Clock Tick Counter (CTC) to 0
                            0 = Normal counting operation

    Bits 3:2   (RESERVED) : Reserved (Do not write 1)

    Bit 4      (CLKSRC)   : 1 = Use external 32.768 kHz crystal oscillator
                            0 = Use internal PCLK prescaler (PREINT & PREFRAC)

    Bits 31:5  (RESERVED) : Reserved (Do not write 1)
	*/

	
	//CCR=1<<1;
	CCR|=(1<<0)|(1<<4);        // Enable RTC and select 32.768kHz external crystal
	// If no external crystal is present, comment out CCR|=1<<4; and uncomment below:
	/*PREINT=RTC_PREINT;     // For 15MHz PCLK
	PREFRAC=RTC_PREFRAC;*/
	
}
void init_adc(unsigned int ch){
	
	/*
		SFR :ADCR
	
					27            	26:24							  21				     19:17				 16						15:8 				     7:0
		-----------------------------------------------------------------------------------------------------------------
		|              |                  |                 |            |             |               |                |
		|	    EDGE     |      START       |       PDN       |    CLKS    |    BURST    |    CLKDIV     |      SEL       |
		|(Trigger Edge)|(Start Conversion)|(Power Down Mode)|(Resolution)|( Burst Mode)|(Clock Divisor)|(Channel Select)|
		|					     |                  |                 |            |             |               |                |
		-----------------------------------------------------------------------------------------------------------------
		
	 Bits 7:0   (SEL)    : Bit 0 = AD0.0, Bit 1 = AD0.1 ... Bit 7 = AD0.7
                         (In software-controlled mode, only 1 bit should be 1)
  
   Bits 15:8  (CLKDIV) : ADC Clock = PCLK / (CLKDIV + 1) (Must be <= 4.5 MHz)
  
   Bit 16     (BURST)  : 0 = Software-controlled conversion (11 clocks)
                         1 = Hardware repeated conversions (Burst mode)
  
   Bits 19:17 (CLKS)   : Resolution / Clocks per conversion (Burst mode only)
                         000 = 11 clocks (10-bit resolution)
  
   Bit 21     (PDN)    : 1 = ADC is operational (Power ON)
                         0 = ADC is in power-down mode (Power OFF)
  
   Bits 26:24 (START)  : (Used when BURST = 0)
                         000 = No start (stop conversion)
                         001 = Start conversion now
  
   Bit 27     (EDGE)   : Trigger Edge (Used when START = 010 to 111)
                         1 = Falling edge, 0 = Rising edge
	
	*/
	PINSEL1&=~(3<<((28-16)*2));     // Clear bits 23:22 in PINSEL1 for P0.27
	PINSEL1|=((1<<((28-16)*2)));		// Configure P0.27 as AD0.0
	AD0CR&=~(0xFFFFFF00);								// Reset ADC0 Control Register
	AD0CR|=1<<ch;										// Select ADC channel (Channel 0)
	AD0CR|=3<<8;						// Set CLKDIV to 3 (scales PCLK to <= 4.5 MHz)
	AD0CR|=1<<21;										// Power ON the ADC (PDN = 1)
}

float adc(void){
	/*
		SFR:ADGDR
		
          31          30             26:24                 15:6                5:0
    -----------------------------------------------------------------------------------
    |            |           |                   |                      |             |
    |    DONE    |  OVERRUN  |        CHN        |        RESULT        |  RESERVED   |
    |(Conv Done) |(Data Lost)|(Converted Channel)| (10-bit ADC Output)  | (Unused)    |
    |            |           |                   |                      |             |
    -----------------------------------------------------------------------------------

    Bits 5:0   (RESERVED) : Unused bits (always read as 0)

    Bits 15:6  (RESULT)   : 10-bit digital conversion result (0 to 1023)
                            (Extracted using: (AD0GDR >> 6) & 0x3FF)

    Bits 26:24 (CHN)      : Channel number (0 to 7) from which RESULT was converted

    Bit 30     (OVERRUN)  : 1 = Previous conversion data was overwritten before reading
                            0 = Normal operation

    Bit 31     (DONE)     : 1 = A/D conversion is complete (Cleared when AD0GDR is read)
                            0 = Conversion in progress / not complete
	*/

	unsigned int res;
	float v;
	AD0CR&=~(7<<24);
	AD0CR|=(1<<24);										// Start conversion
	while(((AD0GDR>>31)&1)==0);			// Wait for DONE bit
	res=((AD0GDR>>6)&0x3FF);				// Extract 10-bit result
	v=(res*3.3)/(1023);	
	//v=v*100.0;							// Convert raw voltage(0-1023) to voltage(0-3.3)
	//CmdLCD(GOTO_LINE1_POS0+9);
	//StrLCD("LDR:");
	CmdLCD(GOTO_LINE1_POS0+10);
	//U32LCD(res);
	F32LCD(v,2);
	return v;
}

void rtc_lcd(){
	CmdLCD(GOTO_LINE1_POS0);
	CharLCD((HOUR/10)+48);
	CharLCD((HOUR%10)+48);
	CharLCD(':');
	CharLCD((MIN/10)+48);
	CharLCD((MIN%10)+48);
	CharLCD(':');
	CharLCD((SEC/10)+48);
	CharLCD((SEC%10)+48);
}



void InitTimer0(void)
{
    T0TCR = TIMER0_RST;        // Reset Timer0 counters (TC & PC) to 0
    T0MCR = TIMER0_STOP_ON_MR0;// Stop Timer0 when MR0 matches TC
}



