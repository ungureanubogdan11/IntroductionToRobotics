idf_component_register(SRCS "main.c" "hardware.c" "elevator.c"
                       INCLUDE_DIRS "."
                       REQUIRES driver esp_timer)
