/* V1 U1 W25Q128FV, PF6/7/8/9. Mode 0 GPIO SPI before the scheduler starts.
 * No erase, protection changes, RTOS calls or HAL tick dependence. */
#include "stm32f4xx.h"
#include "crash_store.h"

#define CS (1u << 6)
#define CLK (1u << 7)
#define MISO (1u << 8)
#define MOSI (1u << 9)
volatile enum StoreStatus crash_store_status;

static void select_chip(void) { GPIOF->BSRR = CS << 16; __DSB(); }
static void deselect(void) { GPIOF->BSRR = CS; __DSB(); }

static uint8_t transfer(uint8_t value)
{
    uint8_t in = 0;
    for (unsigned i = 0; i < 8; i++) {
        GPIOF->BSRR = (value & 128) ? MOSI : MOSI << 16;
        value <<= 1;
        GPIOF->BSRR = CLK;
        __DSB();
        in = (in << 1) | !!(GPIOF->IDR & MISO);
        GPIOF->BSRR = CLK << 16;
    }
    return in;
}

static uint8_t status(void)
{
    select_chip();
    transfer(0x05);
    uint8_t v = transfer(0xff);
    deselect();
    return v;
}

static int ready(void)
{
    for (unsigned i = 0; i < 10000; ++i)
        if (!(status() & 1)) return 1;
    return 0;
}

static void command(uint8_t op, uint32_t addr)
{
    select_chip();
    transfer(op);
    transfer(addr >> 16);
    transfer(addr >> 8);
    transfer(addr);
}

static int in_range(uint32_t addr, unsigned n)
{
    return addr >= CRASH_FLASH_BASE && addr < 0x1000000 && n && n <= 0x1000000-addr;
}

int crash_flash_read(uint32_t addr, void *buf, unsigned n)
{
    if (!in_range(addr, n) || !ready()) return 0;
    command(0x03, addr);
    uint8_t *p = buf;
    while (n--) *p++ = transfer(0xff);
    deselect();
    return 1;
}

int crash_flash_program(uint32_t addr, const void *buf, unsigned n)
{
    if (!in_range(addr, n) || (addr & 255)+n > 256 || !ready()) return 0;
    uint8_t check[256];
    if (!crash_flash_read(addr, check, n)) return 0;
    for (unsigned i = 0; i < n; ++i) if (check[i] != 0xff) return 0;
    select_chip();
    transfer(0x06);
    deselect();
    if (!(status() & 2)) return 0;
    command(0x02, addr);
    const uint8_t *p = buf;
    while (n--) transfer(*p++);
    deselect();
    return ready();
}

void crash_persist_boot(void)
{
    __HAL_RCC_GPIOF_CLK_ENABLE();
    GPIOF->BSRR = CS | ((CLK|MOSI) << 16);
    GPIO_InitTypeDef pin = { .Pin=CS|CLK|MOSI, .Mode=GPIO_MODE_OUTPUT_PP,
                             .Pull=GPIO_NOPULL, .Speed=GPIO_SPEED_FREQ_HIGH };
    HAL_GPIO_Init(GPIOF, &pin);
    pin.Pin = MISO;
    pin.Mode = GPIO_MODE_INPUT;
    HAL_GPIO_Init(GPIOF, &pin);
    select_chip();
    transfer(0x9f);
    uint32_t id = transfer(0xff);
    id = (id << 8) | transfer(0xff);
    id = (id << 8) | transfer(0xff);
    deselect();
    crash_store_status = id == 0xef4018 ? crash_store(&crash_record) : STORE_WRONG_DEVICE;
    GPIOF->BSRR = CS;
    HAL_GPIO_DeInit(GPIOF, CLK|MISO|MOSI);
}
