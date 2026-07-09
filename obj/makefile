################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################
-include ../makefile.init

RM := rm -rf

# All of the sources participating in the build are defined here
-include sources.mk
-include User/subdir.mk
-include Startup/subdir.mk
-include Peripheral/src/subdir.mk
-include Hardware/subdir.mk
-include Debug/subdir.mk
-include Core/subdir.mk
-include subdir.mk
-include objects.mk

ifneq ($(MAKECMDGOALS),clean)
ifneq ($(strip $(S_DEPS)),)
-include $(S_DEPS)
endif
ifneq ($(strip $(S_UPPER_DEPS)),)
-include $(S_UPPER_DEPS)
endif
ifneq ($(strip $(ASM_DEPS)),)
-include $(ASM_DEPS)
endif
ifneq ($(strip $(ASM_UPPER_DEPS)),)
-include $(ASM_UPPER_DEPS)
endif
ifneq ($(strip $(C_DEPS)),)
-include $(C_DEPS)
endif
endif

-include ../makefile.defs

# Add inputs and outputs from these tool invocations to the build variables 
SECONDARY_FLASH += \
LED.hex \

SECONDARY_LIST += \
LED.lst \

SECONDARY_SIZE += \
LED.siz \


# All Target
all: 
	$(MAKE) --no-print-directory main-build 

main-build: LED.elf secondary-outputs

# Tool invocations
LED.elf: $(OBJS) $(USER_OBJS_ESCAPE)
	@	riscv-none-embed-gcc -march=rv32imacxw -mabi=ilp32 -msmall-data-limit=8 -msave-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common -Wunused -Wuninitialized -g -T "d:\MounRiver_Studio_Setup_V240\CH32V307Project\DF\Ld\Link.ld" -nostartfiles -Xlinker --gc-sections -Wl,-Map,"LED.map" --specs=nano.specs --specs=nosys.specs -o "LED.elf" $(OBJS) $(LIBS)
LED.hex: LED.elf
	@	riscv-none-embed-objcopy -O ihex "LED.elf" "LED.hex"
LED.lst: LED.elf
	@	riscv-none-embed-objdump --all-headers --demangle --disassemble -M xw "LED.elf" > "LED.lst"
LED.siz: LED.elf
	riscv-none-embed-size --format=berkeley "LED.elf"

# Other Targets
clean:
	-$(RM) $(DIR_OBJS) $(SECONDARY_FLASH)$(SECONDARY_LIST)$(SECONDARY_SIZE) LED.elf
	-$(RM) $(DIR_EXPANDS) $(CALLGRAPH_DOT)
	-$(RM) $(DIR_DEPS)
secondary-outputs: $(SECONDARY_FLASH) $(SECONDARY_LIST) $(SECONDARY_SIZE)

.PHONY: all clean dependents

-include ../makefile.targets