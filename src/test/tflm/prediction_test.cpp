#include "ids/IDS_tensorflow.h"

// Fonction principale
int main(void) {
    if (!initialize_model()) {
        return 1;
    }

    // 1. Configuration des entrées
    float addr = 22.0f;
    float buf = 34.f;
    float len = 1.0f;
    prepare_input(addr, buf, len); 

    // 2. Exécution de l'inférence
    float prediction = run_inference();
    if (prediction < 0) {
        return 1;  // Erreur lors de l'inférence
    }

    // 3. Interprétation des résultats
    bool is_anomaly = prediction > 0.5f;
    printf("Buf value : %f, Prediction: %.2f => %s\n", 
          (double)buf,
          (double)prediction,
          is_anomaly ? "ANOMALY" : "NORMAL");

    return 0;
}