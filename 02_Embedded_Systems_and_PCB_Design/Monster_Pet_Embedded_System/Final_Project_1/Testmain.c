/*
 * Author: Miguel de Andres
 * This code displays a full sized emotion of the pet on the lcd
 */

#include "ILI9341.h"
#include "RccConfig.h"
#include "font_ubuntu_mono_24.h"
#include "my_photos.h"
#include "spi.h"
#include <stdlib.h>
#include <stm32f446xx.h>


int main(void)
{


	
    SysClockConfig(); // This line enables the clock config function to max out SPI1 clock to 45 MHZ

    Display_Init(); // Initializes the LCD
		
		delayMS(10);
    Fill_Screen(BLACK);
	  Rotate_Display(0);                 // keep controller in portrait
		Fill_Screen(BLACK);
		Draw_Bitmap_Fullscreen_Rot(&contentoimg, 1);  // 1 = 90° CW (landscape)
		
	
		
		
      while (1)
    {

    }
} 





//// EOF


