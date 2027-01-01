#ifndef GPIO_H
#define GPIO_H

/* gpio driver (18): save, restore, interrupt setup, commands and client wrappers. */

/* Number of GPIOs. */
#ifdef BOOTLOADER
#define GPIO_COUNT 34
#else
#define GPIO_COUNT 33
#endif

/* For gpio_configure. In the first four fields 0 or 1 is written to the register and 2 leaves it alone. */
struct GpioConfig {
    unsigned char direction;
    unsigned char invert;
    unsigned char sticky;
    unsigned char reg_24;
    void (*handler)();           /* interrupt handler, or 0 */
};

/* Private data of the driver. */
struct GpioPriv {
    unsigned char *pin_map;      /* pin number of each GPIO */
    unsigned int base;           /* registers */
    void (*init)(void);          /* called first by gpio_init_hw, if set */
};

struct Driver;
struct DrvReq;

int gpio_is_valid(unsigned int slot);
int gpio_deinit_hw(void);
struct Driver *gpio_get_handle(void);
int gpio_ioctl(struct DrvReq *req);
int gpio_get_pin_number(unsigned int arg);
int gpio_int_disable(unsigned int slot);
int gpio_int_ack(unsigned int slot);
int gpio_int_pending(unsigned int arg);
int gpio_set_output(unsigned int slot, unsigned int arg);
int gpio_set_direction(unsigned int slot, unsigned int arg);
int gpio_configure(unsigned int slot, const struct GpioConfig *cfg);
void gpio_save_int_masks(const unsigned char *base);
unsigned char *gpio_restore_int_masks(unsigned char *dst);
void gpio_snapshot_regs(const unsigned char *src, unsigned char *dst);
int gpio_init_hw(struct GpioPriv *gpio);
int gpio_get_snapshot(void *ptr);
int gpio_int_enable(unsigned int slot);
int gpio_int_raw(unsigned int arg);
int gpio_get_input(unsigned int arg);
int gpio_set_reg24(unsigned int slot, unsigned int arg);
int gpio_set_sticky(unsigned int slot, unsigned int arg);
int gpio_set_invert(unsigned int slot, unsigned int arg);

#endif /* GPIO_H */
