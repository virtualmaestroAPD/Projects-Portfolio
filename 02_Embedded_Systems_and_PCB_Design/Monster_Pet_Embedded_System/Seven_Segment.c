#include "Seven_Segment.h"
#include "delay.h"
#include "pet_logic.h"

/* -------- Pin mapping for MAX7219 + button --------
 *  DIN  -> PB15
 *  CLK  -> PB13
 *  CS   -> PB12
 *  BTN  -> PB0  (feed button, active-low)
 */
#define SEVSEG_PORT   GPIOB
#define PIN_DIN       15u
#define PIN_CLK       13u
#define PIN_CS        12u
#define PIN_BTN       0u

#define BIT(x)        (1u << (x))

#define DIN_HIGH()    (SEVSEG_PORT->BSRR = BIT(PIN_DIN))
#define DIN_LOW()     (SEVSEG_PORT->BSRR = (uint32_t)BIT(PIN_DIN) << 16)
#define CLK_HIGH()    (SEVSEG_PORT->BSRR = BIT(PIN_CLK))
#define CLK_LOW()     (SEVSEG_PORT->BSRR = (uint32_t)BIT(PIN_CLK) << 16)
#define CS_HIGH()     (SEVSEG_PORT->BSRR = BIT(PIN_CS))
#define CS_LOW()      (SEVSEG_PORT->BSRR = (uint32_t)BIT(PIN_CS) << 16)

/* Small inline delay for clean bit-banging */
static inline void seg_short_delay(void)
{
    __NOP(); __NOP(); __NOP(); __NOP();
}

/* Shift out 8 bits MSB-first on DIN/CLK (PB15/PB13) */
static void max7219_shift8(uint8_t b)
{
    for (int i = 7; i >= 0; --i)
    {
        if (b & (1u << i))
            DIN_HIGH();
        else
            DIN_LOW();

        seg_short_delay();
        CLK_HIGH();     // latch bit on rising edge
        seg_short_delay();
        CLK_LOW();
    }
}

/* Send one 16-bit frame: address + data */
static void MAX7219_Send_7S(uint8_t addr, uint8_t data)
{
    CS_LOW();
    max7219_shift8(addr);
    max7219_shift8(data);
    CS_HIGH();
}

/* Public initialisation: GPIO + MAX7219 config */
void SevenSeg_Init_7S(void)
{
    /* Enable GPIOB clock */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;

    /* PB12, PB13, PB15 as outputs (CS, CLK, DIN) */
    SEVSEG_PORT->MODER &= ~((3u << (PIN_CS * 2)) |
                            (3u << (PIN_CLK * 2)) |
                            (3u << (PIN_DIN * 2)));
    SEVSEG_PORT->MODER |=  ((1u << (PIN_CS * 2)) |
                            (1u << (PIN_CLK * 2)) |
                            (1u << (PIN_DIN * 2)));

    SEVSEG_PORT->OTYPER  &= ~(BIT(PIN_CS) | BIT(PIN_CLK) | BIT(PIN_DIN));
    SEVSEG_PORT->OSPEEDR |=  (3u << (PIN_CS * 2)) |
                             (3u << (PIN_CLK * 2)) |
                             (3u << (PIN_DIN * 2));
    SEVSEG_PORT->PUPDR   &= ~((3u << (PIN_CS * 2)) |
                              (3u << (PIN_CLK * 2)) |
                              (3u << (PIN_DIN * 2)));

    CS_HIGH();
    CLK_LOW();
    DIN_LOW();

    /* PB0 as input with pull-up (feed button) */
    SEVSEG_PORT->MODER &= ~(3u << (PIN_BTN * 2));
    SEVSEG_PORT->PUPDR &= ~(3u << (PIN_BTN * 2));
    SEVSEG_PORT->PUPDR |=  (1u << (PIN_BTN * 2));  // pull-up

    /* ---- MAX7219 configuration ----
       - 0x09: decode mode (digits 1 & 2 BCD, others raw)
       - 0x0A: intensity
       - 0x0B: scan limit
       - 0x0C: shutdown (1 = normal)
       - 0x0F: display test
    */
    MAX7219_Send_7S(0x0F, 0x00);  // display test off
    MAX7219_Send_7S(0x0C, 0x01);  // normal operation
    MAX7219_Send_7S(0x09, 0x03);  // decode digits 1 & 2 only
    MAX7219_Send_7S(0x0B, 0x07);  // scan limit -> use all 8 digits
    MAX7219_Send_7S(0x0A, 0x08);  // medium intensity

    /* Clear all digits (0x00 = all segments off in raw mode) */
    for (uint8_t d = 1; d <= 8; ++d)
    {
        MAX7219_Send_7S(d, 0x00);
    }

    /* Start with 60 seconds on the rightmost two digits */
    SevenSeg_Show2Digits_7S(60);
}

/* Show 0..99 as two BCD digits (tens + ones). */
void SevenSeg_Show2Digits_7S(uint8_t value)
{
    if (value > 99u) value = 99u;

    uint8_t tens  = (uint8_t)(value / 10u);
    uint8_t units = (uint8_t)(value % 10u);

    /* In decode mode, data 0..9 = digit 0..9, 0x0F = blank */
    MAX7219_Send_7S(1, units);   // rightmost digit
    MAX7219_Send_7S(2, tens);    // next digit to the left
}

/* Debounced, edge-triggered read of PB0 button (active-low).
   Returns 1 exactly once per press. */
uint8_t SevenSeg_ButtonPressed_7S(void)
{
    static uint8_t last = 1u;
    uint8_t now = (SEVSEG_PORT->IDR & BIT(PIN_BTN)) ? 1u : 0u;

    if (last == 1u && now == 0u)
    {
        /* Debounce */
        delay_ms(15);
        now = (SEVSEG_PORT->IDR & BIT(PIN_BTN)) ? 1u : 0u;
        if (now == 0u)
        {
            last = now;
            return 1u;
        }
    }

    last = now;
    return 0u;
}

/* ====================== STATUS TEXT (RLXD / HPPY / HNGR / SAD) ===================== */

/* Segment bits for raw mode (digits 3..8):
 * bit0=A, bit1=B, bit2=C, bit3=D, bit4=E, bit5=F, bit6=G, bit7=DP
 */
#define SEG_A  0x40
#define SEG_B  0x20
#define SEG_C  0x10
#define SEG_D  0x08
#define SEG_E  0x04
#define SEG_F  0x02
#define SEG_G  0x01
#define SEG_DP 0x80

/* Encode a single ASCII character into 7-segment pattern */
static uint8_t encode_char7seg(char c)
{
    switch (c)
    {
    case 'H': return SEG_B | SEG_C | SEG_E | SEG_F | SEG_G;                  // H
    case 'P': return SEG_A | SEG_B | SEG_E | SEG_F | SEG_G;                  // P
    case 'Y': return SEG_B | SEG_C | SEG_D | SEG_F | SEG_G;                  // Y
    case 'R': return SEG_A | SEG_E | SEG_F;          // R
    case 'L': return SEG_D | SEG_E | SEG_F;                                  // L
    case 'X': return SEG_B | SEG_C | SEG_E | SEG_F | SEG_G;                  // X˜H
    case 'D': return SEG_B | SEG_C | SEG_D | SEG_E | SEG_G;                  // d-like
    case 'N': return SEG_C | SEG_E | SEG_G;                                  // crude N
    case 'G': return SEG_A | SEG_C | SEG_E | SEG_F | SEG_G | SEG_D;                  // G
    case 'A': return SEG_A | SEG_B | SEG_C | SEG_E | SEG_F | SEG_G;          // A
		case 'E': return SEG_A | SEG_D | SEG_E | SEG_F | SEG_G;          // A	
    case 'S': return SEG_A | SEG_C | SEG_D | SEG_F | SEG_G;                  // S
    case ' ': return 0x00;
    default:
        return 0x00;                                                         // blank
    }
}

/* Show status word on 4 digits:
 * - hp <= 1  -> " SAD"
 * - hp == 5  -> "HNGR" (hungry)
 * - state happy -> "HPPY"
 * - otherwise   -> "RLXD"
 *
 * We put this on digits 3..6.
 */
void SevenSeg_ShowStatus_7S(uint8_t hp, pet_state_t state)
{
    char text[4];
		for (uint8_t d = 4; d <= 7; ++d)
				{
						MAX7219_Send_7S(d, 0x00);
				}

    if (hp <= 1u)
    {
        text[0] = ' ';
        text[1] = 'S';
        text[2] = 'A';
        text[3] = 'D';   //  _SAD
    }
    else if (hp == 5u)
    {
        /* HNGRY is 5 letters, we shorten to HNGR to fit 4 digits */
        text[0] = 'H';
        text[1] = 'N';
        text[2] = 'G';
        text[3] = 'R';   // HNGR
    }
    else if (state == PET_HAPPY)
    {
        text[0] = 'H';
        text[1] = 'P';
        text[2] = 'P';
        text[3] = 'Y';   // HPPY
    }
    else
    {
        /* Default relaxed */
        text[0] = 'R';
        text[1] = 'E';
        text[2] = 'L';
        text[3] = 'D';   // RLXD
    }

    /* Digits: addresses 3..6.
       We want text left-to-right when you read the display:
       [digit6][digit5][digit4][digit3] = text[0..3]
     */
    MAX7219_Send_7S(7, encode_char7seg(text[0]));
    MAX7219_Send_7S(6, encode_char7seg(text[1]));
    MAX7219_Send_7S(5, encode_char7seg(text[2]));
    MAX7219_Send_7S(4, encode_char7seg(text[3]));
}
