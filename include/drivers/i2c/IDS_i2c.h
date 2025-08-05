#ifndef IDS_I2C_H_
#define IDS_I2C_H_

#include <zephyr/drivers/i2c.h>
#include <zephyr/kernel.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#ifdef CONFIG_IDS_I2C_BLOOM_API
#include "ids/bloom.h"

extern BloomFilter bloom;
#endif

#ifdef CONFIG_IDS_I2C_SB_API
#include "ids/IDS_stat_based.h"

extern i2c_traffic_stats stats_write;
extern i2c_traffic_stats stats_read;
extern i2c_traffic_stats stats_detection_read;
extern i2c_traffic_stats stats_detection_write;
#endif

#ifdef CONFIG_IDS_I2C_AI_API
#include "ids/IDS_tensorflow.h"
#endif

static inline int IDS_i2c_read(const struct device *dev, uint8_t *buf, uint32_t num_bytes, uint16_t addr) {
    int detection, ret;

    ret = i2c_read(dev, buf, num_bytes, addr);

    #ifdef CONFIG_IDS_I2C_BLOOM_API
    uint64_t data[2] = {0,0};
    data_serialization(data, sizeof(data), 6, &addr, sizeof(addr), buf, num_bytes, &num_bytes, sizeof(num_bytes));

    detection = bloom_check(&bloom, &data, sizeof(data));

    if(!detection){
        printk("Suspicious data : i2c_read\n");
    }
    #endif

    #ifdef CONFIG_IDS_I2C_SB_API
    detection = i2c_traffic_detection_read(&stats_read, &stats_detection_read, buf, num_bytes, addr, k_uptime_get());

    if(!detection){
        printk("Suspicious data : i2c_read\n");
    }
    #endif

    #ifdef CONFIG_IDS_I2C_AI_API

    for(int i = 0; i < num_bytes; i++){
        prepare_input((float)addr, (float)buf[i], (float)num_bytes);

        float prediction = run_inference();
        if (prediction < 0) {
            return 1;  // Erreur lors de l'inférence
        }
    
        // 3. Interprétation des résultats
        detection = 1;
        if(prediction > 0.5f){
            detection = 0;
        }
        
        if(!detection){
            printk("Suspicious data : i2c_read\n");
            break;
        }
    }
    

    #endif

    return ret;
}



static inline int IDS_i2c_write(const struct device *dev, const uint8_t *buf, uint32_t num_bytes, uint16_t addr) {
    int detection, ret;

    #ifdef CONFIG_IDS_I2C_BLOOM_API
    uint64_t data[2] = {0,0};

    data_serialization(data, sizeof(data), 6, &addr, sizeof(addr), buf, num_bytes, &num_bytes, sizeof(num_bytes));
    
    detection = bloom_check(&bloom, &data, sizeof(data));

    if(!detection){
        printk("Suspicious data : i2c_write\n");
    }
    #endif

    #ifdef CONFIG_IDS_I2C_SB_API

    detection = i2c_traffic_detection_write(&stats_write, &stats_detection_write, buf, num_bytes, addr, k_uptime_get());

    if(!detection){
        printk("Suspicious data : i2c_write\n");
    }
    
    #endif

    ret = i2c_write(dev, buf, num_bytes, addr);

    return ret;
}



static inline int IDS_i2c_write_read(const struct device *dev, uint16_t addr, const void *write_buf, size_t num_write, void *read_buf, size_t num_read){
    int detection_write, detection_read, ret;

    uint8_t* write_buf_copy = (uint8_t *)malloc(num_write);
    memcpy(write_buf_copy, write_buf, num_write);

    #ifdef CONFIG_IDS_I2C_BLOOM_API
    uint64_t data_write[2] = {0,0};
    

    data_serialization(data_write, sizeof(data_write), 6, &addr, sizeof(addr), write_buf, num_write, &num_write, sizeof(num_write));


    detection_write = bloom_check(&bloom, data_write, sizeof(data_write));
    if(!detection_write){
        printk("Suspicious data on writing : i2c_write\n");
        printf("crash \n");
    }
    #endif

    
    ret = i2c_write_read(dev, addr, write_buf, num_write, read_buf, num_read);

    uint8_t* read_buf_copy = (uint8_t *)malloc(num_read);
    memcpy(read_buf_copy, read_buf, num_read);

    #ifdef CONFIG_IDS_I2C_BLOOM_API
    uint64_t data_read[2] = {0,0};
    data_serialization(data_read, sizeof(data_read), 6, &addr, sizeof(addr), read_buf_copy, num_read, &num_read, sizeof(num_read));

    detection_read = bloom_check(&bloom, data_read, sizeof(data_read));
    if(!detection_read){
        printk("Suspicious data on reading : i2c_read\n");
    }
    #endif


    #ifdef CONFIG_IDS_I2C_AI_API

    for(int i = 0; i < num_read; i++){
        prepare_input((float)addr, (float)read_buf_copy[i], (float)num_read);

        float prediction = run_inference();
        if (prediction < 0) {
            printk("Erreur de prédiction \n");
        }
        detection_read = 1;
        if (prediction > 0.5f) {
            detection_read = 0;
        }
    
        if (!detection_read) {
            printk("Suspicious data : i2c_read\n");
            break;
        }
    }
    
    
    
    

    #endif

    free(write_buf_copy);
    free(read_buf_copy);
    return ret;
}



static inline int IDS_i2c_burst_write(const struct device *dev, uint16_t dev_addr, uint8_t start_addr, const uint8_t *buf, uint32_t num_bytes){
    int detection_msg1, detection_msg2, ret;
    #ifdef CONFIG_IDS_I2C_BLOOM_API
    uint64_t data_msg1[2] = {0,0};
    uint64_t data_msg2[2] = {0,0};
    

    unsigned int num_start_addr = 1;
    data_serialization(data_msg1, sizeof(data_msg1), 6, &dev_addr, sizeof(dev_addr), &start_addr, num_start_addr, &num_start_addr, sizeof(num_start_addr));
    
    data_serialization(data_msg2, sizeof(data_msg2), 6, &dev_addr, sizeof(dev_addr), buf, num_bytes, &num_bytes, sizeof(num_bytes));
    
    detection_msg1 = bloom_check(&bloom, data_msg1, sizeof(data_msg1));
    detection_msg2 = bloom_check(&bloom, data_msg2, sizeof(data_msg2));

    
    if(!detection_msg1){
        printk("Suspicious data on first message : i2c_burst_write\n");
    }

    if(!detection_msg2){
        printk("Suspicious data on last message : i2c_burst_write\n");
    }
    #endif

    ret = i2c_burst_write(dev, dev_addr, start_addr, buf, num_bytes);
    return ret;
}



static inline int IDS_i2c_write_dt(const struct i2c_dt_spec *spec, const uint8_t *buf, uint32_t num_bytes){
    return IDS_i2c_write(spec->bus, buf, num_bytes, spec->addr);
}



static inline int IDS_i2c_read_dt(const struct i2c_dt_spec *spec, uint8_t *buf, uint32_t num_bytes){
    return IDS_i2c_read(spec->bus, buf, num_bytes, spec->addr);
}



static inline int IDS_i2c_write_read_dt(const struct i2c_dt_spec *spec, const void *write_buf, size_t num_write, void *read_buf, size_t num_read){
    return IDS_i2c_write_read(spec->bus, spec->addr, write_buf, num_write, read_buf, num_read);
}



static inline int IDS_i2c_burst_read(const struct device *dev, uint16_t dev_addr, uint8_t start_addr, uint8_t *buf, uint32_t num_bytes){
    return IDS_i2c_write_read(dev, dev_addr, &start_addr, sizeof(start_addr), buf, num_bytes);
}



static inline int IDS_i2c_burst_read_dt(const struct i2c_dt_spec *spec, uint8_t start_addr, uint8_t *buf, uint32_t num_bytes){
    return IDS_i2c_burst_read(spec->bus, spec->addr, start_addr, buf, num_bytes);
}



static inline int IDS_i2c_burst_write_dt(const struct i2c_dt_spec *spec, uint8_t start_addr, const uint8_t *buf, uint32_t num_bytes){
    return IDS_i2c_burst_write(spec->bus, spec->addr, start_addr, buf, num_bytes);
}



static inline int IDS_i2c_reg_read_byte(const struct device *dev, uint16_t dev_addr, uint8_t reg_addr, uint8_t *value){
    return IDS_i2c_write_read(dev, dev_addr, &reg_addr, sizeof(reg_addr), value, sizeof(*value));
}



static inline int IDS_i2c_reg_read_byte_dt(const struct i2c_dt_spec *spec, uint8_t reg_addr, uint8_t *value){
    return IDS_i2c_reg_read_byte(spec->bus, spec->addr, reg_addr, value);
}



static inline int IDS_i2c_reg_write_byte(const struct device *dev, uint16_t dev_addr, uint8_t reg_addr, uint8_t value){
    uint8_t tx_buf[2] = {reg_addr, value};

    return IDS_i2c_write(dev, tx_buf, 2, dev_addr);
}



static inline int IDS_i2c_reg_write_byte_dt(const struct i2c_dt_spec *spec, uint8_t reg_addr, uint8_t value){
    return IDS_i2c_reg_write_byte(spec->bus, spec->addr, reg_addr, value);
}



static inline int IDS_i2c_reg_update_byte(const struct device *dev, uint8_t dev_addr, uint8_t reg_addr, uint8_t mask, uint8_t value){
    uint8_t old_value, new_value;
    int rc;

    rc = IDS_i2c_reg_read_byte(dev, dev_addr, reg_addr, &old_value);
    if (rc != 0) {
        return rc;
    }

    new_value = (old_value & ~mask) | (value & mask);
    if (new_value == old_value) {
        return 0;
    }

    return IDS_i2c_reg_write_byte(dev, dev_addr, reg_addr, new_value);
}



static inline int IDS_i2c_reg_update_byte_dt(const struct i2c_dt_spec *spec, uint8_t reg_addr, uint8_t mask, uint8_t value){
    return IDS_i2c_reg_update_byte(spec->bus, spec->addr, reg_addr, mask, value);
}



#if defined(CONFIG_IDS_I2C_BLOOM_API) || defined(CONFIG_IDS_I2C_SB_API) || defined(CONFIG_IDS_I2C_AI_API)
    #define i2c_read IDS_i2c_read
    #define i2c_write IDS_i2c_write
    #define i2c_write_read IDS_i2c_write_read
    #define i2c_burst_write IDS_i2c_burst_write
    #define i2c_write_dt IDS_i2c_write_dt
    #define i2c_read_dt IDS_i2c_read_dt
    #define i2c_write_read_dt IDS_i2c_write_read_dt
    #define i2c_burst_read IDS_i2c_burst_read
    #define i2c_burst_read_dt IDS_i2c_burst_read_dt
    #define i2c_burst_write_dt IDS_i2c_burst_write_dt
    #define i2c_reg_read_byte IDS_i2c_reg_read_byte
    #define i2c_reg_read_byte_dt IDS_i2c_reg_read_byte_dt
    #define i2c_reg_write_byte IDS_i2c_reg_write_byte
    #define i2c_reg_write_byte_dt IDS_i2c_reg_write_byte_dt
    #define i2c_reg_update_byte IDS_i2c_reg_update_byte
    #define i2c_reg_update_byte_dt IDS_i2c_reg_update_byte_dt
#endif

#endif // IDS_I2C_H_