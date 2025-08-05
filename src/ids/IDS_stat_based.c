#ifdef CONFIG_IDS_I2C_SB_API

#include "ids/IDS_stat_based.h"

#include "utils/array_tools.h"

#include <stdio.h>
#include <math.h>
#include <stdlib.h>

#include <zephyr/kernel.h>

#define SECONDE 1000

#define IDS_NODE DT_NODELABEL(ids_stat_based)

#define TRAINING_TIME         DT_PROP(IDS_NODE, training_time)*SECONDE
#define LEN_BUF               DT_PROP(IDS_NODE, len_buf)
#define NB_SLAVE              DT_PROP(IDS_NODE, nb_slave)
#define LOG_ARRAY_SIZE        DT_PROP(IDS_NODE, log_array_size)
#define TOLERANCE             DT_PROP(IDS_NODE, tolerance)
#define THRESHOLD_MSG_RATE    DT_PROP(IDS_NODE, threshold_msg_rate)
#define THRESHOLD_PROB        DT_PROP(IDS_NODE, threshold_prob)
#define FLAGS_ARRAY 4 // Nombre de combinaison de flags que zephyr utilise

// Tableaux pour le calcul de l'écart-type
uint8_t* buf_log = NULL;
uint32_t* len_log = NULL;

int index_buf_log = 0;
int index_len_log = 0;

// Seuils de détection

double threshold_buf = 0;
double threshold_len = 0;

void print_i2c_addr_msg(i2c_addr_msg* msg, int mode){
    printf("Adresse : 0x%02X\n", msg->addr);
    printf("Sollicitation de l'adresse : %.2f%%\n", (double)msg->prob_addr );  // En pourcentage
    if(mode == READ){
        printf("Moyenne de buffer : %d \n", msg->buf[0]);
        printf("Ecart type pour buffer : %f \n", (double)threshold_buf);
        printf("Seuil inférieur du buffer: %d, seuil supérieur du buffer : %d \n", (uint8_t)(msg->buf[0] - TOLERANCE*threshold_buf),(uint8_t) (msg->buf[0] + TOLERANCE*threshold_buf));    
    }
    else if (mode == WRITE){
        printf("Valeurs du buffer : ");
        for(int i = 0; i < msg->nb_buf_append; i++){
            printf("{0x%02X : %.2f%%} ", msg->buf[i], (double)msg->prob_buf[i]);  // En pourcentage
        }
        printf("\n");
    }
    printf("Moyenne de len : %u\n", msg->len_avg);
    printf("Nombre de messages reçus : %u\n", msg->count_msg);

    printf("Ecart type pour len : %f \n", (double)threshold_len);
    printf("Seuil inférieur len: %d, seuil supérieur du len : %d \n", (uint8_t)(msg->len_avg - TOLERANCE*threshold_len), (uint8_t) (msg->len_avg + TOLERANCE*threshold_len));
}


void print_i2c_traffics_stats(i2c_traffic_stats *stats, int mode){
    printf("Nombre de message par seconde : %f/sec\n", (double)stats->msg_rate);
    printf("Nombre de message total : %u\n", stats->count_msg);

    for(int i = 0; i < stats->nb_addr_append; i++){
        if(mode == READ){
            print_i2c_addr_msg(&(stats->i2c_msg[i]), READ);
        }
        else if(mode == WRITE){
            print_i2c_addr_msg(&(stats->i2c_msg[i]), WRITE);
        }
        
    }
    
}

void set_flags_array(uint8_t* flags){
    flags[0] = I2C_MSG_READ | I2C_MSG_STOP;
    flags[1] = I2C_MSG_WRITE | I2C_MSG_STOP;
    flags[2] = I2C_MSG_WRITE;
    flags[3] = I2C_MSG_RESTART | I2C_MSG_READ | I2C_MSG_STOP;
}

void standard_deviation_i2c(i2c_addr_msg* msg, uint8_t* buf_log, double* threshold_buf, 
                        uint32_t* len_log, double* threshold_len, size_t size_bug_log, size_t size_len_log) {
    // Moyenne du buffer
    uint8_t mean_buf = msg->buf[0];
    double sum_square_diff_buf = 0.0;

    // Calcul de la somme des carrés des différences par rapport à la moyenne
    for (size_t i = 0; i < index_buf_log; i++) {
        double diff = (double)buf_log[i] - (double)mean_buf;
        sum_square_diff_buf += diff * diff;
    }

    // Calcul de l'écart-type
    *threshold_buf = sqrt(sum_square_diff_buf / size_bug_log);

    // Moyenne de len
    uint8_t mean_len = msg->len_avg;
    double sum_square_diff_len = 0.0;

    // Calcul de la somme des carrés des différences par rapport à la moyenne
    for (size_t i = 0; i < index_len_log; i++) {
        double diff = (double)len_log[i] - (double)mean_len;
        sum_square_diff_len += diff * diff;
    }

    // Calcul de l'écart-type
    *threshold_len = sqrt(sum_square_diff_len / index_len_log);
}

void create_empty_i2c_addr_msg(i2c_addr_msg* msg, int rw_bit){
    // En cas d'écriture, on envoie l'adresse du registre
    if(rw_bit == WRITE){
        msg->buf = malloc(sizeof(msg->buf[0])*LEN_BUF);
        for(int i = 0; i < LEN_BUF; i++){
            msg->buf[i] = -1;
        }

        msg->prob_buf = malloc(sizeof(msg->prob_buf[0])*LEN_BUF);
        for(int i = 0; i < LEN_BUF; i++){
            msg->prob_buf[i] = 0;
        }
        msg->len = LEN_BUF;
    }
    // En cas de lecture, on reçoit les données 
    else{
        msg->buf = malloc(sizeof(msg->buf[0]));
        msg->buf[0] = 0;
        msg->len = 1;

        msg->prob_buf = malloc(sizeof(msg->prob_buf[0]));
        msg->prob_buf[0] = 0;
    }

    msg->prob_addr = 0;
    msg->addr = -1;
    msg->len_avg = 0;
    msg->nb_buf_append = 0;
    msg->flags = malloc(sizeof(msg->flags)*FLAGS_ARRAY);
    msg->len_flags = FLAGS_ARRAY;
    msg->nb_flags_append = FLAGS_ARRAY;
    msg->count_msg = 0;

    set_flags_array(msg->flags);
}

void create_empty_i2c_traffic_stats(i2c_traffic_stats* stats, int rw_bit) {
    if (!stats) return;

    stats->i2c_msg = malloc(sizeof(i2c_addr_msg)*NB_SLAVE);
    if (stats->i2c_msg == NULL) {
        return;
    }
    stats->nb_i2c_msg = NB_SLAVE;

    create_empty_i2c_addr_msg(stats->i2c_msg, rw_bit);

    stats->nb_addr_append = 0;
    stats->msg_rate = 0.0f;
    stats->elapsed_time_count = 0;
    stats->count_msg = 0;
}

void update_i2c_traffic_stats_write(i2c_traffic_stats* stats,  uint8_t* buf, uint32_t len, uint16_t addr, int64_t time){
    if(len_log == NULL){
        len_log = (uint32_t*)malloc(sizeof(uint32_t)*LOG_ARRAY_SIZE);
    }
    
    
    int index_addr = find_i2c_addr_msg_index(stats->i2c_msg, stats->nb_i2c_msg, addr);
    
    // Une nouvelle adresse
    if (index_addr == -1) {
        if (stats->nb_addr_append >= stats->nb_i2c_msg) {
            if (!resize_array((void**)&stats->i2c_msg, &stats->nb_i2c_msg, sizeof(i2c_addr_msg))) {
                printk("Erreur : impossible de réallouer i2c_msg\n");
                return;
            }
        }
    
        index_addr = stats->nb_addr_append;
        stats->nb_addr_append++;
    
        create_empty_i2c_addr_msg(&(stats->i2c_msg[index_addr]), WRITE);
        stats->i2c_msg[index_addr].addr = addr;
        
    }
    
    // update buffer
    for(size_t i = 0; i < len; i++){
        stats->i2c_msg[index_addr].prob_addr ++;
        stats->count_msg ++;
        stats->i2c_msg[index_addr].count_msg ++;

        int index_buf = find_i2c_buf_msg_index(stats->i2c_msg[index_addr].buf, stats->i2c_msg[index_addr].len, buf[i]);

        // Nouvelle donnée (registre)
        if(index_buf == -1){
            // Le tableau n'a plus de place, on double la taille du tableau
            if(stats->i2c_msg[index_addr].nb_buf_append >= stats->i2c_msg[index_addr].len){
                resize_array((void**)(&stats->i2c_msg[index_addr].buf), &(stats->i2c_msg[index_addr].len), sizeof(uint8_t));
                resize_array((void**)(&stats->i2c_msg[index_addr].prob_buf), &(stats->i2c_msg[index_addr].len), sizeof(uint32_t));
            }

            index_buf = stats->i2c_msg[index_addr].nb_buf_append;
            stats->i2c_msg[index_addr].nb_buf_append ++;

            stats->i2c_msg[index_addr].buf[index_buf] = buf[i];
        }

        // Calcul de probabilité pour ce buffer
        stats->i2c_msg[index_addr].prob_buf[index_buf] ++;
    }
        

    stats->i2c_msg[index_addr].len_avg += len;

    if(index_len_log >= LOG_ARRAY_SIZE){
        size_t log_array_size = LOG_ARRAY_SIZE;
        resize_array((void**)&len_log, &log_array_size, sizeof(uint32_t));
    }
    len_log[index_len_log] = len;
    index_len_log ++;

    /*
    // Update flags
    int index_flags = find_i2c_flags_index(stats->i2c_msg[index_addr].flags, stats->i2c_msg[index_addr].nb_flags_append, flags);
    if(index_flags == -1){
        stats->i2c_msg[index_addr].flags[stats->i2c_msg[index_addr].nb_flags_append] = flags;
        stats->i2c_msg[index_addr].nb_flags_append ++;
    }
    */

    
    // Met a jour le temps et le message rate toutes les minutes
    int64_t delta = k_uptime_delta(&time);
    if(delta >= TRAINING_TIME*(stats->elapsed_time_count+1) - SECONDE){
        stats->elapsed_time_count ++;
        mean_i2c_traffic_stats_write(stats);
    }
        
}

void update_i2c_traffic_stats_read(i2c_traffic_stats* stats,  uint8_t* buf, uint32_t len, uint16_t addr, int64_t time){
    if(buf_log == NULL){
        buf_log = (uint8_t*)malloc(sizeof(uint8_t)*LOG_ARRAY_SIZE);
    }

    if(len_log == NULL){
        len_log = (uint32_t*)malloc(sizeof(uint32_t)*LOG_ARRAY_SIZE);
    }
    
    int index = find_i2c_addr_msg_index(stats->i2c_msg, stats->nb_i2c_msg, addr);
    // Une nouvelle adresse
    if(index == -1){
        // Le tableau n'a plus de place, on double la taille du tableau
        if(stats->nb_addr_append >= stats->nb_i2c_msg){
            resize_array((void**)(&stats->i2c_msg), &(stats->nb_i2c_msg), sizeof(i2c_addr_msg));
        }

        index = stats->nb_addr_append;
        stats->nb_addr_append ++;

        create_empty_i2c_addr_msg(&(stats->i2c_msg[index]), READ);
        stats->i2c_msg[index].addr = addr;
        
    }
    
    stats->i2c_msg[index].len_avg += len;

    if(index_len_log >= LOG_ARRAY_SIZE){
        size_t log_array_size = LOG_ARRAY_SIZE;
        resize_array((void**)&len_log, &log_array_size, sizeof(uint32_t));
    }
    len_log[index_len_log] = len;
    index_len_log ++;
    /*
    // Update flags
    int index_flags = find_i2c_flags_index(stats->i2c_msg[index].flags, stats->i2c_msg[index].nb_flags_append, flags);
    if(index_flags == -1){
        stats->i2c_msg[index].flags[stats->i2c_msg[index].nb_flags_append] = flags;
        stats->i2c_msg[index].nb_flags_append ++;
    }
    */

    // update buffer
    for(size_t i = 0; i < len; i++){
        if(index_buf_log >= LOG_ARRAY_SIZE){
            size_t log_array_size = LOG_ARRAY_SIZE;
            resize_array((void**)&buf_log, &log_array_size, sizeof(uint8_t));
        }
        buf_log[index_buf_log] = buf[i];
        index_buf_log ++;

        stats->count_msg ++;
        stats->i2c_msg[index].prob_addr ++;
        stats->i2c_msg[index].buf[0] += buf[i];
        stats->i2c_msg[index].prob_buf[0] ++;
        stats->i2c_msg[index].nb_buf_append = 1;
        stats->i2c_msg[index].count_msg ++;
    }

    // Une période terminée, calcul de la moyenne des données
    int64_t delta = k_uptime_delta(&time);
    if(delta >= TRAINING_TIME*(stats->elapsed_time_count+1) - SECONDE){
        stats->elapsed_time_count ++;
        mean_i2c_traffic_stats_read(stats);
    }
}

void mean_i2c_traffic_stats_read(i2c_traffic_stats* stats){
    stats->msg_rate = stats->count_msg/((float)stats->elapsed_time_count*(TRAINING_TIME/SECONDE));
    
    for(int i = 0; i < stats->nb_addr_append; i++){
        for(int j = 0; j < stats->i2c_msg[i].nb_buf_append; j++){
            stats->i2c_msg[i].buf[j] /= stats->i2c_msg[i].count_msg;
            stats->i2c_msg[i].prob_buf[j] = (stats->i2c_msg[i].prob_buf[j]/(float)stats->i2c_msg[i].count_msg)*100.0f;
        }
        stats->i2c_msg[i].prob_addr = (stats->i2c_msg[i].prob_addr/(float)stats->count_msg) * 100.0f;    
        stats->i2c_msg[i].len_avg /= stats->i2c_msg[i].count_msg;

        standard_deviation_i2c(&(stats->i2c_msg[i]), buf_log, &threshold_buf, len_log, &threshold_len, (size_t)index_buf_log, (size_t) index_len_log );
    }
}


void mean_i2c_traffic_stats_write(i2c_traffic_stats* stats){
    stats->msg_rate = stats->count_msg/((float)stats->elapsed_time_count*(TRAINING_TIME/SECONDE));
    for(int i = 0; i < stats->nb_addr_append; i++){
        for(int j = 0; j < stats->i2c_msg[i].nb_buf_append; j++){
            stats->i2c_msg[i].prob_buf[j] = (stats->i2c_msg[i].prob_buf[j]/(float)stats->i2c_msg[i].count_msg)*100.0f;
        }
        stats->i2c_msg[i].prob_addr = (stats->i2c_msg[i].prob_addr/(float)stats->count_msg) * 100.0f;    
        stats->i2c_msg[i].len_avg /= stats->i2c_msg[i].count_msg;

        standard_deviation_i2c(&(stats->i2c_msg[i]), buf_log, &threshold_buf, len_log, &threshold_len, (size_t)index_buf_log, (size_t) index_len_log );
    }

    
}


int i2c_traffic_detection_read(i2c_traffic_stats* stats, i2c_traffic_stats* current_stats, 
                                uint8_t* buf, uint32_t len, uint16_t addr, int64_t time){
    int index_addr_stats = find_i2c_addr_msg_index(stats->i2c_msg, stats->nb_i2c_msg, addr);

    // Adresse inconnue
    if(index_addr_stats == -1){
        printk("Adresse inconnue : 0x%02X\n", addr);
        return 0;
    }

    // Buffer incorrecte
    uint8_t mean_buf = stats->i2c_msg[index_addr_stats].buf[0];
    for(int i = 0; i < len; i++){
        // La valeur du buffer depasse le seuil
        // printf("%f > %d < %f", (double)mean_buf - TOLERANCE*threshold_buf, buf[i],(double) mean_buf + TOLERANCE*threshold_buf);
        if((mean_buf - TOLERANCE*threshold_buf > buf[i]) || (buf[i] > mean_buf + TOLERANCE*threshold_buf)){
            printk("Buffer incorrecte : %d\n", buf[i]);
            return 0;
        }
    }

    // Taille incorrecte
    uint32_t mean_len = stats->i2c_msg[index_addr_stats].len_avg;
    if((mean_len - threshold_len*TOLERANCE > len) || (len > mean_len - threshold_len*TOLERANCE)){
        printk("Taille incorrecte : %d\n", len);
        return 0;
    }
    
    /*
    // Flags inconnue
    if(find_i2c_flags_index(stats->i2c_msg[index_addr].flags, stats->i2c_msg[index_addr].nb_flags_append, flags) == -1){
        return 0;
    }
    */

    update_i2c_traffic_stats_read(current_stats, buf, len, addr, time);

    // Une période terminée
    int64_t delta = k_uptime_delta(&time);
    if (delta >= TRAINING_TIME * (current_stats->elapsed_time_count) - SECONDE) {

        // Détection de type DoS basé sur le taux de messages
        if ((stats->msg_rate - THRESHOLD_MSG_RATE > current_stats->msg_rate) ||
            (current_stats->msg_rate > stats->msg_rate + THRESHOLD_MSG_RATE)) {
            printk("DOS détecté\n");
            return 0;
        }

        // Sollicitation anormale d'une adresse
        int index_addr_current_stats = find_i2c_addr_msg_index(current_stats->i2c_msg, current_stats->nb_i2c_msg, addr);
        int index_addr_stats = find_i2c_addr_msg_index(stats->i2c_msg, stats->nb_i2c_msg, addr);

        if (index_addr_current_stats == -1 || index_addr_stats == -1) {
            printk("Adresse inconnue détectée : 0x%02X\n", addr);
            return 0;
        } else {
            float prob_current = current_stats->i2c_msg[index_addr_current_stats].prob_addr;
            float prob_ref = stats->i2c_msg[index_addr_stats].prob_addr;

            if ((prob_current - THRESHOLD_PROB > prob_ref) ||
                (prob_ref > prob_current + THRESHOLD_PROB)) {
                printk("Sollicitation anormale de l'adresse : 0x%02X\n", addr);
                return 0;
            }
        }
    }

   

    // Aucun problème détecté
    return 1;
}

int i2c_traffic_detection_write(i2c_traffic_stats* stats, i2c_traffic_stats* current_stats, 
    uint8_t* buf, uint32_t len, uint16_t addr, int64_t time){

    int index_addr_stats = find_i2c_addr_msg_index(stats->i2c_msg, stats->nb_i2c_msg, addr);

    // Adresse inconnue
    if(index_addr_stats == -1){
        printk("Adresse inconnue : 0x%02X\n", addr);
        //return 0;
    }

    int index_addr_current_stats = find_i2c_addr_msg_index(current_stats->i2c_msg, current_stats->nb_i2c_msg, addr);

    // Buffer detection
    for(int i = 0; i < len; i++){
        int index_buf_stats = find_i2c_buf_msg_index(stats->i2c_msg[index_addr_stats].buf, stats->i2c_msg[index_addr_stats].nb_buf_append, buf[i]);
        // Buffer inconnu
        if(index_buf_stats == -1){
            printk("Registre inconnu : 0x%02X\n", buf[i]);
            return 0;
        }
    }

    // Taille incorrecte
    uint32_t mean_len = stats->i2c_msg[index_addr_stats].len_avg;
    if((mean_len - threshold_len*TOLERANCE > len) || (len > mean_len - threshold_len*TOLERANCE)){
        printk("Taille incorrecte : %u\n", len);
        return 0;
    }

    /*
    // Flags inconnue
    if(find_i2c_flags_index(stats->i2c_msg[index_addr_stats].flags, stats->i2c_msg[index_addr_stats].nb_flags_append, flags) == -1){
        return 0;
    }
    */

    update_i2c_traffic_stats_write(current_stats, buf, len, addr, time);
    // Une période terminée
    int64_t delta = k_uptime_delta(&time);
    if(delta >= TRAINING_TIME*(current_stats->elapsed_time_count) - SECONDE){
        // Detection de DOS 
        if((stats->msg_rate - THRESHOLD_MSG_RATE > current_stats->msg_rate) || (current_stats->msg_rate > stats->msg_rate + THRESHOLD_MSG_RATE)){
            printk("DOS détecté \n");
            return 0;
        }

        // Sollicitation anormale d'un buffer 
        for (int i = 0; i < len; i++) {
            int index_buf_stats = find_i2c_buf_msg_index(stats->i2c_msg[index_addr_stats].buf, stats->i2c_msg[index_addr_stats].nb_buf_append, buf[i]);
            int index_buf_current_stats = find_i2c_buf_msg_index(current_stats->i2c_msg[index_addr_current_stats].buf, current_stats->i2c_msg[index_addr_current_stats].nb_buf_append, buf[i]);
        
            if (index_buf_stats == -1 || index_buf_current_stats == -1) {
                // Le registre n'a jamais été vu => comportement potentiellement anormal
                printk("Registre inconnu : 0x%02X\n", buf[i]);
                return 0;
            }
        
            float prob_buf_stats = stats->i2c_msg[index_addr_stats].prob_buf[index_buf_stats];
            float prob_buf_current_stats = current_stats->i2c_msg[index_addr_current_stats].prob_buf[index_buf_current_stats];
        
            if ((prob_buf_current_stats - THRESHOLD_PROB > prob_buf_stats) || 
                (prob_buf_stats > prob_buf_current_stats + THRESHOLD_PROB)) {
                printk("Sollicitation anormale de : 0x%02X\n", buf[i]);
                return 0;
            }
        }
        

        // Sollicitation anormale d'une adresse
        if((current_stats->i2c_msg[index_addr_current_stats].prob_addr - THRESHOLD_PROB > stats->i2c_msg[index_addr_stats].prob_addr) || 
        (stats->i2c_msg[index_addr_stats].prob_addr > current_stats->i2c_msg[index_addr_current_stats].prob_addr + THRESHOLD_PROB)){
            printk("Sollicitation anormale de l'adresse : 0x%02X\n", addr);
            return 0;
        }
    }

    // Aucun problème détecté
    return 1;
}

void i2c_stat_based_init(i2c_traffic_stats* stats_write, i2c_traffic_stats* stats_read, const struct device *dev, uint16_t addr, 
                         uint8_t* write_buf, size_t num_write, uint8_t* read_buf, size_t num_read){
    int64_t start = k_uptime_get();

    int index_buf_log = 0;
    int index_len_log = 0;

    buf_log = (uint8_t*)malloc(sizeof(uint8_t)*LOG_ARRAY_SIZE);
    len_log = (uint32_t*)malloc(sizeof(uint32_t)*LOG_ARRAY_SIZE);

    // Entrainement qui dure "TRAINING_TIME" secondes
    printk("Entrainement de %d seconde \n", TRAINING_TIME/SECONDE);
    while (k_uptime_get() - start < TRAINING_TIME) {
        // Mise a jour des stats
        int64_t current_time = k_uptime_get(); 
        

        // Ecriture
        int ret = i2c_write(dev, write_buf, num_write, addr);
        if ( ret != 0) {
            printk("Erreur d'écriture I2C : %d \n", ret);
            return;
        }
        
        update_i2c_traffic_stats_write(stats_write, write_buf, num_write, addr, start);


        
        // Lecture
        ret = i2c_read(dev, read_buf, num_read, addr);
        if ( ret != 0) {
            printk("Erreur de lecture I2C : %d \n", ret);
            return;
        }

        update_i2c_traffic_stats_read(stats_read, read_buf, num_read, addr, start);

        // Preparation pour le calcul de l'écart-type (pour la lecture uniquement pour le buffer)
        for(int i = 0; i < num_read; i++){
            if(index_buf_log >= LOG_ARRAY_SIZE){
                size_t log_array_size = LOG_ARRAY_SIZE;
                resize_array((void**)&buf_log, &log_array_size, sizeof(uint8_t));
            }
            buf_log[index_buf_log] = read_buf[i];
            index_buf_log ++;
        }

        if(index_len_log >= LOG_ARRAY_SIZE){
            size_t log_array_size = LOG_ARRAY_SIZE;
            resize_array((void**)&len_log, &log_array_size, sizeof(uint32_t));
        }
        len_log[index_len_log] = num_read;
        len_log[index_len_log + 1] = num_write;
        index_len_log += 2;
        
        k_sleep(K_MSEC(SECONDE));
    }
}

void create_empty_spi_slave_msg(spi_slave_msg* msg, size_t len){
    msg->buf = malloc(len*LEN_BUF);
    memset(msg->buf, 0, LEN_BUF);
    msg->len = len;
    msg->count = LEN_BUF;
    msg->count_avg = 0;
    msg->nb_buf_append = 0;
    msg->slave = -1;
}

void create_empty_spi_traffic_stats(spi_traffic_stats* stats, size_t len){    stats->frequency = malloc(sizeof(uint32_t)*LEN_BUF);
    stats->nb_frequency = LEN_BUF;
    stats->nb_frequency_append = 0;
    
    stats->operation = malloc(sizeof(spi_operation_t)*LEN_BUF);
    stats->nb_operation = LEN_BUF;
    stats->nb_operation_append = 0;

    stats->spi_msg = malloc(sizeof(i2c_addr_msg)*NB_SLAVE);
    if (stats->spi_msg == NULL) {
        return;
    }
    stats->nb_spi_msg = NB_SLAVE;
    stats->nb_spi_msg_append = 0;

    create_empty_spi_slave_msg(stats->spi_msg, len);

    stats->msg_rate = 0.0f;
    stats->elapsed_time_count = 0;
    stats->count_msg = 0;
    stats->count_msg_per_index = malloc(sizeof(uint32_t)*LEN_BUF);
    for(int i = 0; i < LEN_BUF; i++){
        stats->count_msg_per_index[i] = 0;
    }
    stats->nb_count_msg_per_index = LEN_BUF;
}

void mean_spi_stats_buf(spi_traffic_stats* stats, int i, int j) {
    switch (stats->spi_msg[i].len) {
        case 1: // uint8_t
            ((uint8_t *)stats->spi_msg[i].buf)[j] /= ((uint8_t *)stats->count_msg_per_index)[j];
            break;
        case 2: // uint16_t
            ((uint16_t *)stats->spi_msg[i].buf)[j] /= ((uint16_t *)stats->count_msg_per_index)[j];
            break;
        case 4: // uint32_t
            ((uint32_t *)stats->spi_msg[i].buf)[j] /= ((uint32_t *)stats->count_msg_per_index)[j];
            break;
        default:
            break;
    }
}

void mean_spi_traffic_stats_read(spi_traffic_stats* stats){
    stats->msg_rate = stats->count_msg/(float)stats->elapsed_time_count;
    
    for(int i = 0; i < stats->nb_spi_msg_append; i++){
        for(int j = 0; j < stats->spi_msg[i].nb_buf_append; j++){
            mean_spi_stats_buf(stats, i, j);
        }
        stats->spi_msg[i].count_avg /= stats->count_msg;
        stats->msg_rate = (float)stats->count_msg/((float)stats->elapsed_time_count*TRAINING_TIME);
    }
}

void update_stats_buf(spi_traffic_stats* stats, void* buf, size_t size, int index_slave, int i) {
    switch (size) {
        case 1: // uint8_t
            ((uint8_t *)stats->spi_msg[index_slave].buf)[i] += ((uint8_t *)buf)[i];
            break;
        case 2: // uint16_t
            ((uint16_t *)stats->spi_msg[index_slave].buf)[i] += ((uint16_t *)buf)[i];
            break;
        case 4: // uint32_t
            ((uint32_t *)stats->spi_msg[index_slave].buf)[i] += ((uint32_t *)buf)[i];
            break;
        default:
            break;
    }
}

void update_spi_traffic_stats(spi_traffic_stats* stats, uint32_t frequency, spi_operation_t operation, 
    uint16_t slave, size_t count, void* buf, size_t len, int64_t time){
    stats->count_msg ++;

    int index_slave = find_spi_slave_msg_index(stats->spi_msg, stats->nb_spi_msg_append, slave);
    // Une nouvelle adresse
    if(index_slave == -1){
        // Le tableau n'a plus de place, on double la taille du tableau
        if(stats->nb_spi_msg_append > stats->nb_spi_msg){
            resize_array((void**)(&stats->spi_msg), &(stats->nb_spi_msg_append), sizeof(spi_slave_msg));
        }

        index_slave = stats->nb_spi_msg_append;
        stats->nb_spi_msg_append ++;

        create_empty_spi_slave_msg(&(stats->spi_msg[index_slave]), stats->spi_msg[index_slave].len);
        stats->spi_msg[index_slave].slave = slave;
    }

    stats->spi_msg[index_slave].count_avg += count;
    
    int index_operation = find_spi_operation_index(stats, stats->nb_operation_append, operation);

    if(index_operation == -1){
        // Le tableau n'a plus de place, on double la taille du tableau
        if(stats->nb_operation_append > stats->nb_operation){
            resize_array((void**)(&stats->operation), &(stats->nb_operation), sizeof(spi_operation_t));
        }

        index_operation = stats->nb_operation_append;
        stats->nb_operation_append ++;

        stats->operation[index_operation] = operation;
    }

    int index_frequency = find_spi_frequency_index(stats, stats->nb_frequency_append, frequency);

    if(index_frequency == -1){
        // Le tableau n'a plus de place, on double la taille du tableau
        if(stats->nb_frequency_append > stats->nb_frequency){
            resize_array((void**)(&stats->frequency), &(stats->nb_frequency), sizeof(uint32_t));
        }

        index_frequency = stats->nb_frequency_append;
        stats->nb_frequency_append ++;

        stats->frequency[index_frequency] = frequency;
    }

    // update buffer
    if(stats->spi_msg[index_slave].len == len){
        for(size_t i = 0; i < count; i++){
            stats->count_msg ++;
            // Nouveau message
            if(i > stats->spi_msg[index_slave].nb_buf_append){
                // Si la taille du buffer est dépassée, augmente la taille
                if(stats->spi_msg[index_slave].nb_buf_append + 1 >= stats->spi_msg[index_slave].count){
                    resize_array((void**)(&stats->spi_msg[index_slave].buf), &(stats->spi_msg[index_slave].count), stats->spi_msg[index_slave].len);
                    resize_array((void**)(&stats->count_msg_per_index), &(stats->nb_count_msg_per_index), sizeof(uint32_t));

                }
            }

            // Mise a jour 
            stats->spi_msg[index_slave].nb_buf_append++;
            update_stats_buf(stats, buf, len, index_slave, i);
            stats->count_msg_per_index[i] ++;
        }
    }

    // Une période terminée, calcul de la moyenne des données
    int64_t delta = k_uptime_delta(&time);
    if(delta >= TRAINING_TIME*(stats->elapsed_time_count+1) - SECONDE){
        stats->elapsed_time_count ++;
        mean_spi_traffic_stats_read(stats);
    }
}

void spi_stat_based_init(spi_traffic_stats* statconst, struct device *dev){
    int64_t start = k_uptime_get();

    // Entrainement qui dure "TRAINING_TIME" minutes
    printk("Entrainement de %d minute", TRAINING_TIME);
    while (k_uptime_get() - start < TRAINING_TIME) {
        // Mise a jour des stats
        int64_t current_time = k_uptime_get();
        
        // Transceive
        

        // update

        // Ecart type

        k_sleep(K_MSEC(1000));
    }
}

#endif