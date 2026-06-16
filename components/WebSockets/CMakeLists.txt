# Registra a lib WebSockets (Links2004) como componente ESP-IDF.
file(GLOB WS_SRCS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/libb64/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/libsha1/*.c"
)
idf_component_register(
    SRCS ${WS_SRCS}
    INCLUDE_DIRS "src"
    REQUIRES espressif__arduino-esp32
)
