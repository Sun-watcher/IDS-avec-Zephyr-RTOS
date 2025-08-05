#ifndef DATA_GENERATOR_H_
#define DATA_GENERATOR_H_

#if defined(CONFIG_IDS_I2C_BLOOM_API) || defined(CONFIG_IDS_I2C_SB_API)
#include <stdint.h>
#include <zephyr/drivers/i2c.h>
#include <zephyr/drivers/spi.h>

// I2C

typedef struct {
    uint8_t* buf;
    uint32_t len;
    uint8_t flags;
    uint16_t addr;
} IDS_i2c_msg;

void copy_IDS_i2c_msg(IDS_i2c_msg* IDS_data_dst, IDS_i2c_msg* IDS_data_src);
void print_IDS_i2c_msg(IDS_i2c_msg IDS_data);
IDS_i2c_msg generate_random_IDS_i2c_msg();
IDS_i2c_msg generate_empty_IDS_i2c_msg();
void generate_IDS_i2c_read_behavior(IDS_i2c_msg* IDS_data, uint64_t* out, size_t out_size);
void generate_IDS_i2c_write_behavior(IDS_i2c_msg* IDS_data, uint64_t* out, size_t out_size);
void generate_IDS_i2c_write_read_behavior(IDS_i2c_msg* IDS_data_read, uint64_t* out_read, size_t out_read_size, 
                                            IDS_i2c_msg* IDS_data_write, uint64_t* out_write, size_t out_write_size);
void generate_IDS_i2c_burst_write_behavior(IDS_i2c_msg* IDS_data1, uint64_t* out1, size_t out1_size,
                                            IDS_i2c_msg* IDS_data2, uint64_t* out2, size_t out2_size);

// SPI

typedef struct {
    uint32_t frequency;
    spi_operation_t operation;
    uint16_t slave;
    size_t count; // taille de buffers
    uint8_t* buf; 
    size_t len; // taille en octet de buf
} IDS_spi_msg;

void copy_IDS_spi_msg(IDS_spi_msg* IDS_data_dst, IDS_spi_msg* IDS_data_src);
void print_IDS_spi_msg(IDS_spi_msg IDS_data);
IDS_spi_msg generate_random_IDS_spi_msg();
IDS_spi_msg generate_empty_IDS_spi_msg();
void generate_IDS_spi_behavior(IDS_spi_msg* IDS_data, uint64_t* out, size_t out_size);

#endif
#endif // DATA_GENERATOR_H_
