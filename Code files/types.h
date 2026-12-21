typedef unsigned int u32;
typedef const char   cs8;
typedef char s8;
typedef unsigned char u8;
typedef int s32;
typedef unsigned char u8;
typedef float f32;
typedef unsigned short int u16;

// System Clock Definitions
#define FOSC        12000000                              // 12 MHz External Crystal
#define CCLK        (FOSC * 5)                            // 60 MHz CPU Clock (with PLL M = 5)
#define PCLK        (CCLK / 4)                            // 15 MHz Peripheral Clock (VPBDIV = 0x00)

// ADC Clock Macros (Max ADC clock = 4.5 MHz)
#define ADC_MAX_CLK 4500000
#define ADC_CLKDIV  ((PCLK / ADC_MAX_CLK))                // Evaluates to 3 (15MHz / (3+1) = 3.75MHz)

// Note: If PCLK is 60MHz, ((60000000 / 4500000)) = 13 (60MHz / (13+1) = 4.28MHz)

// RTC Prescaler Macros (Generates 1 Hz from PCLK)
#define RTC_PREINT  ((int)(PCLK / 32768) - 1)            // Evaluates to 456 for 15 MHz PCLK
#define RTC_PREFRAC (PCLK - ((RTC_PREINT + 1) * 32768))  // Evaluates to 25024 for 15 MHz PCLK

/*--------------------------------------------------------------------------
TIMER0 CONTROL REGISTER BIT DEFINITIONS
----------------------------------------------------------------------------*/
// T0TCR (Timer Control Register) bits
#define TIMER0_ENABLE 0x01  //Bit 0 = 1 -> Enable Timer Counter (TC) and Prescale Counter (PC)
#define TIMER0_RST    0x02  //Bit 1 = 1 -> Reset TC & PC to 0 (auto-clears after write)

// T0MCR (Match Control Register) bits
#define TIMER0_INT_ON_MR0  0x01  //Interrupt on MR0 match
#define TIMER0_RST_ON_MR0  0x02  //Reset TC on MR0 match
#define TIMER0_STOP_ON_MR0 0x04  //Stop TC on MR0 match
