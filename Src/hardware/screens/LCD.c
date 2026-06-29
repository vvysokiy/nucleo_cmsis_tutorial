#include "LCD.h"

#include "board_config.h"
#include "i2c.h"
#include "sys_tick_config.h"

#define LCD_RS  0x01   // P0
#define LCD_RW  0x02   // P1
#define LCD_EN  0x04   // P2
#define LCD_BL  0x08   // P3 (подсветка)

static void lcdWrite4(uint8_t nibble, uint8_t rs) {
    uint8_t b = (nibble & 0xF0) | LCD_BL | (rs ? LCD_RS : 0);
    uint8_t hi = b | LCD_EN, lo = b & ~LCD_EN;
    i2cWrite(SCRN_I2C_PORT, SCRN_LCD_I2C_ADDR, &hi, 1);   // E=1
    i2cWrite(SCRN_I2C_PORT, SCRN_LCD_I2C_ADDR, &lo, 1);   // E=0 — защёлкнуть
}
static void lcdByte(uint8_t v, uint8_t rs) {
    lcdWrite4(v & 0xF0, rs);       // старший ниббл
    lcdWrite4(v << 4,   rs);       // младший ниббл
}
void lcdCmd(uint8_t c)  { lcdByte(c, 0); }
void lcdData(uint8_t d) { lcdByte(d, 1); }

void lcdString(const char *s) {
    while (*s) lcdData((uint8_t)*s++);   // печатаем символы подряд с текущей позиции
}

void lcdClear(void) {
    lcdCmd(0x01);     // clear display
    delayMs(2);       // команда выполняется ~1.5 мс — ждём
}

void lcdSetCursor(uint8_t row, uint8_t col) {
    static const uint8_t rowAddr[2] = { 0x00, 0x40 };   // адреса начала строк в DDRAM
    lcdCmd(0x80 | (rowAddr[row & 1] + col));            // 0x80 = команда "set DDRAM address"
}

void lcdInit(void) {
    delayMs(50);                          // ждём, пока HD44780 поднимется после питания

    /* «магический танец» перевода в 4-бит режим (datasheet HD44780) */
    lcdWrite4(0x30, 0); delayMs(5);
    lcdWrite4(0x30, 0); delayMs(1);
    lcdWrite4(0x30, 0); delayMs(1);
    lcdWrite4(0x20, 0); delayMs(1);       // 0x2 → собственно 4-бит режим

    lcdCmd(0x28);     // function set: 4-бит, 2 строки, шрифт 5x8
    lcdCmd(0x0C);     // display on, курсор off, мигание off
    lcdCmd(0x06);     // entry mode: автоинкремент курсора, без сдвига экрана
    lcdClear();       // очистка + пауза
}