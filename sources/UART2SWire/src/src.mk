
INC_PATH += $(SRC_PATH)/inc

OUT_DIR += $(SRC_DIR) $(SRC_DIR)/usb/ $(SRC_DIR)/mcu/  

OBJS += \
$(OUT_PATH)$(SRC_DIR)/main.o \
$(OUT_PATH)$(SRC_DIR)/swire.o \
$(OUT_PATH)$(SRC_DIR)/swire_utils.o \
$(OUT_PATH)$(SRC_DIR)/egpio.o \
$(OUT_PATH)$(SRC_DIR)/espi.o \
$(OUT_PATH)$(SRC_DIR)/crc.o \
$(OUT_PATH)$(SRC_DIR)/analog.o \
$(OUT_PATH)$(SRC_DIR)/clock.o \
$(OUT_PATH)$(SRC_DIR)/mcu/div_mod.o \
$(OUT_PATH)$(SRC_DIR)/mcu/cstartup_825x_floader.o 

# Each subdirectory must supply rules for building sources it contributes
$(OUT_PATH)$(SRC_DIR)/%.o: $(PROJECT_PATH)$(SRC_DIR)/%.c
	@echo 'Building file: $<'
	@$(TC32_PATH)tc32-elf-gcc $(GCC_FLAGS) $(INCLUDE_PATHS) -c -o"$@" "$<"
	
$(OUT_PATH)$(SRC_DIR)/%.o: $(PROJECT_PATH)$(SRC_DIR)/%.S
	@echo 'Building file: $<'
	@$(TC32_PATH)tc32-elf-gcc $(GCC_FLAGS) $(ASM_FLAGS) $(INCLUDE_PATHS) -c -o"$@" "$<"