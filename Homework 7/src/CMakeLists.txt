idf_component_register(
SRCS "main.cpp" "hardware.cpp" "game.cpp"
INCLUDE_DIRS "."
PRIV_REQUIRES
esp_driver_gpio
esp_rom
)