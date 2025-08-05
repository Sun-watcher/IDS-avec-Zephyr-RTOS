/*
 * Copyright (c) 2016 Intel Corporation.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

 #include <zephyr/kernel.h>
 #include <zephyr/sys/printk.h>
 #include <zephyr/usb/usb_device.h>
 #include <zephyr/drivers/uart.h>
 #include "utils/log_cdc_acm.h"
 
 int main(void)
 {
    init_print_cdc_acm();

    printk("Hello World! %s\n", CONFIG_ARCH);
    k_sleep(K_SECONDS(1));
     
 }