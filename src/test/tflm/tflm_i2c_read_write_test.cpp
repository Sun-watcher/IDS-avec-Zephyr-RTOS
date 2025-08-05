#ifdef CONFIG_IDS_I2C_AI_API

#include "ids/IDS_tensorflow.h"

int prepare_tensorflow(){
    if (!initialize_model()) {
        printf("Erreur lors de l'intialisation du modèle \n");
        return 1;
    }
    return 0;
}
#endif

#include <zephyr/kernel.h>
#include <zephyr/device.h>
//#include <zephyr/drivers/i2c.h>
#include "drivers/i2c/IDS_i2c.h"
#include <zephyr/sys/printk.h>

#define I2C_ADDR 0x16

const struct device *i2c_dev = DEVICE_DT_GET(DT_NODELABEL(i2c0));

void write_read_test(){
    uint8_t reg[1] = {0x10};  // l’offset mémoire du Pico à lire
    uint8_t data[1] = {0};     // buffer pour stocker ce qui est lu

    while (1) {
        int ret = i2c_write(i2c_dev, reg, sizeof(reg), I2C_ADDR);
        if(ret != 0){
            printk("Erreur I2C : %d\n", ret);
        }

        ret = i2c_read(i2c_dev, data, sizeof(data), I2C_ADDR);
        if (ret == 0) {
            printk("Température : %d°C", data[0]);
            printk("\n");
        } else {
            printk("Erreur I2C : %d\n", ret);
        }

    }
}


int main(void) {
    if (!device_is_ready(i2c_dev)) {
        printk("I2C device not ready\n");
        return 0;
    }
    printk("Reussi \n");
    #ifdef CONFIG_IDS_I2C_AI_API

    prepare_tensorflow();
    
    #endif 
    printk("Reussi \n");
    write_read_test();

    return 1;
}