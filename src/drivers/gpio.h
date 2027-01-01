#ifndef GPIO_H
#define GPIO_H

/* gpio driver (18): save, restore, interrupt setup, commands and client wrappers. */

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

struct DrvReq;

int gpio_is_valid(unsigned int slot);
int gpio_deinit_hw(void);
void *gpio_get_handle(void);
int gpio_ioctl(struct DrvReq *req);
int gpio_get_pin_number(unsigned int arg);
int gpio_int_disable(unsigned int slot);
int gpio_int_ack(unsigned int slot);
int gpio_int_pending(unsigned int arg);
int gpio_set_output(unsigned int slot, unsigned int arg);
int gpio_set_direction(unsigned int slot, unsigned int arg);
int gpio_configure(unsigned int slot, const struct GpioConfig *cfg);

#endif /* GPIO_H */
