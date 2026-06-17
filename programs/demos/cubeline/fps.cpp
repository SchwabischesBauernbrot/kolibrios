// SPDX-License-Identifier: NOASSERTION

#include<menuet/os.h>
#include "SysCall.h"

/*******************************************************************************
    FPS DETECTION FUNCTION
    x,y - FPS output coordinates to the window
    returns the time in hundredths of a second spent on 1 cycle
*/

int time1=0;
int time2=0;
int fps1=0;
int timerend=0;

int Fps (long x, long y) // function determines the FPS
{
	int tr;

	time1 = SysCall(26,9); // determine the elapsed time of the system startup

	if (timerend==0)
	{
 	   time2=time1;
	   timerend=time1;
	}

	tr = time1 - timerend;

	if ((time1 - time2) < 100) // if less than 1 second has passed
	{
		fps1++; // increase the fps counter
	}
	else
	{
		// display fps number
		SysCall(13,(x<<16)+23,(y<<16)+7,0x00555555); // DRAW A STRIPE
    	SysCall(47,4<<16,fps1,(x<<16)+y,0xfafafa); // DISPLAY A NUMBER IN THE APPLICATION WINDOW
		fps1=0;
		time2=time1;
	}

	timerend=time1;

return tr;
}
//******************************************************************************
