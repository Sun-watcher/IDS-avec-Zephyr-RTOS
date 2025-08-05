#ifdef CONFIG_IDS_I2C_AI_API

#include "ids/tensorflow_model.hpp"
#include "ids/IDS_tensorflow.h"

// Configuration globale
constexpr int kTensorArenaSize = DT_PROP(DT_NODELABEL(ids_tensorflow), tensor_arena_size)*1024;
static uint8_t tensor_arena[kTensorArenaSize];
static tflite::MicroInterpreter* interpreter = nullptr;

int initialize_model() {

    const tflite::Model* model = tflite::GetModel(g_model);
    printk("Modèle chargé\n");

    static tflite::MicroMutableOpResolver<3> resolver;
    resolver.AddFullyConnected();
    resolver.AddRelu();
    resolver.AddLogistic();
    printk("Ops ajoutés\n");

    static tflite::MicroInterpreter static_interpreter(
        model, resolver, tensor_arena, kTensorArenaSize);
    printk("Interpreter construit\n");

    interpreter = &static_interpreter;

    if (interpreter->AllocateTensors() != kTfLiteOk) {
        printf("AllocateTensors() failed \n");
        return 0;
    }
    printk("Reussi \n");
    
    return 1;
}


void prepare_input(float addr, float buf_value, float num_bytes) {
    TfLiteTensor* input = interpreter->input(0);
    
    float input_data[3] = {addr, num_bytes, buf_value};
    
    if (input->type == kTfLiteInt8) {
        // Version quantifiée
        for (int i = 0; i < 3; i++) {
            input->data.int8[i] = static_cast<int8_t>(
                (input_data[i] / input->params.scale) + input->params.zero_point
            );
            /*
            printf("Input[%d]: %.1f -> %d (scale=%.6f zp=%d) \n", 
                      i, (double)input_data[i], input->data.int8[i],
                      (double)input->params.scale, input->params.zero_point);*/
        }
    } else {
        // Version float32
        for (int i = 0; i < 3; i++) {
            input->data.f[i] = input_data[i];
        }
    }printk("Reussi \n");
}


float run_inference() {
    // Vérification de l'interpréteur
    if (interpreter == nullptr) {
        printf("Interpréteur invalide\n");
        return -1.0f;
    }

    // Invocation
    if (interpreter->Invoke() != kTfLiteOk) {
        printf("Échec de l'invocation\n");
        return -1.0f;
    }

    // Récupération du tensor de sortie
    TfLiteTensor* output = interpreter->output(0);
    if (output == nullptr || output->data.raw == nullptr) {
        printf("Tensor de sortie corrompu\n");
        return -1.0f;
    }

    // Gestion des types
    switch (output->type) {
        case kTfLiteFloat32:
            return output->data.f[0];
        case kTfLiteInt8:
            return (output->data.int8[0] - output->params.zero_point) * output->params.scale;
        default:
            printf("Type non géré: %d\n", output->type);
            return -1.0f;
    }
}

#endif