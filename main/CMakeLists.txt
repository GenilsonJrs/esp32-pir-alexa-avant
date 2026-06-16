# O sketch usa SinricPro (que ja puxa arduino-esp32, ArduinoJson e WebSockets).
# A dependencia arduino-esp32 (idf_component.yml) tambem e injetada no main.
idf_component_register(
    SRCS "main.cpp"
    INCLUDE_DIRS "."
    REQUIRES SinricPro
)
