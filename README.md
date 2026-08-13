# Speaking Clock (STM32 + FreeRTOS + lwIP)


---
Akshath Prasad (2025EET2475)  
Adnan Kadiwala (2025EET2883)  
Amay Jain (2025EET2478)  

---

An embedded "Speaking Clock" application implemented for the **MPS2-AN385 (Cortex-M3)** platform emulated in **QEMU**. The system synchronizes with an NTP server over a virtual network and announces the current Indian Standard Time (IST) via a Text-to-Speech (TTS) bridge on the host machine.

## Introduction
This project demonstrates the integration of a Real-Time Operating System (FreeRTOS) with a TCP/IP stack (lwIP) on an ARM Cortex-M3 target. It features a multi-tasking architecture where user input, network communication, and speech processing happen concurrently.

## Directory Structure
*   `src/`: Core application logic and FreeRTOS tasks (`key`, `ntp`, `speech`, `eth`).
*   `network/`: lwIP integration layer, NTP client implementation, and QEMU network interface drivers.
*   `include/`: Header files for IPC messages and speech tokens.
*   `config/`: Configuration headers for FreeRTOS (`FreeRTOSConfig.h`) and lwIP (`lwipopts.h`).
*   `freertos/`: Source code for the FreeRTOS kernel.
*   `lwip/`: Source code for the lwIP TCP/IP stack.
*   `scripts/`: 
    *   `tts_bridge.py`: A Python script that receives UART tokens from QEMU and performs TTS on the host.
    *   `run_qemu.ps1`: Helper script for running on Windows/PowerShell.
*   `linker/` & `startup/`: Linker scripts and assembly startup code for the ARM target.

## How to Run

### Prerequisites
*   **GNU Arm Embedded Toolchain**: `arm-none-eabi-gcc`
*   **QEMU**: `qemu-system-arm`
*   **Python 3**: For the TTS bridge.
*   **eSpeak (Optional)**: For better speech quality. The bridge will fallback to Windows PowerShell TTS if eSpeak is not found.

### Commands
1.  **Build the project**:
    ```bash
    make
    ```
2.  **Run the application**:
    ```bash
    make run
    ```
    This command starts QEMU and pipes its output directly into the `tts_bridge.py` script.

3.  **Interact**:
    Once the system starts and obtains an IP address via DHCP, press the **'t'** key in the terminal to request the current time.

## How it Works

### Key Aspects
*   **NTP Synchronization**: The `ntp_task` uses the lwIP UDP API to communicate with `pool.ntp.org`. It handles DNS resolution and SNTP protocol details to fetch UTC time, which is then offset to IST (+5:30).
*   **Multi-Tasking Architecture**:
    *   **ETH Task**: High priority; handles the ethernet driver polling and lwIP stack processing.
    *   **KEY Task**: Monitors UART input for the 't' trigger.
    *   **NTP Task**: Waits for a trigger, fetches time, and pushes results to a queue.
    *   **SPEECH Task**: Consumes time data from the queue and converts it into a stream of speech tokens.
*   **Token-Based Speech**: Instead of sending raw audio (which is resource-intensive), the firmware sends light-weight text tokens (e.g., `TOKEN FOURTEEN`) over UART.
*   **TTS Bridge**: The host-side Python script parses the UART stream. When it detects an `END` token, it reconstructs the sentence and invokes the host's TTS engine to "speak" the time.

### Inter-Process Communication (IPC)
*   **Semaphore**: Used by the `KEY` task to signal the `NTP` task that a user has requested the time.
*   **Queue**: Used by the `NTP` task to send a structured `time_msg` (hour, minute, second) to the `SPEECH` task for announcement.
