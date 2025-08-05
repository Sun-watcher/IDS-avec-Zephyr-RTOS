#ifdef CONFIG_IDS_I2C_BLOOM_API

#include "ids/bloom.h"
#include "utils/siphash.h"
#include "utils/data_generator.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <zephyr/random/random.h>

#define NUM_ELEMENT_TO_INSERT FILTER_SIZE/5
#define NUM_HASH_FUNCTION (int)ceil( ((double)(FILTER_SIZE) / (NUM_ELEMENT_TO_INSERT)) * log(2) )
#define HASH_SIZE DT_PROP(DT_NODELABEL(bloom), hash_size)

static int keys_initialized = 0;
static uint8_t (*key_list)[16];


void print_filter(BloomFilter *bloom){
    for(int i = 0; i < FILTER_SIZE/8; i++){
        printk("%d ",bloom->filter[i]);
    }
    printk("\n");
}


const uint64_t hash_to_decimal_64(const uint8_t *hash){
    uint64_t result = 0;
    for (int i = 0; i < 8; i++) {
        result = (result << 8) | hash[i]; 
    }
    return result;
}

const uint64_t array_to_uint64(const uint8_t *array) {
    uint64_t result = 0;
    
    for (int i = 0; i < 8; i++) {
        result = (result << 8) | array[i];  // Décalage de 8 bits à gauche et ajout du prochain octet
    }

    return result;
}

void bloom_init(BloomFilter *bloom){
    key_list = malloc(NUM_HASH_FUNCTION * sizeof(*key_list));
    memset(bloom->filter, 0, FILTER_SIZE);
    if (!keys_initialized) { 
        for(int i = 0; i < NUM_HASH_FUNCTION; i++){
            generate_key(key_list[i]);
        }
        
        keys_initialized = 1;  
    }
}

void bloom_insert(BloomFilter *bloom, const void* message, const size_t size_msg){
    uint8_t hash_output_array[8];
    uint64_t hash_output;
    uint64_t index;

    for(int i = 0; i < NUM_HASH_FUNCTION; i++){
        siphash(message, size_msg, key_list[i], hash_output_array, HASH_SIZE);

        hash_output = array_to_uint64(hash_output_array);
        
        index = (hash_output >> (i * 16)) % FILTER_SIZE; 
        bloom->filter[index / 8] |= (1 << (index % 8)); // Active le bit
    }
}

int bloom_check(BloomFilter *bloom, const void* message, const size_t size_msg){
    uint8_t hash_output_array[8];
    uint64_t hash_output;
    uint64_t index;

    for (int i = 0; i < NUM_HASH_FUNCTION; i++) {
        siphash(message, size_msg, key_list[i], hash_output_array, HASH_SIZE);

        hash_output = array_to_uint64(hash_output_array);
        index = (hash_output >> (i * 16)) % FILTER_SIZE; 
        if (!(bloom->filter[index / 8] & (1 << (index % 8)))) {
            return 0; 
        }
    }
    return 1;
}


void bloom_data_init_write_i2c(BloomFilter *bloom){  
    printk("Debut de l'entrainement \n");
    uint16_t i2c_dev_addr = 0x16;
    uint8_t buf[1] = {0x10};
    uint32_t len = sizeof(buf);

    uint64_t data[2] = {0,0};

    data_serialization(
        data, sizeof(data), 
        6, 
        &(i2c_dev_addr), sizeof(i2c_dev_addr), 
        buf, len,
        &(len), sizeof(len));

    bloom_insert(bloom, data, sizeof(data));
    printk("Fin de l'entrainement \n");
}


void bloom_data_init_read_i2c(BloomFilter *bloom){  
    printk("Debut de l'entrainement \n");
    uint16_t i2c_dev_addr = 0x16;
    

    for(int i = 0; i < NUM_ELEMENT_TO_INSERT; i++){
        uint8_t buf[1] = {15 + (sys_rand8_get() % (37 - 15))};
        uint32_t len = sizeof(buf);
        uint64_t data[2] = {0,0};

        data_serialization(
            data, sizeof(data), 
            6, 
            &(i2c_dev_addr), sizeof(i2c_dev_addr), 
            buf, len,
            &(len), sizeof(len));

        bloom_insert(bloom, data, sizeof(data));
    }
    printk("Fin de l'entrainement \n");
}


void bloom_data_init_write_read_i2c(BloomFilter *bloom, const struct device *dev, uint16_t addr, 
                                    uint8_t* write_buf, size_t num_write, uint8_t* read_buf, size_t num_read){  
    printk("Debut de l'entrainement \n");

    uint8_t flags_write = I2C_MSG_WRITE;
    uint8_t flags_read = I2C_MSG_RESTART | I2C_MSG_READ | I2C_MSG_STOP;

    for(int i = 0; i < NUM_ELEMENT_TO_INSERT; i++){
        uint64_t data_write[2] = {0,0};
        uint64_t data_read[2] = {0,0};

        int ret = i2c_write_read(dev, addr, write_buf, num_write, read_buf, num_read);
        if (ret == 0) {
            // Ecriture
            data_serialization(
                data_write, sizeof(data_write), 
                8, 
                &addr, sizeof(addr), 
                write_buf, sizeof(num_write),
                &num_write, sizeof(num_write),
                &flags_write, sizeof(flags_write));

            bloom_insert(bloom, data_write, num_write);
            // Lecture
            data_serialization(
                data_read, sizeof(data_read), 
                8, 
                &addr, sizeof(addr), 
                read_buf, num_read,
                &num_read, sizeof(num_read),
                &flags_read, sizeof(flags_read));

            bloom_insert(bloom, data_read, num_read);
        } else {
            printk("Erreur I2C : %d\n", ret);
        }

        k_msleep(1000);
    }

    printk("Fin de l'entrainement \n");
}

void bloom_data_init_write_spi(BloomFilter *bloom){  
    printk("Debut de l'entrainement \n");
    uint16_t slave = 0x40;
    uint8_t buf[1] = {0};
    uint32_t len = sizeof(buf);

    IDS_spi_msg sample_spi_msg;
    for(int i = 0; i < NUM_ELEMENT_TO_INSERT; i++){
        uint64_t data[2] = {0,0};
        sample_spi_msg = generate_empty_IDS_spi_msg();
        sample_spi_msg.frequency = 100000;
        sample_spi_msg.operation = 13;
        sample_spi_msg.slave = slave;
        sample_spi_msg.count = 1;
        sample_spi_msg.buf = (uint8_t*)malloc(len);
        sample_spi_msg.buf[0] = buf[0];
        sample_spi_msg.len = len;

        generate_IDS_spi_behavior(&sample_spi_msg, data, sizeof(data));
        bloom_insert(bloom, data, sizeof(data));
        free(sample_spi_msg.buf);
        buf[0] += 1;
    }

    printk("Fin de l'entrainement \n");
}

#endif