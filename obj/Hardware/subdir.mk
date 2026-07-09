################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Hardware/asrpro.c \
../Hardware/dht11.c \
../Hardware/esp01s.c \
../Hardware/font.c \
../Hardware/gpio.c \
../Hardware/ir.c \
../Hardware/led.c \
../Hardware/tft_ili9341.c \
../Hardware/tft_ui.c \
../Hardware/timer.c \
../Hardware/xpt2046.c 

C_DEPS += \
./Hardware/asrpro.d \
./Hardware/dht11.d \
./Hardware/esp01s.d \
./Hardware/font.d \
./Hardware/gpio.d \
./Hardware/ir.d \
./Hardware/led.d \
./Hardware/tft_ili9341.d \
./Hardware/tft_ui.d \
./Hardware/timer.d \
./Hardware/xpt2046.d 

OBJS += \
./Hardware/asrpro.o \
./Hardware/dht11.o \
./Hardware/esp01s.o \
./Hardware/font.o \
./Hardware/gpio.o \
./Hardware/ir.o \
./Hardware/led.o \
./Hardware/tft_ili9341.o \
./Hardware/tft_ui.o \
./Hardware/timer.o \
./Hardware/xpt2046.o 

DIR_OBJS += \
./Hardware/*.o \

DIR_DEPS += \
./Hardware/*.d \

DIR_EXPANDS += \
./Hardware/*.234r.expand \


# Each subdirectory must supply rules for building sources it contributes
Hardware/%.o: ../Hardware/%.c
	@	riscv-none-embed-gcc -march=rv32imacxw -mabi=ilp32 -msmall-data-limit=8 -msave-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common -Wunused -Wuninitialized -g -I"d:/MounRiver_Studio_Setup_V240/CH32V307Project/DF/Debug" -I"d:/MounRiver_Studio_Setup_V240/CH32V307Project/DF/Core" -I"d:/MounRiver_Studio_Setup_V240/CH32V307Project/DF/User" -I"d:/MounRiver_Studio_Setup_V240/CH32V307Project/DF/Peripheral/inc" -I"D:\MounRiver_Studio_Setup_V240\CH32V307Project\DF\Hardware" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

