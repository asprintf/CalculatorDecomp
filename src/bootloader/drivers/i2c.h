#ifndef I2C_H
#define I2C_H

/* I2C driver (21), only used for the touchpad. */

struct DrvReq;
struct NuDriver;
struct Driver;

/* Synopsys DesignWare APB I2C */
struct I2cRegs {
    unsigned short ctrl, pad_02;            /* +0x00 */
    unsigned short target, pad_06;          /* +0x04 */
    unsigned int pad_08[2];
    unsigned short data, pad_12;            /* +0x10: byte to send, or I2C_DATA_READ to receive one */
    unsigned int pad_14[2];
    unsigned short scl_high, pad_1e;        /* +0x1C: fast mode, in APB cycles */
    unsigned short scl_low, pad_22;         /* +0x20 */
    unsigned int pad_24[2];
    unsigned short int_status, pad_2e;      /* +0x2C */
    unsigned short int_mask, pad_32;        /* +0x30 */
    unsigned int pad_34;
    unsigned char rx_level, pad_39[3];      /* +0x38 */
    unsigned char tx_level, pad_3d[3];      /* +0x3C */
    struct {
        unsigned short clear, pad;
    } int_clear[11];                        /* +0x40: each read clears one interrupt */
    unsigned short enable, pad_6e;          /* +0x6C */
    unsigned int status;                    /* +0x70 */
};

#define I2C_REGS  ((volatile struct I2cRegs *)0x90050000u)

#define I2C_DATA_READ        0x100u

/* status */
#define I2C_STATUS_ACTIVE    1u
#define I2C_STATUS_TX_EMPTY  4u
#define I2C_STATUS_RX_READY  8u

struct I2cConfig {
    unsigned int ctrl;              /* +0x00 */
    unsigned int target;            /* +0x04: address of the device */
    unsigned int scl_high;          /* +0x08 */
    unsigned int scl_low;           /* +0x0C */
    unsigned int int_mask;          /* +0x10 */
};

struct I2cPriv {
    struct I2cConfig *config;
};

/* driver */
int i2c_close(void);
void i2c_set_target(struct I2cPriv *i2c, unsigned short target);
int i2c_is_idle(void *unused);
int i2c_drain_rx(void *unused);
int i2c_is_tx_empty(void *unused);
int i2c_block_cmd_valid(unsigned int cmd);
int i2c_open(struct I2cPriv *i2c);
int i2c_enable(struct I2cPriv *i2c);
int i2c_disable(void);
int i2c_wait_tx_empty(void);
int i2c_wait_idle(void);
int i2c_wait_rx_drained(void);
int i2c_read_regs(unsigned char first, unsigned char last, unsigned char *dst);
int i2c_write_regs(unsigned char first, unsigned char last, const unsigned char *src);
int i2c_write_byte(unsigned char val);
int i2c_read_block(unsigned char cmd, unsigned char *dst, unsigned char len);
int i2c_write_block(unsigned char cmd, const unsigned char *src, unsigned char len);
void i2c_drv_ioctl(struct NuDriver *nu, struct DrvReq *req);

/* client */
struct Driver *i2c_get_handle(void);
int i2c_ioctl(struct DrvReq *req);
int i2c_cmd_set_target(unsigned int target);
int i2c_cmd_disable(void);
int i2c_cmd_enable(void);
int i2c_cmd_write_byte(unsigned int val);
int i2c_cmd_write_regs(unsigned int first, unsigned int last, const void *src);
int i2c_cmd_read_regs(unsigned int first, unsigned int last, void *dst);
int i2c_cmd_send(unsigned int cmd);
int i2c_cmd_write_block(unsigned int cmd, const void *src, unsigned int len);
int i2c_cmd_read_block(unsigned int cmd, void *dst, unsigned int len);

#endif /* I2C_H */
