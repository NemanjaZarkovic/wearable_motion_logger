idf_component_register(SRCS "port_esp32.c"
                            "port_gpio.c"
                            "port_i2c.c"
                            "port_spi.c"
                            "port_uart.c"
                            "port_time.c"
                            "port_flash.c"
                       INCLUDE_DIRS "include"
                       REQUIRES hal_if
                       PRIV_REQUIRES driver esp_timer esp_partition)
