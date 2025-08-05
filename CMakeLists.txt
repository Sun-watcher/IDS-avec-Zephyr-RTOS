cmake_minimum_required(VERSION 3.20.0)
find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})
project(IDS)

set(SOURCE
    #src/test/bloom_test.c
    src/test/i2c_read_write_test.c
    #src/test/i2C_SBIDS_test.c
    #src/test/i2c_test.c
    #src/test/log_test.c
    #src/test/siphash_test.c
    #src/test/spi_test.c
    #src/test/tflm/prediction_test.cpp
    #src/test/tflm/tflm_i2c_read_write_test.cpp

    src/utils/array_tools.c
    src/utils/data_generator.c
    src/utils/siphash.c
    #src/utils/log_cdc_acm.c
    
    src/ids/bloom.c
    src/ids/IDS_common.c
    src/ids/IDS_stat_based.c
    src/ids/model.cpp
    src/ids/tensorflow_model.cpp
)

set(INCLUDE
    include/
    include/utils
    include/ids
    include/drivers
)

set(NO_THREADSAFE_STATICS $<TARGET_PROPERTY:compiler-cpp,no_threadsafe_statics>)
zephyr_compile_options($<$<COMPILE_LANGUAGE:CXX>:${NO_THREADSAFE_STATICS}>)

target_sources(app PRIVATE ${SOURCE})
target_include_directories(app PRIVATE ${INCLUDE})
