#include "ch32fun.h"
#include "i2c_slave.h"
#include <stdio.h>

#define PIN_PKGSEL0     PA0
#define PIN_PKGSEL1     PA1
#define PIN_PKGSEL2     PA2
#define PIN_PKGSEL3     PA3
#define PIN_PKGSEL4     PA4
#define PIN_PKGSEL5     PA5
#define PIN_PKGSEL6     PA6
#define PIN_PKGSEL7     PA7
#define PIN_DIGSEL0     PB10
#define PIN_DIGSEL1     PB11

#define I2C_ADDRESS     0x69

// We can only express alphanumeric characters (D6 := ~D5)
#define PIN_CHRVAL0     PA15
#define PIN_CHRVAL1     PB3
#define PIN_CHRVAL2     PB4
#define PIN_CHRVAL3     PB5
#define PIN_CHRVAL4     PB6
#define PIN_CHRVAL5     PB7

#define PIN_SCL         PB8
#define PIN_SDA         PB9

#define CHR_PER_PKG     4

#define GPIO_PKGSEL     GPIOA
#define SHFT_PKGSEL     0
#define MASK_PKGSEL     (0x00FF << SHFT_PKGSEL)

#define GPIO_DIGSEL     GPIOB
#define SHFT_DIGSEL     10
#define MASK_DIGSEL     (0x0003 << SHFT_DIGSEL)

#define GPIO_CHRVAL     GPIOB
#define SHFT_CHRVAL     2
#define MASK_CHRVAL     (0x003F << SHFT_CHRVAL)


static void write_char(int pos, char c)
{
    int pkgnum = pos / 4;
    int chrnum = 3 - (pos % 4);

    // Select and set the digit
    GPIO_DIGSEL->OUTDR = (GPIO_DIGSEL->OUTDR & ~MASK_DIGSEL) | (chrnum << SHFT_DIGSEL);
    GPIO_CHRVAL->OUTDR = (GPIO_CHRVAL->OUTDR & ~MASK_CHRVAL) | ((c & 0x3F) << SHFT_CHRVAL);
    Delay_Ms(1);
    GPIO_PKGSEL->OUTDR = (GPIO_PKGSEL->OUTDR | MASK_PKGSEL) & ~(1 << pkgnum);
    GPIOA->OUTDR = (GPIOA->OUTDR & ~(1 << 15)) | ((c & 1) << 15);
    Delay_Ms(1);

    // Deselect all digits
    GPIO_PKGSEL->OUTDR = (GPIO_PKGSEL->OUTDR | MASK_PKGSEL);
    Delay_Ms(1);
}


static void write_str(const char *str, size_t len)
{
    for (size_t i = 0; i < 32; i++) {
        if (str[i] == '\0' || (i > len)) {
            break;
        }
        write_char(i, str[i]);
    }
}


// Characters in memory (?)
volatile uint8_t i2c_registers[32] = {0x00};


void onWrite(uint8_t reg, uint8_t length) {
    write_str(i2c_registers, sizeof(i2c_registers));
}


int main()
{
    SystemInit();

    funGpioInitAll(); // Enable GPIOs
    funPinMode(PIN_PKGSEL0, GPIO_CFGLR_OUT_10Mhz_PP);
    funPinMode(PIN_PKGSEL1, GPIO_CFGLR_OUT_10Mhz_PP);
    funPinMode(PIN_PKGSEL2, GPIO_CFGLR_OUT_10Mhz_PP);
    funPinMode(PIN_PKGSEL3, GPIO_CFGLR_OUT_10Mhz_PP);
    funPinMode(PIN_PKGSEL4, GPIO_CFGLR_OUT_10Mhz_PP);
    funPinMode(PIN_PKGSEL5, GPIO_CFGLR_OUT_10Mhz_PP);
    funPinMode(PIN_PKGSEL6, GPIO_CFGLR_OUT_10Mhz_PP);
    funPinMode(PIN_PKGSEL7, GPIO_CFGLR_OUT_10Mhz_PP);
    funPinMode(PIN_DIGSEL0, GPIO_CFGLR_OUT_10Mhz_PP);
    funPinMode(PIN_DIGSEL1, GPIO_CFGLR_OUT_10Mhz_PP);
    funPinMode(PIN_CHRVAL0, GPIO_CFGLR_OUT_10Mhz_PP);
    funPinMode(PIN_CHRVAL1, GPIO_CFGLR_OUT_10Mhz_PP);
    funPinMode(PIN_CHRVAL2, GPIO_CFGLR_OUT_10Mhz_PP);
    funPinMode(PIN_CHRVAL3, GPIO_CFGLR_OUT_10Mhz_PP);
    funPinMode(PIN_CHRVAL4, GPIO_CFGLR_OUT_10Mhz_PP);
    funPinMode(PIN_CHRVAL5, GPIO_CFGLR_OUT_10Mhz_PP);

    // Clear ALL displays
    memset(i2c_registers, 0x20, sizeof(i2c_registers));
    for (size_t i = 0; i < 32; i++) {
        write_char(i, ' ');
    }

    // Initialize I2C slave
    funPinMode(PIN_SCL, GPIO_CFGLR_OUT_10Mhz_AF_OD);
    funPinMode(PIN_SDA, GPIO_CFGLR_OUT_10Mhz_AF_OD);
    AFIO->PCFR1 |= AFIO_PCFR1_I2C1_REMAP;
    SetupI2CSlave(I2C_ADDRESS, i2c_registers, sizeof(i2c_registers), onWrite, NULL, false);
}
