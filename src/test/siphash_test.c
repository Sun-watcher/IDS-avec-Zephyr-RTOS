#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "utils/siphash.h" 
#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <zephyr/usb/usb_device.h>
#include <zephyr/drivers/uart.h>

void print_hex(const uint8_t *hash, size_t len) {
    for (size_t i = 0; i < len; i++) {
        printk("%02x", hash[i]);
    }
    printk("\n");
}



// Fonction de hachage simple (utilise le hash de 16 octets et génère plusieurs indices
int main() {
    printk("Debut du test \n");
    // Clé de 16 octets (128 bits)
    uint8_t key[16];
    generate_key(key);

    // Données à hacher
    const int message = 3;
    

    // Résultat du hash (8 ou 16 octets)
    uint8_t hash[8];

    // Calcul du hash (8 octets)
    siphash(&message, sizeof(message), key, hash, 8);
    printf("SipHash-2-4 (8 bytes) : ");
    print_hex(hash, 8);

    return 0;
}
