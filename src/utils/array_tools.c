#ifdef CONFIG_IDS_I2C_SB_API
#include "utils/array_tools.h"

#include <stdlib.h>
#include <string.h>
#include <stddef.h>

int resize_array(void** array, size_t* capacity, size_t element_size) {
    if (!array || !capacity || element_size == 0) return 0;

    size_t new_capacity = (*capacity == 0) ? 1 : (*capacity * 2);
    void* new_array = realloc(*array, new_capacity * element_size);

    if (!new_array) {
        return 0;
    }

    *array = new_array;
    *capacity = new_capacity;
    return 1;
}

int find_i2c_addr_msg_index(i2c_addr_msg* array, size_t len, uint16_t addr) {
    if (!array || len == 0) return -1;

    for (size_t i = 0; i < len; i++) {
        if (array[i].addr == addr) {
            return (int)i;
        }
    }

    return -1;
}

int find_i2c_buf_msg_index(uint16_t* array, size_t len, uint8_t buf_value){
    if (!array || len == 0) return -1;

    for (size_t i = 0; i < len; i++) {
        if (array[i] == buf_value) {
            return (int)i;
        }
    }

    return -1;
}

int find_i2c_flags_index(uint8_t* flags_array, uint32_t len, uint8_t flags){
    for(int i = 0; i <len; i++){
        if(flags_array[i] == flags){
            return i;
        }
    }

    return -1;
}

int find_spi_slave_msg_index(spi_slave_msg* array, size_t len, uint16_t slave){
    if (!array || len == 0) return -1;

    for (size_t i = 0; i < len; i++) {
        if (array[i].slave == slave) {
            return (int)i;
        }
    }

    return -1;
}

int find_spi_operation_index(spi_traffic_stats* array, size_t len, spi_operation_t operation){
    if (!array || len == 0) return -1;

    for (size_t i = 0; i < len; i++) {
        if (array->operation[i] == operation) {
            return (int)i;
        }
    }

    return -1;
}

int find_spi_frequency_index(spi_traffic_stats* array, size_t len, uint32_t frenquency){
    if (!array || len == 0) return -1;

    for (size_t i = 0; i < len; i++) {
        if (array->frequency[i] == frenquency) {
            return (int)i;
        }
    }

    return -1;
}



int find_spi_buf_msg_index(void* array, size_t len_array, size_t count_array, void* buf_value, size_t len_value) {
    // Parcourir chaque élément de l'array
    for (size_t i = 0; i < count_array; ++i) {
        // Pointeur vers l'élément i dans le tableau
        void* current = (char*)array + i * len_array;

        // Comparer les len_value premiers octets de l'élément courant avec buf_value
        if (memcmp(current, buf_value, len_value) == 0) {
            return (int)i;  
        }
    }

    return -1; 
}
#endif