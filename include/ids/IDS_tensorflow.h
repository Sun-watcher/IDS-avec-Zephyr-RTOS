#ifdef CONFIG_IDS_I2C_AI_API

#ifndef IDS_stat_tensorflow_H_
#define IDS_stat_tensorflow_H_

#include <zephyr/kernel.h>
#include <tensorflow/lite/micro/micro_mutable_op_resolver.h>

#include <tensorflow/lite/micro/micro_log.h>
#include <tensorflow/lite/micro/micro_interpreter.h>
#include <tensorflow/lite/schema/schema_generated.h>
#include <stdio.h>

int initialize_model();
void prepare_input(float addr, float num_bytes, float buf_value);
float run_inference();


#endif // IDS_stat_based_H_
#endif