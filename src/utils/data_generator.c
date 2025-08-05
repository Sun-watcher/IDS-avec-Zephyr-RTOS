#if defined(CONFIG_IDS_I2C_BLOOM_API) || defined(CONFIG_IDS_I2C_SB_API)
#include "utils/data_generator.h"
#include "ids/bloom.h"
#include "ids/IDS_common.h"

#include <zephyr/random/random.h>
#include <stdlib.h>

void copy_IDS_i2c_msg(IDS_i2c_msg* IDS_data_dst, IDS_i2c_msg* IDS_data_src) {
    if (IDS_data_src != NULL && IDS_data_dst != NULL) {
        if (IDS_data_src->buf != NULL) {
            // Allocation de mémoire pour IDS_data_dst->buf si elle n'existe pas encore
            if (IDS_data_dst->buf == NULL) {
                IDS_data_dst->buf = (uint8_t*)malloc(IDS_data_src->len);
            }
            // Copie des données
            if (IDS_data_dst->buf != NULL) {
                memcpy(IDS_data_dst->buf, IDS_data_src->buf, IDS_data_src->len);
            }
            // Pas de libération de mémoire ici, cela sera géré ailleurs
        }

        if (IDS_data_src->flags != -1) {
            IDS_data_dst->flags = IDS_data_src->flags;
        }
        
        if (IDS_data_src->addr != -1) {
            IDS_data_dst->addr = IDS_data_src->addr;
        }

        if (IDS_data_src->len != -1) {
            IDS_data_dst->len = IDS_data_src->len;
        }
    }
}


void print_IDS_i2c_msg(IDS_i2c_msg IDS_data){
    printk("{\n\t"
        "buf : 0x%02X \n\t"
        "len : %u \n\t"
        "flags : %d \n\t"
        "addr : 0x%02X\n"
        "}\n",
        IDS_data.buf[0],
        IDS_data.len,
        IDS_data.flags,
        IDS_data.addr
    );
}

IDS_i2c_msg generate_random_IDS_i2c_msg() {
    IDS_i2c_msg sample_IDS_message;
    sample_IDS_message.len = sys_rand32_get();
    sample_IDS_message.buf = (uint8_t*)malloc(sizeof(uint8_t));

    if (sample_IDS_message.buf == NULL) {
        printk("Erreur d'allocation mémoire pour le buffer\n");
        sample_IDS_message.len = 0;
    } else {
        sample_IDS_message.buf[0] = sys_rand8_get();
    }

    sample_IDS_message.flags = sys_rand8_get();
    sample_IDS_message.addr = sys_rand16_get();

    return sample_IDS_message;
}

IDS_i2c_msg generate_empty_IDS_i2c_msg(){
    IDS_i2c_msg sample_IDS_message;

    sample_IDS_message.len = -1;
    sample_IDS_message.buf = NULL;
    sample_IDS_message.flags = -1;
    sample_IDS_message.addr = -1;

    return sample_IDS_message;
}

void generate_IDS_i2c_read_behavior(IDS_i2c_msg* IDS_data, uint64_t* out, size_t out_size) {
    uint8_t flags = I2C_MSG_READ | I2C_MSG_STOP;

    IDS_i2c_msg sample_IDS_message = generate_random_IDS_i2c_msg();
    sample_IDS_message.flags = flags;

    copy_IDS_i2c_msg(IDS_data, &sample_IDS_message);  // On copie les données, pas de libération ici

    data_serialization(
        out, out_size, 
        8, 
        &(sample_IDS_message.addr), sizeof(sample_IDS_message.addr), 
        sample_IDS_message.buf, sample_IDS_message.len,
        &(sample_IDS_message.len), sizeof(sample_IDS_message.len),
        &(sample_IDS_message.flags), sizeof(sample_IDS_message.flags));

    // Libération de la mémoire allouée pour sample_IDS_message.buf
    free(sample_IDS_message.buf);  // Libère ici après que les données ont été copiées
}


void generate_IDS_i2c_write_behavior(IDS_i2c_msg* IDS_data, uint64_t* out, size_t out_size){
    uint8_t flags = I2C_MSG_WRITE | I2C_MSG_STOP;

    IDS_i2c_msg sample_IDS_message = generate_random_IDS_i2c_msg();
    sample_IDS_message.flags = flags;

    copy_IDS_i2c_msg(&sample_IDS_message, IDS_data);

    print_IDS_i2c_msg(sample_IDS_message);
    data_serialization(
        out, out_size, 
        8, 
        &(sample_IDS_message.addr), sizeof(sample_IDS_message.addr), 
        sample_IDS_message.buf, sample_IDS_message.len,
        &(sample_IDS_message.len), sizeof(sample_IDS_message.len),
        &(sample_IDS_message.flags), sizeof(sample_IDS_message.flags));
    
    free(sample_IDS_message.buf);
}

void generate_IDS_i2c_write_read_behavior(IDS_i2c_msg* IDS_data_read, uint64_t* out_read, size_t out_read_size, 
    IDS_i2c_msg* IDS_data_write, uint64_t* out_write, size_t out_write_size){
    // write data
    uint8_t flags_write = I2C_MSG_WRITE;

    IDS_i2c_msg sample_IDS_message_write = generate_random_IDS_i2c_msg();
    sample_IDS_message_write.flags = flags_write;

    copy_IDS_i2c_msg(&sample_IDS_message_write, IDS_data_write);
    
    data_serialization(
        out_read, out_read_size, 
        8, 
        &(sample_IDS_message_write.addr), sizeof(sample_IDS_message_write.addr), 
        sample_IDS_message_write.buf, sample_IDS_message_write.len,
        &(sample_IDS_message_write.len), sizeof(sample_IDS_message_write.len),
        &(sample_IDS_message_write.flags), sizeof(sample_IDS_message_write.flags));

    free(sample_IDS_message_write.buf);

    // read data
    uint8_t flags_read = I2C_MSG_RESTART | I2C_MSG_READ | I2C_MSG_STOP;

    IDS_i2c_msg sample_IDS_message_read = generate_random_IDS_i2c_msg();
    sample_IDS_message_read.flags = flags_read;

    copy_IDS_i2c_msg(&sample_IDS_message_read, IDS_data_read);
    
    data_serialization(
        out_read, out_write_size, 
        8, 
        &(sample_IDS_message_read.addr), sizeof(sample_IDS_message_read.addr), 
        sample_IDS_message_read.buf, sample_IDS_message_read.len,
        &(sample_IDS_message_read.len), sizeof(sample_IDS_message_read),
        &(sample_IDS_message_read.flags), sizeof(sample_IDS_message_read.flags));

    free(sample_IDS_message_read.buf);
}

void generate_IDS_i2c_burst_write_behavior(IDS_i2c_msg* IDS_data1, uint64_t* out1, size_t out1_size,
    IDS_i2c_msg* IDS_data2, uint64_t* out2, size_t out2_size);


void copy_IDS_spi_msg(IDS_spi_msg* IDS_data_dst, IDS_spi_msg* IDS_data_src){
    if(IDS_data_src != NULL && IDS_data_dst != NULL){
        if(IDS_data_src->frequency != -1){
            IDS_data_dst->frequency = IDS_data_src->frequency;
        }

        if(IDS_data_src->operation != -1){
            IDS_data_dst->operation = IDS_data_src->operation;
        }

        if(IDS_data_src->slave != -1){
            IDS_data_dst->slave = IDS_data_src->slave;
        }

        if(IDS_data_src->count != -1){
            IDS_data_dst->count = IDS_data_src->count;
        }

        if(IDS_data_src->buf != NULL){
            memcpy(IDS_data_dst->buf, IDS_data_src->buf, IDS_data_src->len);
            free(IDS_data_src->buf);
        }
        

        if(IDS_data_src->len != -1){
            IDS_data_dst->len = IDS_data_src->len;
        }
    }
}

void print_IDS_spi_msg(IDS_spi_msg IDS_data){
    printk("{\n\t"
        "frequency : %u \n\t"
        "operation : %u \n\t"
        "slave : 0x%02X \n\t"
        "count : %u\n\t"
        "buf : 0x%02X \n\t"
        "len : %u \n\t"
        "}\n",
        IDS_data.frequency,
        IDS_data.operation,
        IDS_data.slave,
        IDS_data.count,
        IDS_data.buf[0],
        IDS_data.len
    );
}

IDS_spi_msg generate_random_IDS_spi_msg(){
    IDS_spi_msg sample_IDS_message;

    sample_IDS_message.frequency = sys_rand32_get();
    sample_IDS_message.operation = sys_rand16_get();
    sample_IDS_message.slave = sys_rand16_get();
    sample_IDS_message.count = sys_rand32_get();
    sample_IDS_message.buf = (uint8_t*)malloc(sizeof(uint8_t));
    sample_IDS_message.buf[0] = sys_rand8_get();
    sample_IDS_message.len = sys_rand32_get();

    return sample_IDS_message;
}

IDS_spi_msg generate_empty_IDS_spi_msg(){
    IDS_spi_msg sample_IDS_message;

    sample_IDS_message.frequency = -1;
    sample_IDS_message.operation = -1;
    sample_IDS_message.slave = -1;
    sample_IDS_message.count = -1;
    sample_IDS_message.buf = NULL;
    sample_IDS_message.len = -1;

    return sample_IDS_message;
}
void generate_IDS_spi_behavior(IDS_spi_msg* IDS_data, uint64_t* out, size_t out_size){
    IDS_spi_msg sample_IDS_message = generate_random_IDS_spi_msg();

    copy_IDS_spi_msg(&sample_IDS_message, IDS_data);
    
    print_IDS_spi_msg(sample_IDS_message);

    data_serialization(
            out, out_size, 12, 
            &(sample_IDS_message.frequency), sizeof(sample_IDS_message.frequency), 
            &(sample_IDS_message.operation), sizeof(sample_IDS_message.operation),
            &(sample_IDS_message.slave), sizeof(sample_IDS_message.slave),
            &(sample_IDS_message.count), sizeof(sample_IDS_message.count),
            sample_IDS_message.buf, sample_IDS_message.len,
            &(sample_IDS_message.len), sizeof(sample_IDS_message.len)
            );
    
    free(sample_IDS_message.buf);
}
#endif