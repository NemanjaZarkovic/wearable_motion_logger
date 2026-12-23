idf_component_register(SRCS "cli_task.c"
                            "sensor_task.c"
                       INCLUDE_DIRS "include"
                       REQUIRES drivers
                       PRIV_REQUIRES lib port_esp32)
