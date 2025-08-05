
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/printk.h>
#include <inttypes.h>
#include <errno.h>

#define GPIO_NODE  DT_NODELABEL(gpio0)  
#define CS_PIN 26                

static const struct device* gpio_dev;

static inline void report_level(const char *msg, int val)
{
    printk("%s level reads: %d (%s)\n",
           msg, val, val ? "HIGH" : "LOW");
}

void main(void)
{
    gpio_dev = DEVICE_DT_GET(GPIO_NODE);
    if (!device_is_ready(gpio_dev)) {
        printk("ERROR: GPIO0 not ready!\n");
        return;
    }

    int err = gpio_pin_configure(gpio_dev, CS_PIN,
                                 GPIO_OUTPUT_HIGH);  
    if (err) {
        printk("gpio_pin_configure failed (%d)\n", err);
        return;
    }

    uint32_t cnt = 0;
    printk("=== micro:bit P18 toggle (verbose) ===\n");

    while (1) {
        uint32_t now = k_uptime_get_32();
        int val_out = (cnt & 1) ? 0 : 1;         

        printk("[%08" PRIu32 " ms] Cycle #%" PRIu32 "\n", now, cnt);


        gpio_pin_set(gpio_dev, CS_PIN, val_out);
        printk("  wrote %d (%s)\n", val_out, val_out ? "HIGH" : "LOW");


        int val_in = gpio_pin_get(gpio_dev, CS_PIN);
        report_level("  after write,", val_in);

        k_msleep(500);
        cnt++;
    }
}