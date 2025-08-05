#ifdef CONFIG_IDS_I2C_BLOOM_API
#ifndef IDS_BLOOM_H_
#define IDS_BLOOM_H_

#include <inttypes.h>
#include <string.h>
#include <zephyr/devicetree.h>  
#include <zephyr/drivers/i2c.h>

#include "ids/IDS_common.h"

#define FILTER_SIZE DT_PROP(DT_NODELABEL(bloom), filter_size)

typedef struct {
    uint8_t filter[FILTER_SIZE/8];
} BloomFilter;


void print_filter(BloomFilter *bloom);

const uint64_t hash_to_decimal_64(const uint8_t *hash);
const uint64_t array_to_uint64(const uint8_t *array);

void bloom_init(BloomFilter *bloom);
void bloom_insert(BloomFilter *bloom, const void* message, const size_t size_msg);
void bloom_data_init_write_read_i2c(BloomFilter *bloom, const struct device *dev, uint16_t addr, 
                                    uint8_t* write_buf, size_t num_write, uint8_t* read_buf, size_t num_read);
void bloom_data_init_write_spi(BloomFilter *bloom);
void bloom_data_init_read_i2c(BloomFilter *bloom);
void bloom_data_init_write_i2c(BloomFilter *bloom);
int  bloom_check(BloomFilter *bloom, const void* message, const size_t size_msg);

#endif /* IDS_BLOOM_H_ */
#endif