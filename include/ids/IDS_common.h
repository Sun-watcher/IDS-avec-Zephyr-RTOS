#ifndef IDS_common_H_
#define IDS_common_H_

#include <stdint.h>
#include <string.h>
#include <stddef.h>

void data_serialization(uint64_t * out, const size_t out_size, const size_t num_args, ...);

#endif // IDS_common_H_