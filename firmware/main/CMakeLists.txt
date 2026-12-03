idf_component_register(
    SRCS "main.cpp"
    PRIV_REQUIRES status_led board storage net secrets timesync
)