/*
 * Final Project main
 * Author: Miguel de Andres and Luis Ojeda
 *
 * Modes:
 *  - MENU mode: RTC + rotary encoder + LCD time/date menu
 *  - PET  mode: virtual pet with sensors, stepper tail,
 *               buzzer, and 7-seg feeding timer.
 */

#include "stm32f4xx.h"
#include "RccConfig.h"
#include "ILI9341.h"
#include "font_ubuntu_mono_24.h"
#include "spi.h"

#include "delay.h"
#include "gpio.h"
#include "i2c.h"
#include "rtc.h"
#include "menu.h"

#include "pet_display.h"
#include "pet_logic.h"
#include "photoresistor.h"
#include "hall_sensor.h"
#include "proximity.h"
#include "stepper.h"
#include "buzzer.h"
#include "Seven_Segment.h"   // MAX7219 + feed button#
#include "servo.h"
#include "Watchdog.h"

#include <stdlib.h>

/* ---------- Global mode + inactivity timer ---------- */
/* 0 = MENU, 1 = PET */
volatile uint8_t  g_in_pet_mode   = 0;
volatile uint32_t g_menu_idle_ms  = 0;

/* current_state is defined in menu.c */
extern volatile MenuState current_state;

/* ---------- helper: set LCD to a baseline mood ---------- */
static void ShowBaselineEmotion(pet_ctx_t *pet)
{
    switch (pet->base_state)
    {
    case PET_RELAXED:
        PetDisplay_ShowRelaxed();
        break;
    case PET_HAPPY:
        PetDisplay_ShowHappy();
        break;
    case PET_HUNGRY:
        PetDisplay_ShowHungry();
        break;
    case PET_SAD:
        PetDisplay_ShowSad();
        break;
    case PET_ASLEEP:
        PetDisplay_ShowAsleep();
        break;
    default:
        PetDisplay_ShowRelaxed();
        break;
    }
}

/* ---------- Main ---------- */
int main(void)
{
    Servo_Init(); 
		SysClockConfig();
    SysTick_Init();   // for delayMS() in LCD driver

    /* ===== Common HW init ===== */
    Display_Init();        // LCD base init
    Rotate_Display(1);     // start in menu orientation
    Fill_Screen(BLACK);

    I2C1_Init_100k();      // PB8/PB9 -> RTC
    RTC_Init();

    GPIO_Init_RE();        // PA1, PA2, PA7 encoder + button (EXTI for menu)
		Encoder_Timer_Init();

    PhotoResistor_Init();  // PA0 LDR
    HallSensor_Init();     // PB1 Hall
    Proximity_Init();      // HC-SR04 (PB2 TRIG / PA6 ECHO)
    Stepper_Init();        // PC0..PC3 ULN2003
    Buzzer_Init();         // PB6 / TIM4 for buzzer PWM

		Watchdog_Init();
		HiddenButton_Init();

    SevenSeg_Init_7S();    // PB12/13/15 + PB0 (feed button), starts at 60

    /* ===== Start in MENU mode ===== */
    g_in_pet_mode  = 0;
    g_menu_idle_ms = 0;
    Menu_Init();           // draws main menu with current RTC time/date

    /* Pet context – initialise WITHOUT drawing anything yet */
    pet_ctx_t pet;
    pet.hp                = 10;           // start fully healthy
    pet.base_state        = PET_RELAXED;  // logical mood
    pet.state             = PET_RELAXED;  // what will be shown in PET mode
    pet.sleeping_override = 0;

    /* PET state helpers */
    uint32_t mood_ms         = 0;
    uint8_t  last_hall_relax = 0;
    uint8_t  was_close       = 0;   // sonar “close” latch

    uint32_t menu_sec_accum  = 0;
    uint8_t  last_in_pet     = 0;   // track mode transitions

    /* For polling the encoder button in PET mode (PA7) */
    uint8_t last_btn = 1;          // 1 = released (pull-up)

    /* Feeding timer: seconds left (0..60) and 1-s accumulator */
    uint8_t  feed_seconds      = 60;   // 1 minute
    uint32_t pet_sec_accum_ms  = 0;
		
		

		
		/* WATCHDOG: once this is set, we stop refreshing so IWDG will reset */
    uint8_t  watchdog_killed   = 0;


    while (1)
    {
			/* ===== WATCHDOG handling (runs in both modes) ===== */
        if (!watchdog_killed)
        {
            if (HiddenButton_IsPressed())
            {
                /* Debounce: confirm the press */
                delay_ms(50);
                if (HiddenButton_IsPressed())
                {
                    // Stop feeding the watchdog: reset will happen in ~10 s
                    watchdog_killed = 1;
                    Watchdog_StopRefreshing();
                }
                else
                {
                    // False blip, keep feeding
                    Watchdog_Kick();
                }
            }
            else
            {
                // Normal operation: keep system alive
                Watchdog_Kick();
            }
        }
        /* After watchdog_killed = 1, we NEVER kick again ? IWDG causes reset. */

        if (!g_in_pet_mode)
        {
            /* =========================
             * MENU MODE
             * ========================= */

            // Encoder rotation while in SET_TIME/SET_DATE
            Menu_Update();

            // 50 ms loop
            delay_ms(50);
            g_menu_idle_ms  += 50;
            menu_sec_accum  += 50;

            // Update time/date from RTC “about” every ~1 s
            if (menu_sec_accum >= 600)
            {
                menu_sec_accum = 0;
                Menu_OneSecondTick();
            }

            // Auto-exit to PET after 10 s with no activity
            if (g_menu_idle_ms >= 10000)
            {
                g_menu_idle_ms = 0;
                g_in_pet_mode  = 1;
            }

            last_in_pet = 0;
        }
        else
        {
            /* =========================
             * PET MODE
             * ========================= */

            // --- On transition MENU -> PET: init pet display + state ---
            if (!last_in_pet)
            {
                // Disable encoder button EXTI while in PET (menu logic won’t run)
                EXTI->IMR &= ~(1u << 7);

                PetDisplay_Init();     // re-init LCD for pet images (portrait etc.)

                // Baseline mood from HP
                if (pet.hp <= 2u)
                    pet.base_state = PET_SAD;
                else if (pet.hp <= 5u)
                    pet.base_state = PET_HUNGRY;
                else
                    pet.base_state = PET_RELAXED;

                pet.state             = pet.base_state;
                pet.sleeping_override = 0;
                ShowBaselineEmotion(&pet);

                mood_ms         = 0;
                last_hall_relax = 0;
                was_close       = 0;

                SevenSeg_Show2Digits_7S(feed_seconds);
                SevenSeg_ShowStatus_7S(pet.hp, pet.state);
            }

            // --- Poll encoder button PA7 to re-enter menu ---
            uint8_t btn_now = (GPIOA->IDR & (1u << 7)) ? 1u : 0u;

            // Falling edge = pressed
            if (last_btn == 1u && btn_now == 0u)
            {
                // simple debounce
                delay_ms(20);
                btn_now = (GPIOA->IDR & (1u << 7)) ? 1u : 0u;
                if (btn_now == 0u)
                {
                    // Switch to MENU mode
                    g_in_pet_mode  = 0;
                    g_menu_idle_ms = 0;

                    // Re-enable EXTI for menu button handling
                    EXTI->IMR |= (1u << 7);

                    // Menu_Init will redraw time/date screen from RTC
                    Rotate_Display(1);
                    Fill_Screen(BLACK);
                    Menu_Init();

                    // next loop iteration will run MENU branch
                    last_btn    = btn_now;
                    last_in_pet = 1;
                    continue;
                }
            }
            last_btn = btn_now;

            // ---- Read sensors ----
            uint8_t hall_relax = HallSensor_IsDetected();          // 1 = magnet present
            uint8_t dark       = PhotoResistor_IsDark();           // 1 = dark
            uint8_t dark_this_loop = dark;
            float   dist_in    = Proximity_GetDistanceInches();    // <0 or 0 = no echo
            uint8_t sonar_close = (dist_in > 0.0f && dist_in < 5.0f) ? 1u : 0u;

            /* ---- Feed button on PB0 ---- */
            if (SevenSeg_ButtonPressed_7S() && !dark_this_loop)
            {
                if (pet.hp < 10u) {
                    pet.hp++;
                }
                feed_seconds = 60;                // reset feeding timer
                SevenSeg_Show2Digits_7S(feed_seconds);
                // mood/status will be recomputed below
            }

            /* Priority 1: DARK -> pet sleeps, ignore everything else */
            if (dark)
            {
                PetLogic_ForceSleep(&pet);
                mood_ms         = 0;
                was_close       = 0;
                // no HP changes while dark; timer still counts but we skip HP loss below
            }
            else
            {
                /* We are BRIGHT here */
                PetLogic_WakeFromSleep(&pet);   // clears sleeping_override if needed

                /* ---------- Update baseline mood from HP and hall sensor ---------- */
                pet_state_t new_base;

                if (hall_relax)
                {
                    new_base = PET_RELAXED;
                }
                else if (pet.hp <= 2u)
                {
                    new_base = PET_SAD;
                }
                else if (pet.hp <= 5u)
                {
                    new_base = PET_HUNGRY;
                }
                else
                {
                    new_base = PET_RELAXED;
                }

                if (new_base != pet.base_state && !sonar_close)
                {
                    pet.base_state = new_base;
                    pet.state      = new_base;
                    ShowBaselineEmotion(&pet);
                    SevenSeg_ShowStatus_7S(pet.hp, pet.state);
                }
                else
                {
                    pet.base_state = new_base;
                }

                /* ---------- Sonar overlay: HAPPY only while close ---------- */
                if (sonar_close)
                {
                    if (!was_close)
                    {
                        was_close = 1;

                        pet.state = PET_HAPPY;
                        PetDisplay_ShowHappy();
                        SevenSeg_ShowStatus_7S(pet.hp, pet.state);

                        Buzzer_Happy();        // happy sound
                        Stepper_FullTurn();    // one 360° tail wag
                    }
                    // if already close, just stay happy; no new wag/beep
                }
                else
                {
                    if (was_close)
                    {
                        // We just left the happy zone: return to baseline mood
                        was_close = 0;
                        pet.state = pet.base_state;
                        ShowBaselineEmotion(&pet);
                        SevenSeg_ShowStatus_7S(pet.hp, pet.state);
                    }
                }
            }

            /* ---- 1-second feeding timer tick ---- */
            pet_sec_accum_ms += 50;
            if (pet_sec_accum_ms >= 1200)
            {
                pet_sec_accum_ms = 0;

                if (!dark_this_loop)
                {
                    if (feed_seconds > 0u)
                    {
                        feed_seconds--;
                    }
                    else
                    {
                        /* Timer expired: lose 1 HP and restart at 60 s */
                        if (pet.hp > 0u)
                        {
                            pet.hp--;

                            // Recompute baseline from new HP
                            if (pet.hp <= 2u)
                                pet.base_state = PET_SAD;
                            else if (pet.hp <= 5u)
                                pet.base_state = PET_HUNGRY;
                            else
                                pet.base_state = PET_RELAXED;

                            if (!sonar_close)   // only update LCD if not in HAPPY
                            {
                                pet.state = pet.base_state;
                                ShowBaselineEmotion(&pet);
                                SevenSeg_ShowStatus_7S(pet.hp, pet.state);
                            }

                            Buzzer_Sad();   // sad/hungry sound
                        }

                        feed_seconds = 60;
                    }

                    SevenSeg_Show2Digits_7S(feed_seconds);
                }
            }

            delayMS(50);    // SysTick-based delay from LCD driver
            last_in_pet = 1;
        }
    }
}


