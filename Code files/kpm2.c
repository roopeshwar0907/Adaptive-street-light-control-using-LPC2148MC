//kpm2.c
#include <LPC21xx.h>
#include "types.h"
#include "defines.h"
#include "kpm_defines.h"
#include "lcd.h"
#include "lcd_definesh.h"
#include "types.h"

u8 kpmLUT[4][4]=
{
	{'1','2','3','a'},
	{'4','5','6','b'},
	{'7','8','9','c'},
	{'*','0','=','d'}
};

void InitKPM(void)
{
  //ground all row lines
	//IODIR1&=((1<<ROW0)|(1<<ROW1)|(1<<ROW2)|(1<<ROW3));
  SETBIT(IODIR1,ROW0);
	SETBIT(IODIR1,ROW1);
	SETBIT(IODIR1,ROW2);
	SETBIT(IODIR1,ROW3);
	
	// Ground all row lines initially
  IOCLR1 = (1 << ROW0) | (1 << ROW1) | (1 << ROW2) | (1 << ROW3);
  // Column lines remain inputs (pulled HIGH internally)
}	



u8 ColScan(void)
{
	u8 t;
	t=((READBIT(IOPIN1,COL0) & READBIT(IOPIN1,COL1) & READBIT(IOPIN1,COL2) & READBIT(IOPIN1,COL3)));
	return t; // Returns 0 if any key is pressed, 1 if all keys are released
}

u8 RowCheck(void)
{
	u8 r;
	
	// Grounding 0th row only
	IOCLR1 = (1 << ROW0);
	IOSET1 = (1 << ROW1) | (1 << ROW2) | (1 << ROW3);
	if(ColScan() == 0) 
		{ 
			r = 0; 
			goto last;
		}
	
	// Grounding 1st row only
	IOCLR1 = (1 << ROW1);
	IOSET1 = (1 << ROW0)|(1 << ROW2) | (1 << ROW3);
	if(ColScan() == 0)
		{ 
			r = 1; 
			goto last;
		}
	
	// Grounding 2nd row only
	IOCLR1 = (1 << ROW2);
	IOSET1 = (1 << ROW0) | (1 << ROW1) | (1 << ROW3);
	if(ColScan() == 0)
		{ 
			r = 2; 
			goto last;
		}
	
	// Grounding 3rd row only
	IOCLR1 = (1 << ROW3);
	IOSET1 = (1 << ROW0) | (1 << ROW1) | (1 << ROW2);
	if(ColScan() == 0)
		{
			r = 3; 
		}

last:
	// Reset all rows low or high as needed
	IOCLR1 = (1 << ROW0) | (1 << ROW1) | (1 << ROW2) | (1 << ROW3);
	return r; 	
}


// Identifies which column (0 to 3) has a pressed key 
u8 ColCheck(void)
{
	u8 c=0xff;
	
	if(READBIT(IOPIN1, COL0) == 0)  			// Check if Column 0 is pressed
		c = 0;                      				// Key is in Column 0
	else if(READBIT(IOPIN1, COL1) == 0) 	// Check if Column 1 is pressed
		c = 1;                      				// Key is in Column 1
	else if(READBIT(IOPIN1, COL2) == 0) 	// Check if Column 2 is pressed
		c = 2;                      				// Key is in Column 2
	else if(READBIT(IOPIN1, COL3) == 0) 	// Check if Column 3 is pressed
		c = 3;                      				// Key is in Column 3
	
	return c;                      				// Return the detected column number (0 to 3)
}


u8 KeyScan(void)
{
	 u8 r,c,keyV;	
	
		T0MR0 = 5;         //Match value in seconds
    T0PR  = 15000000 - 1;    //Prescaler: 15MHz/15000000 -> 1 tick = 1 second
    T0TC  = 0;               //Reset Timer Counter
    T0TCR = TIMER0_ENABLE;   //Enable Timer0
    //while (T0TC != T0MR0);   //Wait until TC reaches match value

		
		while((ColScan()) && T0TC<T0MR0);    // Wait until any key is pressed
		T0TCR=0;	
		
		if(T0TC>T0MR0)
		{
			return 25;
		}

	//if any key pressed,	
   r=RowCheck();           // Identify active row
	 c=ColCheck();					 // Identify active column
   
   keyV=kpmLUT[r][c];     //extract key value from LUT (Lookup character from 4x4 table)
	
   return keyV;	
}

// Reads a single-digit numeric choice (0-9) from the keypad for menu selection
u32 ReadNum(void)
{
	
	u32 keyV,sum=0;	                     // keyV holds ASCII key char; sum holds numeric digit
	while(1)
	{
		keyV=KeyScan(); 									// Wait for and read a key press from the keypad
		
		if(keyV==25)
		{
			CmdLCD(CLEAR_LCD);
			StrLCD("Timeout");
			return 25;
		}
		
		if((keyV>='0') && (keyV<='9'))	  // Check if the pressed key is a valid digit ('0'-'9')
		{
			sum = (keyV - '0');             // Convert ASCII character to integer value (0-9)
			CmdLCD(GOTO_LINE2_POS0);        // Move LCD cursor to the start of Line 2
			U32LCD(sum);                    // Display the pressed digit on the LCD
			while (ColScan() == 0);         // Wait until the user releases the key
			return sum;                     // Return the single-digit menu choice immediately
		}	
		else                              // Handle non-digit keys ('A', 'B', 'C', 'D', '*', '=')
		{
				if (keyV == 'C')              // If 'C' (Clear) is pressed
				{
						CmdLCD(CLEAR_LCD);        // Clear the LCD screen
				}
				while (ColScan() == 0);       // Wait until the user releases the key
				break;                        // Exit loop and return 0
		}

	}
	return sum;
}


// Reads up to a 2-digit number (00-99) from the keypad for Hours, Minutes, or Seconds
void ReadNum2(u32 *num,u8 *lastKey)
{
	u32 count = 0;                             // Tracks how many digits have been entered (max 2)
  *num = 0;                                  // Initialize output number to 0 before reading
	while(1)
	{
		if(count>1)  														 // Stop automatically once 2 digits have been entered
			break;	
		*lastKey=KeyScan();											 // Wait for and store the pressed key in *lastKey

		if((*lastKey>='0')&&(*lastKey<='9'))		 // Check if pressed key is a digit ('0'-'9')
		{
			count++;															 // Increment digit counter
			*num=(*num * 10)+(*lastKey-'0');			 // Shift previous digit left and add new digit
																						 // and Convert ASCII character to integer value
			CmdLCD(GOTO_LINE2_POS0);
			U32LCD(*num);
			while(ColScan()==0);
		}
		else
		{
			if(*lastKey=='c')											 // If 'C' (Clear) is pressed
			{
				CmdLCD(CLEAR_LCD);
			}
			while(ColScan()==0);									// Wait until the user releases the key
			break;																// Exit input loop early with current *num value
		}
	}
}
