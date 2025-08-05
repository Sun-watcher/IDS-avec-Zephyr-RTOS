#include "ids/IDS_common.h"

#include <stdarg.h>


void data_serialization(uint64_t * out, const size_t out_size, const size_t num_args, ...) {
    va_list args;
    va_start(args, num_args);

    size_t offset = 0;

    for (size_t i = 0; i < num_args/2; i++) {
        void* data = va_arg(args, void*);
        size_t size = va_arg(args, size_t);

        if (offset + size <= out_size) {
            memcpy((uint8_t*)out + offset, data, size);
            offset += size;
        } else {
            break;
        }
    }

    va_end(args);
}