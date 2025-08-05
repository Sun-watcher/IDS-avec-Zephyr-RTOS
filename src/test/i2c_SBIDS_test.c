#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/logging/log.h>
#include <stdio.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/random/random.h>
#include <stdlib.h>

#include "ids/IDS_stat_based.h"

#include "utils/data_generator.h"

LOG_MODULE_REGISTER(i2c_example, LOG_LEVEL_INF);

#define IDS_NODE DT_NODELABEL(ids_stat_based)
const struct device *i2c_dev = DEVICE_DT_GET(DT_PHANDLE(IDS_NODE, i2c_monitor));
#define TRAINING_TIME (DT_PROP(IDS_NODE, training_time) * 1000)
#define SLAVE_ADDR 0x16

i2c_traffic_stats stats_write;
i2c_traffic_stats stats_read;
i2c_traffic_stats stats_detection_read;
i2c_traffic_stats stats_detection_write;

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

void i2c_stat_based_init_write_and_read(i2c_traffic_stats* stats_write, i2c_traffic_stats* stats_read){
    int64_t start = k_uptime_get();

    while (k_uptime_get() - start < TRAINING_TIME) {
        int64_t current_time = k_uptime_get();
        IDS_i2c_msg msg = generate_random_IDS_i2c_msg();
        msg.buf[0] = 0x16;
        msg.addr = 0x40;
        msg.len = 1;
        
        update_i2c_traffic_stats_write(stats_write, msg.buf, msg.len, msg.addr, start);
        free(msg.buf);

        current_time = k_uptime_get();
        msg = generate_random_IDS_i2c_msg();
        msg.buf[0] = 22 + (sys_rand8_get() % (36 - 22 + 1));
        msg.addr = 0x40;
        msg.len = 1;

        update_i2c_traffic_stats_read(stats_read, msg.buf, msg.len, msg.addr, start);
        free(msg.buf);
        k_sleep(K_MSEC(1000));
    }
}

int main(void) {
    if (!device_is_ready(i2c_dev)) {
        printk("I2C device not ready\n");
        return -1;
    }
    

    create_empty_i2c_traffic_stats(&stats_read, READ);
    create_empty_i2c_traffic_stats(&stats_write, WRITE);

    uint8_t write_buf[1] = {0x10};
    uint8_t read_buf[1];
    printk("Debut de l'entrainement \n");
    //i2c_stat_based_init(&stats_write, &stats_read, i2c_dev, SLAVE_ADDR, write_buf, sizeof(write_buf), read_buf, sizeof(read_buf));
    i2c_stat_based_init_write_and_read(&stats_write, &stats_read);
    printk("Fin de l'entrainement \n");

    create_empty_i2c_traffic_stats(&stats_detection_read, READ);
    create_empty_i2c_traffic_stats(&stats_detection_write, WRITE);
    printfk("Statistique de l'IDS écriture : \n");
    print_i2c_traffics_stats(&stats_write, WRITE);

    printfk("Statistique de l'IDS lecture : \n");
    print_i2c_traffics_stats(&stats_read, READ);
    printk("Debut du test \n");
    int64_t start = k_uptime_get(); 
    while (k_uptime_get() - start < TRAINING_TIME) {
        int64_t current_time = k_uptime_get();
        /*
        int ret = i2c_write(i2c_dev, write_buf, sizeof(write_buf), SLAVE_ADDR);   
        ret = i2c_read(i2c_dev, read_buf, sizeof(read_buf), SLAVE_ADDR);
 
        k_sleep(K_MSEC(1000));
        */

        IDS_i2c_msg msg_write = generate_random_IDS_i2c_msg();
        msg_write.len = sys_rand32_get()%12 + 1;
        msg_write.buf[0] = 22 + (sys_rand8_get() % (36 - 22 + 1));
        msg_write.addr = sys_rand8_get()%66 + 1;
        i2c_traffic_detection_write(&stats_write, &stats_detection_write, msg_write.buf, msg_write.len, msg_write.addr, start);


        IDS_i2c_msg msg_read = generate_random_IDS_i2c_msg();
        msg_read.len = sys_rand32_get()%12 + 1;
        msg_read.addr = sys_rand8_get()%66 + 1;
        i2c_traffic_detection_read(&stats_read, &stats_detection_read, msg_read.buf, msg_read.len, msg_read.addr, start);

        free(msg_write.buf);
        free(msg_read.buf);

        k_sleep(K_MSEC(500));
    }

    return 0;
}