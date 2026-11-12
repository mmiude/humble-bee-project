file(GLOB MQTT_SOURCES "paho.mqtt.embedded-c/MQTTPacket/src/*.c")

add_executable(${ProjectName}
        main.cpp
#        critical_section.cpp
        Fmutex.cpp
        Fmutex.h
        ipstack/IPStack.cpp
        ipstack/IPStack.h
        ipstack/lwipopts.h
        ipstack/Countdown.cpp
        ipstack/Countdown.h
        ${MQTT_SOURCES}
#       ipstack/tls_common.c
#       ipstack/picow_tls_client.c
#       ipstack/lwipopts_tls.h

        i2c/PicoI2C.cpp
        i2c/PicoI2C.h

        uart/PicoOsUart.cpp
        uart/PicoOsUart.h
        motor/StepperMotor.cpp
        motor/StepperMotor.h
        motor/MotorOptoForkPair.cpp
        motor/MotorOptoForkPair.h
        motor/MotorUnitController.cpp
        motor/MotorUnitController.h
        GPIOPin/GPIOPin.cpp
        GPIOPin/GPIOPin.h
        SystemTypes.h
        sensors/TrafficCounter.cpp
        sensors/TrafficCounter.h
        controller/SystemController.cpp
        controller/SystemController.h
        sensors/Scd30.cpp
        sensors/Scd30.h
        interfaces/ISensors.h
        cloud/CellularModem.cpp
        cloud/CellularModem.h
        utils/PicoClock.cpp
        utils/PicoClock.h
        cloud/CloudCommunication.cpp
        cloud/CloudCommunication.h
        utils/JsonHandler.cpp
        utils/JsonHandler.h
        libs/jsmn.h
        shell/Shell.cpp
        shell/Shell.h
        utils/SntpHelper.cpp
        utils/SntpHelper.h
        cloud/MQTTCloud.cpp
        cloud/MQTTCloud.h
        interfaces/ITransport.h
        cloud/WiFi.cpp
        cloud/WiFi.h
        ipstack/IPStackPaho.cpp
        ipstack/IPStackPaho.h


)

target_include_directories(${ProjectName} PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}
        #modbus
        uart
        i2c
        GPIOPin
        motor
        sensors
        controller
        interfaces
        cloud
        utils
        libs
        shell
        ipstack
        paho.mqtt.embedded-c/MQTTPacket/src
        paho.mqtt.embedded-c/MQTTClient/src
)

target_compile_definitions(${ProjectName} PRIVATE
        WIFI_SSID=\"$ENV{WIFI_SSID}\"
        WIFI_PASSWORD=\"$ENV{WIFI_PASSWORD}\"
        NO_SYS=0            # don't want NO_SYS (generally this would be in your lwipopts.h)
        PICO_CYW43_ARCH_DEFAULT_COUNTRY_CODE=CYW43_COUNTRY_FINLAND
)

target_link_libraries(${ProjectName} 
        pico_stdlib
        hardware_i2c
        hardware_rtc
        FreeRTOS-Kernel-Heap4
        pico_cyw43_arch_lwip_sys_freertos
        pico_lwip_mbedtls
        pico_mbedtls
        pico_lwip_sntp
)

# Ignore warnings from lwip code
set_source_files_properties(
        ${PICO_LWIP_PATH}/src/apps/altcp_tls/altcp_tls_mbedtls.c
        PROPERTIES
        COMPILE_OPTIONS "-Wno-unused-result"
)

pico_add_extra_outputs(${ProjectName})

# Disable usb output, enable uart output
pico_enable_stdio_usb(${PROJECT_NAME} 0)
pico_enable_stdio_uart(${PROJECT_NAME} 1)
