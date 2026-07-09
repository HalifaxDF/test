################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../User/alarm.c \
../User/ch32v30x_it.c \
../User/door_monitor.c \
../User/fridge_ctrl.c \
../User/gas_sensor.c \
../User/main.c \
../User/system_ch32v30x.c \
../User/temperature.c \
../User/touch_handler.c \
../User/ui_layout.c \
../User/wifi_ctrl.c 

C_DEPS += \
./User/alarm.d \
./User/ch32v30x_it.d \
./User/door_monitor.d \
./User/fridge_ctrl.d \
./User/gas_sensor.d \
./User/main.d \
./User/system_ch32v30x.d \
./User/temperature.d \
./User/touch_handler.d \
./User/ui_layout.d \
./User/wifi_ctrl.d 

OBJS += \
./User/alarm.o \
./User/ch32v30x_it.o \
./User/door_monitor.o \
./User/fridge_ctrl.o \
./User/gas_sensor.o \
./User/main.o \
./User/system_ch32v30x.o \
./User/temperature.o \
./User/touch_handler.o \
./User/ui_layout.o \
./User/wifi_ctrl.o 

DIR_OBJS += \
./User/*.o \

DIR_DEPS += \
./User/*.d \

DIR_EXPANDS += \
./User/*.234r.expand \


# Each subdirectory must supply rules for building sources it contributes
User/%.o: ../User/%.c
	@	riscv-none-embed-gcc -march=rv32imacxw -mabi=ilp32 -msmall-data-limit=8 -msave-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common -Wunused -Wuninitialized -g -I"d:/MounRiver_Studio_Setup_V240/CH32V307Project/DF/Debug" -I"d:/MounRiver_Studio_Setup_V240/CH32V307Project/DF/Core" -I"d:/MounRiver_Studio_Setup_V240/CH32V307Project/DF/User" -I"d:/MounRiver_Studio_Setup_V240/CH32V307Project/DF/Peripheral/inc" -I"D:\MounRiver_Studio_Setup_V240\CH32V307Project\DF\Hardware" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

