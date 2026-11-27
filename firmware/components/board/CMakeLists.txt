idf_component_register(
    SRCS "board.c"
    INCLUDE_DIRS "include"
    PRIV_REQUIRES spi_flash esp_psram esp_app_format app_update
)