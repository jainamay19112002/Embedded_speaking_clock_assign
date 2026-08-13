# =============================================================
# Makefile — Speaking Clock (QEMU / Cortex-M3 / FreeRTOS / lwIP)
# =============================================================

CC      = arm-none-eabi-gcc
AS      = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
SIZE    = arm-none-eabi-size

TARGET   = speaking_clock
BUILD    = build
LDSCRIPT = linker/stm32.ld

# -------------------------------------------------------------
# External directories
# -------------------------------------------------------------
FREERTOS_DIR = ./freertos
LWIP_DIR     = ./lwip

CPU = -mcpu=cortex-m3 -mthumb

# -------------------------------------------------------------
# Includes
# -------------------------------------------------------------
INCLUDES = \
	-Iinclude \
	-Iconfig \
	-Inetwork \
	-Istartup \
	-I$(FREERTOS_DIR)/include \
	-I$(FREERTOS_DIR)/portable/GCC/ARM_CM3 \
	-I$(FREERTOS_DIR)/portable/MemMang \
	-I$(LWIP_DIR)/src/include \
	-I$(LWIP_DIR)/src/include/ipv4

CFLAGS = $(CPU) -std=c99 -Wall -Wextra -Os \
	-ffunction-sections -fdata-sections \
	-ffreestanding -fno-builtin \
	$(INCLUDES)

ASFLAGS = $(CPU) -x assembler-with-cpp

LDFLAGS = $(CPU) \
	-T$(LDSCRIPT) \
	-Wl,--gc-sections \
	-nostartfiles \
	-lc -lgcc

# -------------------------------------------------------------
# Source files
# -------------------------------------------------------------
APP_SRCS = \
	src/main.c \
	src/syscalls.c \
	src/key_task.c \
	src/speech_task.c \
	src/ntp_task.c \
	src/eth_task.c \
	network/lwip_init.c \
	network/netif_qemu.c \
	network/sys_arch.c \
	network/ntp_client.c

FREERTOS_SRCS = \
	$(FREERTOS_DIR)/tasks.c \
	$(FREERTOS_DIR)/queue.c \
	$(FREERTOS_DIR)/list.c \
	$(FREERTOS_DIR)/portable/GCC/ARM_CM3/port.c \
	$(FREERTOS_DIR)/portable/MemMang/heap_4.c

LWIP_SRCS = \
	$(LWIP_DIR)/src/api/tcpip.c \
	$(LWIP_DIR)/src/core/def.c \
	$(LWIP_DIR)/src/core/dns.c \
	$(LWIP_DIR)/src/core/init.c \
	$(LWIP_DIR)/src/core/inet_chksum.c \
	$(LWIP_DIR)/src/core/ip.c \
	$(LWIP_DIR)/src/core/mem.c \
	$(LWIP_DIR)/src/core/memp.c \
	$(LWIP_DIR)/src/core/netif.c \
	$(LWIP_DIR)/src/core/pbuf.c \
	$(LWIP_DIR)/src/core/raw.c \
	$(LWIP_DIR)/src/core/stats.c \
	$(LWIP_DIR)/src/core/sys.c \
	$(LWIP_DIR)/src/core/timeouts.c \
	$(LWIP_DIR)/src/core/udp.c \
	$(LWIP_DIR)/src/core/ipv4/etharp.c \
	$(LWIP_DIR)/src/core/ipv4/icmp.c \
	$(LWIP_DIR)/src/core/ipv4/ip4.c \
	$(LWIP_DIR)/src/core/ipv4/ip4_addr.c \
	$(LWIP_DIR)/src/api/err.c \
	$(LWIP_DIR)/src/core/ipv4/acd.c \
	$(LWIP_DIR)/src/core/ipv4/dhcp.c \
	$(LWIP_DIR)/src/netif/ethernet.c

ASM_SRCS = \
	startup/startup_stm32.s

SRCS = $(APP_SRCS) $(FREERTOS_SRCS) $(LWIP_SRCS)
OBJS = $(patsubst %.c,$(BUILD)/%.o,$(notdir $(SRCS))) \
       $(patsubst %.s,$(BUILD)/%.o,$(notdir $(ASM_SRCS)))

# -------------------------------------------------------------
# Targets
# -------------------------------------------------------------
.PHONY: all clean run

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).bin
	@echo "Build complete."
	$(SIZE) $(BUILD)/$(TARGET).elf

# -------------------------------------------------------------
# Link
# -------------------------------------------------------------
$(BUILD)/$(TARGET).elf: $(OBJS) $(LDSCRIPT)
	@echo "[LD] Linking $@"
	$(CC) $(LDFLAGS) -o $@ $(OBJS)

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

# -------------------------------------------------------------
# Generic C compile rule
# -------------------------------------------------------------
$(BUILD)/%.o:
	@mkdir -p $(BUILD)
	@src=$$(find . $(FREERTOS_DIR) $(LWIP_DIR) -name $*.c | head -n 1); \
	echo "[CC] $$src"; \
	$(CC) $(CFLAGS) -c $$src -o $@

# -------------------------------------------------------------
# Assembly compile rule
# -------------------------------------------------------------
$(BUILD)/startup_stm32.o: startup/startup_stm32.s
	@mkdir -p $(BUILD)
	@echo "[AS] $<"
	$(AS) $(ASFLAGS) -c $< -o $@

# -------------------------------------------------------------
# Clean
# -------------------------------------------------------------
clean:
	rm -rf $(BUILD)
	@echo "Cleaned build directory."

# -------------------------------------------------------------
# Run in QEMU
# -------------------------------------------------------------
run: all
	@echo "Starting QEMU and TTS bridge..."
	@echo "Press 't' to trigger a time request."
	qemu-system-arm \
	    -machine mps2-an385 \
	    -cpu cortex-m3 \
	    -kernel $(BUILD)/$(TARGET).elf \
	    -nographic \
	    -serial mon:stdio \
	    -netdev user,id=net0,dns=8.8.8.8 \
	    -net nic,model=lan9118,netdev=net0 | python3 scripts/tts_bridge.py
