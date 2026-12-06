#include "menu.h"
#include "uart.h"
#include "delay.h"
#include "ILI9341.h"
#include "font_ubuntu_mono_24.h"

volatile MenuState current_state = MAIN_MENU;
volatile TimeField current_field = FIELD_NONE;

volatile uint8_t hundredths = 0;
volatile uint8_t seconds = 0;
volatile uint8_t minutes = 0;
volatile uint8_t hours = 0;
volatile uint8_t flag = 0;

void Menu_Init(void) {
		Rotate_Display(1);
		Fill_Screen(BLACK);
    Draw_String_BG(0, 20, "Timer System Started", GREEN, BLACK, &font_ubuntu_mono_24);
    Menu_DisplayMain();
}

void Menu_DisplayMain(void) {
		Draw_String_BG(0, 20, "Timer System Started", BLACK, BLACK, &font_ubuntu_mono_24);
    //UART2_SendString("\r\n=== MAIN MENU ===\r\n");
		Draw_String_BG(0, 20, "=== MAIN MENU ===", GREEN, BLACK, &font_ubuntu_mono_24);
    //UART2_SendString("Press encoder to set time\r\n");
    Draw_String_BG(0, 45, "Press encoder to set time", GREEN, BLACK, &font_ubuntu_mono_24);
		//Draw_String_BG(0, 210, "Press encoder to set time", BLACK, BLACK, &font_ubuntu_mono_24);
    display_time();
}

void Menu_DisplaySetTime(void) {
    //UART2_SendString("\r\n--- SET TIME ---\r\n");
		Draw_String_BG(0, 70, "--- SET TIME ---", GREEN, BLACK, &font_ubuntu_mono_24);
    //UART2_SendString("Rotate to change value\r\nPress to confirm each field\r\n");
		Draw_String_BG(0, 95, "Rotate to change value", GREEN, BLACK, &font_ubuntu_mono_24);
		Draw_String_BG(0, 120, "Press to confirm", GREEN, BLACK, &font_ubuntu_mono_24);
    display_time();
}

void Menu_Update(void) {
    static uint8_t last_A = 0;
    uint8_t current_A = (GPIOA->IDR & 1);
    uint8_t current_B = (GPIOA->IDR & 2) >> 1;

    if (current_state == SET_TIME) {
        if (last_A == 0 && current_A == 1) {
            delay_ms(1);
            current_A = (GPIOA->IDR & 1);
            current_B = (GPIOA->IDR & 2) >> 1;

            if (current_A == 1) {
                int8_t dir = (current_B == 0) ? 1 : -1; // CW = +1, CCW = -1
                adjust_time(dir);
                display_time();
                while ((GPIOA->IDR & 1) != 0);
            }
        }
    }

    last_A = current_A;
}

/* ---------------- TIME ADJUSTMENT WITH LIMITS ---------------- */
void adjust_time(int8_t dir) {
    switch (current_field) {
        case FIELD_SECONDS:
            if (dir > 0)
                seconds = (seconds + 1) % 60;       // limit: 0–59
            else
                seconds = (seconds == 0) ? 59 : seconds - 1;
            break;

        case FIELD_MINUTES:
            if (dir > 0)
                minutes = (minutes + 1) % 60;       // limit: 0–59
            else
                minutes = (minutes == 0) ? 59 : minutes - 1;
            break;

        case FIELD_HOURS:
            if (dir > 0)
                hours = (hours + 1) % 24;           // limit: 0–23
            else
                hours = (hours == 0) ? 23 : hours - 1;
            break;

        default:
            break;
    }
}

/* ---------------- DISPLAY ---------------- */
void display_time(void) {
		
    if (current_state == SET_TIME && flag == 1) {
        switch (current_field) {
            case FIELD_SECONDS: 
							//UART2_SendString("Editing: Seconds\r\n"); 
							Draw_String_BG(0, 145, "Editing: Seconds\r", GREEN, BLACK, &font_ubuntu_mono_24);
							flag = 0;
						break;
            case FIELD_MINUTES: 
							//UART2_SendString("Editing: Minutes\r\n");
							Draw_String_BG(0, 145, "Editing: Seconds\r", BLACK, BLACK, &font_ubuntu_mono_24);
							Draw_String_BG(0, 145, "Editing: Minutes\r", GREEN, BLACK, &font_ubuntu_mono_24);
							flag = 0;
						break;
            case FIELD_HOURS:   
							//UART2_SendString("Editing: Hours\r\n");
							Draw_String_BG(0, 145, "Editing: Minutes\r", BLACK, BLACK, &font_ubuntu_mono_24);
							Draw_String_BG(0, 145, "Editing: Hours\r", GREEN, BLACK, &font_ubuntu_mono_24);
							flag = 0;
						break;
            default: break;
        }
    }
		if (current_state == SET_TIME){
    char buffer[64];
    sprintf(buffer, "Time: %02d:%02d:%02d", hours, minutes, seconds);
		Draw_String_BG(0, 170, buffer, GREEN, BLACK, &font_ubuntu_mono_24);
    //UART2_SendString(buffer);
		}
}

/* ---------------- PUSHBUTTON INTERRUPT ---------------- */
void EXTI9_5_IRQHandler(void) {
    if (EXTI->PR & (1 << 7)) {
        EXTI->PR |= (1 << 7);  // Clear pending bit
        delay_ms(20);           // Debouncehttps://rewards.bing.com/referandearn?form=ML2X65&OCID=ML2X65&PUBL=RewardsDO&CREA=ML2X65&msclkid=dc05b3920b881a394bfeda909a25314b

        if ((GPIOA->IDR & (1 << 7)) == 0) {
            // Button pressed logic
            if (current_state == MAIN_MENU) {
                current_state = SET_TIME;
                current_field = FIELD_SECONDS;
                //UART2_SendString("\r\n[Interrupt] Entering SET TIME mode\r\n");
								flag = 1;
                Menu_DisplaySetTime();
            }
            else if (current_state == SET_TIME) {
								flag = 1;
                // Move to next field or exit
                if (current_field == FIELD_SECONDS)
                    current_field = FIELD_MINUTES;
                else if (current_field == FIELD_MINUTES)
                    current_field = FIELD_HOURS;
                else {
                    current_field = FIELD_NONE;
                    current_state = TIME_SET;
                    UART2_SendString("\r\n[Interrupt] Time saved! Returning to MAIN MENU\r\n");
                    Menu_DisplayMain();
                }
                display_time();
            }

            // Wait until released
            while ((GPIOA->IDR & (1 << 7)) == 0);
        }
    }
}

/* ====================== GET TIME (BLOCKING FUNCTION) ====================== */
void Menu_GetTime(uint8_t *h, uint8_t *m, uint8_t *s)
{
    // Enter SET_TIME mode
    //current_state = SET_TIME;
    //current_field = FIELD_SECONDS;
    //flag = 1;
    //Menu_DisplaySetTime();

    // Keep looping until all fields are set
    while (current_state == SET_TIME || current_state == MAIN_MENU) {
        Menu_Update(); // check for encoder rotation
    }

    // Return the set values
    *h = hours;
    *m = minutes;
    *s = seconds;
}

