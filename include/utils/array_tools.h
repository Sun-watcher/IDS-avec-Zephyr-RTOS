#ifndef ARRAY_TOOLS_H_
#define ARRAY_TOOLS_H_

#ifdef CONFIG_IDS_I2C_SB_API
#include "ids/IDS_stat_based.h"

#include <stdint.h>
#include <stddef.h>

int resize_array(void** array, size_t* capacity, size_t element_size);
int find_i2c_flags_index(uint8_t* flags_array, uint32_t len, uint8_t flags);
int find_i2c_addr_msg_index(i2c_addr_msg* array, size_t len, uint16_t addr);
int find_i2c_buf_msg_index(uint16_t* array, size_t len, uint8_t buf_value);

int find_spi_slave_msg_index(spi_slave_msg* array, size_t len, uint16_t slave);
int find_spi_buf_msg_index(void* array, size_t len_array, size_t count_array, void* buf_value, size_t len_value);
int find_spi_operation_index(spi_traffic_stats* array, size_t len, spi_operation_t operation);
int find_spi_frequency_index(spi_traffic_stats* array, size_t len, uint32_t frenquency);

#endif
#endif