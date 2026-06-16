# Registra a lib SinricPro como componente ESP-IDF.
# Quase tudo e header-only; apenas dois .cpp (assinatura HMAC e timestamp).
file(GLOB SP_SRCS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
idf_component_register(
    SRCS ${SP_SRCS}
    INCLUDE_DIRS "src"
    REQUIRES espressif__arduino-esp32 ArduinoJson WebSockets
)

# WebSocket SEM TLS (porta 80): contorna a falha de handshake do WiFiClientSecure
# do Arduino neste build. As mensagens continuam assinadas por HMAC (integridade
# preservada; o secret nunca trafega). Propagado PUBLIC para o main tambem ver.
target_compile_definitions(${COMPONENT_LIB} PUBLIC SINRICPRO_NOSSL)
