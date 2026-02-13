GCC = i686-elf-gcc
AS = i686-elf-as
LD = i686-elf-gcc
GRUB_MKRESCUE = grub-mkrescue

SRC_DIR = src
BIN_DIR = bin
ISO_DIR = isodir

BOOT_SRC = $(SRC_DIR)/boot.s
KERNEL_SRC = $(SRC_DIR)/kernel.c
LINKER_SCRIPT = $(SRC_DIR)/linker.ld
GRUB_CFG = $(SRC_DIR)/grub.cfg

BOOT_OBJ = $(BIN_DIR)/boot.o
KERNEL_OBJ = $(BIN_DIR)/kernel.o
TARGET = $(BIN_DIR)/myos

ISO_IMAGE = myos.iso


CFLAGS = -c -std=gnu99 -ffreestanding -O2 -Wall -Wextra
LDFLAGS = -T $(LINKER_SCRIPT) -ffreestanding -O2 -nostdlib -lgcc

.PHONY: all clean iso

# Builds all the binaries
all: $(TARGET)

# Links boot.o and kernel.o with linker.ld
$(TARGET): $(BOOT_OBJ) $(KERNEL_OBJ)
	$(LD) $(LDFLAGS) -o $@ $^

# Compiles boot.s -> boot.o
$(BOOT_OBJ): $(BOOT_SRC) | $(BIN_DIR)
	$(AS) $(BOOT_SRC) -o $@

# Compiles kernel.c -> kernel.o
$(KERNEL_OBJ): $(KERNEL_SRC) | $(BIN_DIR)
	$(GCC) $(CFLAGS) $(KERNEL_SRC) -o $@

# Makes a bin/ directory
$(BIN_DIR):
	mkdir -p $(BIN_DIR)

# Build the iso for running on a virtual machine
iso: $(TARGET)
	mkdir -p $(ISO_DIR)/boot/grub
	cp $(TARGET) $(ISO_DIR)/boot/
	cp $(GRUB_CFG) $(ISO_DIR)/boot/grub/
	$(GRUB_MKRESCUE) -o $(ISO_IMAGE) $(ISO_DIR)

# Clean everything
clean:
	rm -rf $(BIN_DIR) $(ISO_IMAGE) $(ISO_DIR)
