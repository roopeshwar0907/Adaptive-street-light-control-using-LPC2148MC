#include<LPC21xx.h>
void eint0_fiq_isr(void) __irq;
extern volatile unsigned int flag;


void init_eint(void){
	

	PINSEL0&=~(3<<(1*2));                  // Clear bits 3:2 for P0.1
	PINSEL0|=(3<<2);											 // Set P0.1 as EINT0
	VICIntSelect&=~(1<<14);								 // Configure EINT0 (Channel 14) as IRQ
	VICVectCntl0=(1<<5)|14;								 // Enable slot 0 and assign to EINT0
	VICVectAddr0=(unsigned)eint0_fiq_isr;  // Set ISR address
	VICIntEnable=(1<<14);									 // Enable EINT0 in VIC
	EXTMODE = 1 << 0;                      // Edge-sensitive mode
	EXTPOLAR = 1<<0;                       // Falling-edge triggered
	EXTINT = 1 << 0;                       // Clear any pending interrupt
}

void eint0_fiq_isr(void) __irq
{
	flag=1;
	EXTINT=1<<0;    // Clear EINT0 interrupt flag
	VICVectAddr=0;	// Acknowledge interrupt in VIC
}
