#include <zephyr/kernel.h>
#include <zephyr/device.h>

#include <zephyr/sys/printk.h>
#include <stdlib.h>
#if defined(CONFIG_IDS_I2C_BLOOM_API) || defined(CONFIG_IDS_I2C_SB_API) || defined(CONFIG_IDS_I2C_AI_API)
#include "drivers/i2c/IDS_i2c.h"
#else
#include <zephyr/drivers/i2c.h>
#warning "Aucune API I2C activée, IDS_i2c.h non inclus"
#endif

#define IDS_NODE DT_NODELABEL(ids_stat_based)
const struct device *i2c_dev = DEVICE_DT_GET(DT_PHANDLE(IDS_NODE, i2c_monitor));
#define I2C_ADDR 0x16

#ifdef CONFIG_IDS_I2C_SB_API
#define TRAINING_TIME (DT_PROP(IDS_NODE, training_time) * 1000)

#include "ids/IDS_stat_based.h"
#include "utils/data_generator.h"
#include <zephyr/random/random.h>

i2c_traffic_stats stats_write;
i2c_traffic_stats stats_read;
i2c_traffic_stats stats_detection_read;
i2c_traffic_stats stats_detection_write;

void i2c_stat_based_init_write_and_read(i2c_traffic_stats* stats_write, i2c_traffic_stats* stats_read){
    int64_t start = k_uptime_get();

    while (k_uptime_get() - start < TRAINING_TIME) {
        int64_t current_time = k_uptime_get();
        IDS_i2c_msg msg = generate_random_IDS_i2c_msg();
        msg.buf[0] = 0x10;
        msg.addr = I2C_ADDR;
        msg.len = 1;
        
        update_i2c_traffic_stats_write(stats_write, msg.buf, msg.len, msg.addr, start);
        free(msg.buf);

        current_time = k_uptime_get();
        msg = generate_random_IDS_i2c_msg();
        msg.buf[0] = 22 + (sys_rand8_get() % (36 - 22 + 1));
        msg.addr = I2C_ADDR;
        msg.len = 1;

        update_i2c_traffic_stats_read(stats_read, msg.buf, msg.len, msg.addr, start);
        free(msg.buf);
        k_sleep(K_MSEC(1000));
    }
}

void prepare_SBIDS(){
    create_empty_i2c_traffic_stats(&stats_read, READ);
    create_empty_i2c_traffic_stats(&stats_write, WRITE);

    printk("Debut de l'entrainement \n");
    
    uint8_t reg[1] = {0x10};  // l’offset mémoire du Pico à lire
    uint8_t data[1] = {0};     // buffer pour stocker ce qui est lu

    i2c_stat_based_init(&stats_write, &stats_read, i2c_dev, I2C_ADDR, reg, sizeof(reg), data, sizeof(data));
    printk("Fin de l'entrainement \n");

    printk("Stat de read : \n");
    print_i2c_traffics_stats(&stats_read, READ);
    printk("Stat de write : \n");
    print_i2c_traffics_stats(&stats_write, WRITE);

    create_empty_i2c_traffic_stats(&stats_detection_read, READ);
    create_empty_i2c_traffic_stats(&stats_detection_write, WRITE);
}


#endif

#ifdef CONFIG_IDS_I2C_BLOOM_API
#include "ids/bloom.h"

BloomFilter bloom;


void prepare_bloom(){
    bloom_init(&bloom);
    bloom_data_init_write_i2c(&bloom);
    bloom_data_init_read_i2c(&bloom);
    print_filter(&bloom);
}

#endif

#ifdef CONFIG_IDS_I2C_AI_API

#include "ids/IDS_tensorflow.h"

void prepare_tensorflow(){
    if (!initialize_model()) {
        return 1;
    }
}
#endif




void scan(){
    printk("Scanning I2C bus...\n");

    for (uint8_t addr = 0x00; addr < 0xFF; addr++) {
        uint8_t dummy = 0;
        int ret = i2c_write(i2c_dev, &dummy, 1, addr);
        if (ret == 0) {
            printk("Found device at 0x%02X\n", addr);
        }
        k_msleep(10);  // petite pause pour éviter de saturer le bus
    }

    printk("Scan terminé.\n");
}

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

        k_msleep(1000);
    }
}


int main(void) {
    if (!device_is_ready(i2c_dev)) {
        printk("I2C device not ready\n");
        return 0;
    }

    #ifdef CONFIG_IDS_I2C_BLOOM_API
    prepare_bloom();
    #endif

    #ifdef CONFIG_IDS_I2C_SB_API
    prepare_SBIDS();
    #endif

    write_read_test();

    return 1;
}