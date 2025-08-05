
#ifndef IDS_stat_based_H_
#define IDS_stat_based_H_

#include <stdint.h>
#include <stddef.h>
#include <zephyr/drivers/spi.h>
#include <zephyr/drivers/i2c.h>

#define WRITE 0
#define READ 1

// Contient les différents message qu'une adresse addr reçoit
typedef struct{
    /* 
        Pour l'écriture, buf contient les registres qui sont sollicités 
        Pour la lecture, buf contient la moyenne des valeurs que le maître reçoit.
    */
    uint16_t* buf; 

    /*
        prob_buf est uniquement utilisé pour l'écriture
        Probabilité qu'un registre à l'indice i soit sollicité 
    */
    float* prob_buf; 
    uint32_t len; // Taille de buf et prob_buf
    uint32_t nb_buf_append; // Nombre de buf ajouté

    uint16_t addr;
    float prob_addr; // Probabilité que addr soit sollicité

    uint32_t len_avg; // Moyenne des tailles

    uint8_t* flags; // Liste des flags utilisés
    uint32_t len_flags;
    uint32_t nb_flags_append; // Nombre de flag ajouté
    uint32_t count_msg; // Nombre de message recu pour l'adresse addr
} i2c_addr_msg;


typedef struct{
    i2c_addr_msg* i2c_msg;
    size_t nb_i2c_msg; // Taille de i2c_msg
    size_t nb_addr_append; // Nombre de i2c_msg ajouté

    float msg_rate; // Nombre de message pour un temps donné
    uint32_t elapsed_time_count; // Nombre de fois que le temps déterminé s'est ecoulé
    uint32_t count_msg; // Nombre de message reçu
} i2c_traffic_stats;

void print_i2c_addr_msg(i2c_addr_msg* msg, int mode);
void print_i2c_traffics_stats(i2c_traffic_stats* stats, int mode);

void create_empty_i2c_traffic_stats(i2c_traffic_stats* stats, int rw_bit);
void create_empty_i2c_addr_msg(i2c_addr_msg* msg, int rw_bit);

void update_i2c_traffic_stats_read(i2c_traffic_stats* stats,  uint8_t* buf, uint32_t len, uint16_t addr, int64_t time);
void update_i2c_traffic_stats_write(i2c_traffic_stats* stats,  uint8_t* buf, uint32_t len, uint16_t addr, int64_t time);

void mean_i2c_traffic_stats_read(i2c_traffic_stats* stats);
void mean_i2c_traffic_stats_write(i2c_traffic_stats* stats);

int i2c_traffic_detection_read(i2c_traffic_stats* stats, i2c_traffic_stats* current_stats, uint8_t* buf, uint32_t len, uint16_t addr, int64_t time);
int i2c_traffic_detection_write(i2c_traffic_stats* stats, i2c_traffic_stats* current_stats, uint8_t* buf, uint32_t len, uint16_t addr, int64_t time);
int i2c_check_msg_rate(i2c_traffic_stats* stats);

void i2c_stat_based_init(i2c_traffic_stats* stats_write, i2c_traffic_stats* stats_read, const struct device *dev, uint16_t addr, 
    uint8_t* write_buf, size_t num_write, uint8_t* read_buf, size_t num_read);

typedef struct
{
    uint16_t slave;

    void* buf; 
    size_t len; // Taille du type de buf
    size_t count; // Taille de buf
    size_t count_avg;
    size_t nb_buf_append; // Nombre de buf ajouté
} spi_slave_msg;

typedef struct
{
    uint32_t* frequency;
    size_t nb_frequency; // Taille de frequency
    size_t nb_frequency_append; // Nombre de frequency ajouté

    spi_operation_t* operation;
    size_t nb_operation; // Taille de operation
    size_t nb_operation_append; // Nombre de operation ajouté

    spi_slave_msg* spi_msg;
    size_t nb_spi_msg; // Taille de i2c_msg
    size_t nb_spi_msg_append; // Nombre de i2c_msg ajouté

   
    float msg_rate; // Nombre de message par seconde
    uint32_t elapsed_time_count; // Nombre de fois qu'une minute est ecoulee
    uint32_t count_msg; // Nombre de message reçu au total
    uint32_t* count_msg_per_index; // Nombre de message reçu à l'indice i du buffer
    size_t nb_count_msg_per_index;
} spi_traffic_stats;

void create_empty_spi_slave_msg(spi_slave_msg* msg, size_t len);
void create_empty_spi_traffic_stats(spi_traffic_stats* stats, size_t len);

void mean_spi_traffic_stats_read(spi_traffic_stats* stats);

void update_spi_traffic_stats(spi_traffic_stats* stats, uint32_t frequency, spi_operation_t operation, 
                                uint16_t slave, size_t count, void* buf, size_t len, int64_t time);

void spi_stat_based_init(spi_traffic_stats* statconst, struct device *dev);
#endif // IDS_stat_based_H_
