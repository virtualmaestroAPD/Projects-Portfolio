#include "menu.h"
#include "ILI9341.h"
#include "font_ubuntu_mono_24.h"
#include "rtc.h"
#include "delay.h"
#include "stm32f4xx.h"

#include <stdio.h>
#include <string.h>

/* -------- Global state -------- */
volatile MenuState current_state = MAIN_MENU;
volatile EditField current_field = FIELD_NONE;

volatile uint8_t hours   = 0;
volatile uint8_t minutes = 0;
volatile uint8_t seconds = 0;
volatile uint8_t day     = 1;
volatile uint8_t month   = 1;
volatile uint8_t year    = 24;   /* 0–99: “20yy” if you want */
extern volatile uint32_t g_menu_idle_ms;

/* Layout */
#define BAND_H   26u
#define TIME_Y   120u
#define DATE_Y   150u
#define EDIT_Y   180u

static void draw_text(uint16_t x, uint16_t y,
                      const char *text, uint16_t color)
{
    Draw_String_BG(x, y, (char *)text, color, BLACK, &font_ubuntu_mono_24);
}

/* -------- Time & Date display -------- */
static void display_time(void)
{
    char buffer[32];
    sprintf(buffer, "Time: %02u:%02u:%02u",
            (unsigned)hours, (unsigned)minutes, (unsigned)seconds);

    Fill_Rect(0, TIME_Y, TFT_WIDTH, BAND_H, BLACK);
    draw_text(10, TIME_Y, buffer, GREEN);
}

static void display_date(void)
{
    char buffer[32];
    sprintf(buffer, "Date: %02u/%02u/%02u",
            (unsigned)day, (unsigned)month, (unsigned)year);

    Fill_Rect(0, DATE_Y, TFT_WIDTH, BAND_H, BLACK);
    draw_text(10, DATE_Y, buffer, GREEN);
}

/* -------- Edit banner (which field?) -------- */
void Menu_UpdateEditBanner(void)
{
    const char *msg = NULL;

    if (current_state == SET_TIME)
    {
        switch (current_field)
        {
        case FIELD_SECONDS: msg = "Editing: SECONDS"; break;
        case FIELD_MINUTES: msg = "Editing: MINUTES"; break;
        case FIELD_HOURS:   msg = "Editing: HOURS";   break;
        default: break;
        }
    }
    else if (current_state == SET_DATE)
    {
        switch (current_field)
        {
        case FIELD_DAY:   msg = "Editing: DAY";   break;
        case FIELD_MONTH: msg = "Editing: MONTH"; break;
        case FIELD_YEAR:  msg = "Editing: YEAR";  break;
        default: break;
        }
    }

    Fill_Rect(0, EDIT_Y, TFT_WIDTH, BAND_H, BLACK);
    if (msg != NULL)
    {
        draw_text(10, EDIT_Y, msg, YELLOW);
    }
}

/* -------- Screens -------- */
void Menu_DisplayMain(void)
{
    Fill_Screen(BLACK);
    draw_text(0, 20, "=== CLOCK MENU ===", GREEN);
    draw_text(0, 50, "Press to set TIME & DATE", GREEN);

    display_time();
    display_date();
}

void Menu_DisplaySetTime(void)
{
    Fill_Screen(BLACK);
    draw_text(0, 20, "--- SET TIME ---", GREEN);
    draw_text(0, 50, "Rotate: change value", GREEN);
    draw_text(0, 80, "Press: next field", GREEN);

    Menu_UpdateEditBanner();
    display_time();
    display_date();
}

void Menu_DisplaySetDate(void)
{
    Fill_Screen(BLACK);
    draw_text(0, 20, "--- SET DATE ---", GREEN);
    draw_text(0, 50, "Rotate: change value", GREEN);
    draw_text(0, 80, "Press: next field", GREEN);

    Menu_UpdateEditBanner();
    display_time();
    display_date();
}

/* -------- Init -------- */
void Menu_Init(void)
{
    /* Read current RTC values at boot */
    (void)RTC_GetTime((uint8_t *)&hours,
                      (uint8_t *)&minutes,
                      (uint8_t *)&seconds);

    (void)RTC_GetDate((uint8_t *)&day,
                      (uint8_t *)&month,
                      (uint8_t *)&year);

    current_state = MAIN_MENU;
    current_field = FIELD_NONE;

    Menu_DisplayMain();
}

/* -------- Field adjustment (time + date) -------- */
void Menu_OneSecondTick(void)
{
    // Don't auto-refresh while the user is editing time or date,
    // otherwise the RTC read will fight with the encoder changes.
    if (current_state == SET_TIME || current_state == SET_DATE)
        return;

    // In ANY other state (MAIN_MENU, TIME_SET, DATE_SET, etc.)
    // read the RTC and update the time shown on the LCD.
    if (RTC_GetTime((uint8_t *)&hours,
                    (uint8_t *)&minutes,
                    (uint8_t *)&seconds) == 0)
    {
        display_time();
    }
}

static void adjust_field(int8_t dir)
{
    switch (current_field)
    {
    case FIELD_SECONDS:
        if (dir > 0) seconds = (uint8_t)((seconds + 1u) % 60u);
        else         seconds = (seconds == 0u) ? 59u : (uint8_t)(seconds - 1u);
        break;

    case FIELD_MINUTES:
        if (dir > 0) minutes = (uint8_t)((minutes + 1u) % 60u);
        else         minutes = (minutes == 0u) ? 59u : (uint8_t)(minutes - 1u);
        break;

    case FIELD_HOURS:
        if (dir > 0) hours = (uint8_t)((hours + 1u) % 24u);
        else         hours = (hours == 0u) ? 23u : (uint8_t)(hours - 1u);
        break;

    case FIELD_DAY:
        if (dir > 0) {
            day++;
            if (day > 31u) day = 1u;
        } else {
            if (day <= 1u) day = 31u;
            else day--;
        }
        break;

    case FIELD_MONTH:
        if (dir > 0) {
            month++;
            if (month > 12u) month = 1u;
        } else {
            if (month <= 1u) month = 12u;
            else month--;
        }
        break;

    case FIELD_YEAR:
        if (dir > 0) year = (uint8_t)((year + 1u) % 100u);      /* 0–99 */
        else         year = (uint8_t)((year == 0u) ? 99u : (year - 1u));
        break;

    default:
        break;
    }
}

/* -------- Encoder using TIM1 in hardware encoder mode -------- */
/* PA8 = TIM1_CH1 (A), PA9 = TIM1_CH2 (B), TIM1->CNT holds position */
void Menu_Update(void)
{
    static int16_t last_cnt = 0;
    static uint8_t init_done = 0;

    /* Initialise baseline counter the first time */
    if (!init_done)
    {
        last_cnt  = (int16_t)TIM1->CNT;
        init_done = 1;
    }

    int16_t cnt  = (int16_t)TIM1->CNT;
    int16_t diff = cnt - last_cnt;
    last_cnt     = cnt;

    /* Only react to encoder while in editing modes */
    if (current_state != SET_TIME && current_state != SET_DATE)
    {
        return;
    }

    if (diff == 0)
    {
        return;  // no movement
    }

    /* Convert movement into +1/-1 step: CW vs CCW
       If direction feels backwards, swap the signs. */
    int8_t dir = (diff > 0) ? +1 : -1;

    adjust_field(dir);

    /* User activity: reset menu idle timer so we don't auto-exit */
    g_menu_idle_ms = 0;

    /* Redraw changed value */
    if (current_state == SET_TIME)
        display_time();
    else
        display_date();
}
