all : flash

TARGET:=dlg1414
TARGET_MCU:=CH32V203C8T6
TARGET_MCU_PACKAGE:=CH32V203C8T6

include ch32fun/ch32fun/ch32fun.mk

flash: $(TARGET).elf
	wchisp flash $<
clean : cv_clean
