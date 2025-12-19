# Compiler
CC = riscv64-unknown-elf-gcc
OBJCOPY = riscv64-unknown-elf-objcopy

# Flags
CFLAGS = -Os -Wall -nostdlib -nostartfiles -march=rv32imaczicsr -mabi=ilp32
LDFLAGS = -T linker.ld  # You need a linker script

# Sources
SRC = start.S libc.c main.c system.c vcp.c vcp_desc.c neopixel.c i2c_hal.c console.c calendar.c time_sys.c config.c diffuser.c
OBJ = $(SRC:.c=.o)

# Target
TARGET = kernel

# WCHISP tool command (adjust if needed)
WCHISP = ./wchisp

all: $(TARGET).bin

# Compile C files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Assemble start.S
%.o: %.S
	$(CC) $(CFLAGS) -c $< -o $@

# Link
$(TARGET).elf: $(OBJ)
	$(CC) $(CFLAGS) $(OBJ) -o $@ $(LDFLAGS)

# Convert to binary
$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

# Flash using WCHISP
flash: $(TARGET).bin
	$(WCHISP) flash $(TARGET).bin

clean:
	rm -f *.o *.elf *.bin
