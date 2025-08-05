#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include "drivers/i2c/IDS_i2c.h"
#include <zephyr/logging/log.h>
//#include <utils/log_cdc_acm.h>
#include "ids/bloom.h"

LOG_MODULE_REGISTER(i2c_example, LOG_LEVEL_INF);

#define I2C_DEV_ADDR 0x40  // Exemple d'adresse du périphérique I²C
#define BUFFER_SIZE 2      // Taille du buffer pour lecture/écriture

static const struct device *i2c_dev;
BloomFilter bloom;

void main(void)
{
    bloom_init(&bloom);
    uint8_t data_to_write[BUFFER_SIZE] = {0x01, 0x42};  // Données à écrire
    uint8_t data_read[BUFFER_SIZE] = {0};               // Buffer pour la lecture
    int ret;

    // Lier le périphérique I²C
    i2c_dev =  DEVICE_DT_GET(DT_NODELABEL(i2c0));
    if (!i2c_dev) {
        printk("Impossible de lier à l'I2C \n");
        return;
    }

    printk("Démarrage des opérations I2C \n");
   
    // Écrire des données sur le périphérique I²C
    ret = i2c_write(i2c_dev, data_to_write, sizeof(data_to_write), I2C_DEV_ADDR);
    if (ret) {
        printk("Erreur d'écriture I2C: %d \n", ret);
        return;
    }
    printk("Données écrites avec succès sur l'I2C \n");

    // Attendre un moment avant de lire
    k_sleep(K_MSEC(100));

    // Lire des données depuis le périphérique I²C
    ret = i2c_read(i2c_dev, data_read, sizeof(data_read), I2C_DEV_ADDR);
    if (ret) {
        printk("Erreur de lecture I2C: %d \n", ret);
        return;
    }
    printk("Données lues: 0x%02X 0x%02X \n", data_read[0], data_read[1]);
    printk("filtre size : %d \n",FILTER_SIZE);
}
