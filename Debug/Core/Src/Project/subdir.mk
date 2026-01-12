################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (11.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Src/Project/i2cProc_PAT.c \
../Core/Src/Project/proj_main.c \
../Core/Src/Project/shared.c \
../Core/Src/Project/uart_processing.c 

OBJS += \
./Core/Src/Project/i2cProc_PAT.o \
./Core/Src/Project/proj_main.o \
./Core/Src/Project/shared.o \
./Core/Src/Project/uart_processing.o 

C_DEPS += \
./Core/Src/Project/i2cProc_PAT.d \
./Core/Src/Project/proj_main.d \
./Core/Src/Project/shared.d \
./Core/Src/Project/uart_processing.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Src/Project/%.o Core/Src/Project/%.su Core/Src/Project/%.cyclo: ../Core/Src/Project/%.c Core/Src/Project/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m0 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F030xC -c -I../Core/Inc -I../Drivers/STM32F0xx_HAL_Driver/Inc -I../Drivers/STM32F0xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32F0xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Core-2f-Src-2f-Project

clean-Core-2f-Src-2f-Project:
	-$(RM) ./Core/Src/Project/i2cProc_PAT.cyclo ./Core/Src/Project/i2cProc_PAT.d ./Core/Src/Project/i2cProc_PAT.o ./Core/Src/Project/i2cProc_PAT.su ./Core/Src/Project/proj_main.cyclo ./Core/Src/Project/proj_main.d ./Core/Src/Project/proj_main.o ./Core/Src/Project/proj_main.su ./Core/Src/Project/shared.cyclo ./Core/Src/Project/shared.d ./Core/Src/Project/shared.o ./Core/Src/Project/shared.su ./Core/Src/Project/uart_processing.cyclo ./Core/Src/Project/uart_processing.d ./Core/Src/Project/uart_processing.o ./Core/Src/Project/uart_processing.su

.PHONY: clean-Core-2f-Src-2f-Project

