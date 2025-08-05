#ifndef IDS_SPI_H_
#define IDS_SPI_H_

#include <zephyr/drivers/spi.h>
#include <stdlib.h>

#ifdef CONFIG_IDS_I2C_BLOOM_API
#include "ids/bloom.h"

extern BloomFilter bloom;
#endif

static inline int IDS_spi_write(const struct device *dev, const struct spi_config *config, const struct spi_buf_set *tx_bufs){
    #ifdef CONFIG_IDS_I2C_BLOOM_API
    uint64_t data[2];

    // Rassembler les buffers dans un tableau 1D
    size_t total_size = 0;
    for (int i = 0; i < tx_bufs->count; i++) {
        total_size += tx_bufs->buffers[i].len;
    }

    void* buffers = malloc(total_size);

    size_t offset = 0;
    for (int i = 0; i < tx_bufs->count; i++) {
        memcpy((uint8_t*)buffers + offset, tx_bufs->buffers[i].buf, tx_bufs->buffers[i].len);
        offset += tx_bufs->buffers[i].len;
    }

    data_serialization(data, sizeof(data), 12, 
                        &(config->frequency), sizeof(config->frequency), 
                        &(config->operation), sizeof(config->operation),
                        &(config->slave), sizeof(config->slave),
                        &(tx_bufs->count), sizeof(tx_bufs->count),
                        buffers, total_size,
                        &(total_size), sizeof(total_size)
                    );

    int detection = bloom_check(&bloom, data, sizeof(data));
    
    if(!detection){
        printk("Suspicious data : spi_write\n");
    }

    free(buffers);
    #endif

    return spi_transceive(dev, config, tx_bufs, NULL);
}

static inline int IDS_spi_write_dt(const struct spi_dt_spec *spec, const struct spi_buf_set *tx_bufs){
    return IDS_spi_write(spec->bus, &spec->config, tx_bufs);
}


static inline int IDS_spi_read(const struct device *dev, const struct spi_config *config, const struct spi_buf_set *rx_bufs){
    #ifdef CONFIG_IDS_I2C_BLOOM_API
    int ret = spi_transceive(dev, config, NULL, rx_bufs);

    uint64_t data[2];

    // Rassembler les buffers dans un tableau 1D
    size_t total_size = 0;
    for (int i = 0; i < rx_bufs->count; i++) {
        total_size += rx_bufs->buffers[i].len;
    }

    void* buffers = malloc(total_size);

    size_t offset = 0;
    for (int i = 0; i < rx_bufs->count; i++) {
        memcpy((uint8_t*)buffers + offset, rx_bufs->buffers[i].buf, rx_bufs->buffers[i].len);
        offset += rx_bufs->buffers[i].len;
    }

    data_serialization(data, sizeof(data), 12, 
                        &(config->frequency), sizeof(config->frequency), 
                        &(config->operation), sizeof(config->operation),
                        &(config->slave), sizeof(config->slave),
                        &(rx_bufs->count), sizeof(rx_bufs->count),
                        buffers, total_size,
                        &(total_size), sizeof(total_size)
                    );

    int detection = bloom_check(&bloom, data, sizeof(data));
    
    if(!detection){
        printk("Suspicious data : spi_write\n");
    }
    
    #endif
    
    return ret;
}

static inline int IDS_spi_read_dt(const struct spi_dt_spec *spec, const struct spi_buf_set *rx_bufs) {
    return IDS_spi_read(spec->bus, &spec->config, rx_bufs);
}


#if defined(CONFIG_IDS_I2C_BLOOM_API) || defined(CONFIG_IDS_I2C_SB_API)
    #define spi_read IDS_spi_read
    #define spi_write IDS_spi_write
    #define spi_write_dt IDS_spi_write_dt
    #define spi_read_dt IDS_spi_read_dt
#endif

#endif // IDS_SPI_H_