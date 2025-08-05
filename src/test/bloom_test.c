#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/logging/log.h>
//#include <utils/log_cdc_acm.h>
#include "ids/bloom.h"
#include <stdio.h>
#include "drivers/i2c/IDS_i2c.h"
#include "utils/data_generator.h"
#include <zephyr/random/random.h>
#include <stdlib.h>
LOG_MODULE_REGISTER(i2c_example, LOG_LEVEL_INF);

static const struct device *i2c_dev;

BloomFilter bloom;

int bloom_test(BloomFilter* bloom){
    uint64_t data[2] = {0,0};
    
    IDS_i2c_msg msg = generate_random_IDS_i2c_msg();
    msg.addr = 0x40;
    
    
    generate_IDS_i2c_read_behavior(&msg, data, sizeof(data));
    

    return bloom_check(bloom, data, sizeof(data));;
}

void main(void)
{
    printk("debut");
    bloom_init(&bloom);
    bloom_data_init_read_i2c(&bloom);
    print_filter(&bloom);

    // Lier le périphérique I²C
    i2c_dev =  DEVICE_DT_GET(DT_NODELABEL(i2c0));
    if (!i2c_dev) {
        printk("Impossible de lier à l'I2C \n");
        return;
    }

    
    int nb_detection_normal = 0;
    int total = 20000;
    int nb_msg_normal = total/10;
    
    for(int i = 0; i < nb_msg_normal; i++){
        uint64_t data[2] = {0, 0};
        IDS_i2c_msg msg = generate_random_IDS_i2c_msg();
        msg.buf[0] = 22 + (sys_rand8_get() % (36 - 22 + 1));
        msg.addr = 0x40;
        msg.flags = I2C_MSG_READ | I2C_MSG_STOP;
        msg.len = 1;

        data_serialization(
            data, sizeof(data), 
            8, 
            &(msg.addr), sizeof(msg.addr), 
            msg.buf, msg.len,
            &(msg.len), sizeof(msg.len),
            &(msg.flags), sizeof(msg.flags));

        int ret_normal = bloom_check(&bloom, data, sizeof(data)); // 0 = détecté
    
        if (!ret_normal) {
            nb_detection_normal++;
            printk("Détecté \n");
        }

        free(msg.buf);
    }

    int nb_detection_anormal = 0;
    int nb_msg_anormal = total - nb_msg_normal; 
    int faux_pos = 0;

    for(int i = 0; i < nb_msg_anormal; i++){
        uint64_t data[2] = {0, 0};
        IDS_i2c_msg msg = generate_random_IDS_i2c_msg();

        data_serialization(
            data, sizeof(data), 
            8, 
            &(msg.addr), sizeof(msg.addr), 
            msg.buf, msg.len,
            &(msg.len), sizeof(msg.len),
            &(msg.flags), sizeof(msg.flags));

        int ret = bloom_check(&bloom, data, sizeof(data)); // 0 = détecté
    
        if (!ret) {
            nb_detection_anormal++;
            printk("Détecté \n");
        }

        // Vérification si ce n'est PAS une donnée attendue
        uint8_t val_buf = msg.buf[0];
        uint32_t len = msg.len;
        uint8_t flags = msg.flags;
        uint16_t addr = msg.addr;
    
        int not_expected = 
            !(val_buf >= 22 && val_buf <= 36) ||
            !(len == 1) ||
            !(flags == (I2C_MSG_READ | I2C_MSG_STOP)) ||
            !(addr == 0x40);
    
        if (ret && not_expected) {
            faux_pos++;
        }
        free(msg.buf);
    }
    printf("Nombre de message : %d\n", total);
    printf("Nombre de message normal : %d, nombre de message anormal : %d \n", nb_msg_normal, nb_detection_anormal);
    printf("Détection des messages normaux : %f%%\n", ((double)nb_detection_normal/nb_msg_normal)*100);
    printf("Détection des messages anormaux: %f%%\n", ((double)nb_detection_anormal/nb_msg_anormal)*100);
    printf("Faux positifs : %d\n", faux_pos);  
}
