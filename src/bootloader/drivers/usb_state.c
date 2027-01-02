/* CFLAGS: -Os -fstack-protector */
/* Is one of the two USB ports in use? */

#include "usb_state.h"

/* Registers of the Faraday FOTG210 (USB host and device). */
struct UsbRegs {
    unsigned int pad_00[5];
    unsigned int status;            /* +0x014: of the host controller, USB_STS_* */
    unsigned int pad_18[6];
    unsigned int port;              /* +0x030: of the host controller, bit 0 = something is connected */
    unsigned int pad_34[19];
    unsigned int otg;               /* +0x080: USB_OTG_* */
    unsigned int pad_84[79];
    unsigned int dev_test;          /* +0x1C0: bits 0-4 */
    unsigned int pad_1c4[90];
    unsigned int dev_line;          /* +0x32C: bits 0-4, all set = idle */
    unsigned int dev_mode;          /* +0x330: bit 0 */
};

#define USB0 ((volatile struct UsbRegs *)0xB0000000u)
#define USB1 ((volatile struct UsbRegs *)0xB4000000u)

#define USB_STS_SCHEDULES  0x0000C000u      /* the periodic or the asynchronous schedule runs */
#define USB_OTG_VBUS       0x00080000u
#define USB_OTG_DEVICE     0x00100000u      /* clear = host */

int usb_is_active(void)
{
    unsigned int otg;

    otg = USB0->otg;
    if (!(otg & USB_OTG_DEVICE)) {
        if ((USB0->port & 1) && (USB0->status & USB_STS_SCHEDULES))
            return 1;
    } else if (otg & USB_OTG_VBUS) {
        if (USB0->dev_mode & 1) {
            if ((USB0->dev_line & 0x1F) != 0x1F)
                return 1;
        } else if (USB0->dev_test & 0x1F) {
            return 1;
        }
    }
    otg = USB1->otg;
    if (!(otg & USB_OTG_DEVICE)) {
        if (USB1->port & 1)
            return (USB1->status & USB_STS_SCHEDULES) != 0;
    } else if (otg & USB_OTG_VBUS) {
        if (USB1->dev_mode & 1)
            return (USB1->dev_line & 0x1F) != 0x1F;
        return (USB1->dev_test & 0x1F) != 0;
    }
    return 0;
}
