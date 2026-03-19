# X2000 Data Acquisition and Recording System

A multi-threaded embedded Linux application for the Ingenic X2000 platform that performs real-time data acquisition from multiple sources (ADC, TCP, UART) and stores data to TF card.

## Overview

This project implements a data recording system with the following features:
- **Multi-channel ADC data acquisition** (6 channels)
- **Network data reception** via TCP
- **Serial port data collection** via UART
- **Data storage** to TF card with timestamp
- **Authentication/Hash verification** for data integrity
- **Ping-Pong buffer** for efficient data buffering

## Architecture

The system uses a multi-threaded design with 5 concurrent threads:

| Thread | Function | Description |
|--------|----------|-------------|
| Thread 1 | `sadc_init` | SADC (ADC) data acquisition |
| Thread 2 | `data_storeage` | TF card data storage |
| Thread 3 | `tcp_init` | TCP network data reception |
| Thread 4 | `uart_init` | UART serial data collection |
| Thread 5 | `log_auth` | Data authentication/logging |

## Directory Structure

```
.
├── main.c              # Main entry point, thread management
├── Makefile            # Build configuration
├── alg/                # Algorithm utilities
│   ├── pp_buf.c/h      # Ping-pong buffer implementation
├── auth/               # Authentication module
│   ├── auth.c/h        # Data authentication/logging
├── crc/                # CRC checksum utilities
│   ├── crc16.c/h       # CRC16 implementation
│   └── crc32.c/h       # CRC32 implementation
├── hash/               # Hash utilities
│   ├── hash.c/h        # Hash functions
├── sadc/               # SADC (ADC) driver
│   ├── sadc.c/h        # ADC data acquisition
├── tcp/                # TCP network module
│   ├── tcp.c/h         # TCP client/server implementation
├── tf/                 # TF card storage
│   ├── tf.c/h          # TF card file operations
└── uart/               # UART serial module
    ├── ingenic_uart.c/h # Ingenic UART driver
    ├── uart_test.c/h    # UART test utilities
```

## Hardware Platform

- **SoC**: Ingenic X2000
- **Toolchain**: mips-linux-gnu-gcc 7.2.0 (glibc 2.29)
- **OS**: Embedded Linux

## Build Instructions

### Prerequisites

- MIPS cross-compilation toolchain
- Linux build environment

### Build

```bash
# Set the toolchain path in Makefile if needed
# Default: $(PWD)/../../prebuilts/toolchains/mips-gcc720-glibc229/bin/mips-linux-gnu-

# Build the project
make

# Clean build artifacts
make clean

# Install to target directory
make install EXEC_DIR=/path/to/target
```

## Data Format

### ADC Record Structure

```c
typedef struct ad_record {
    unsigned short head;        // Frame header
    unsigned short FrameID;     // Frame ID
    unsigned short SrcType;     // Source type
    unsigned short DataLen;     // Data length
    float Chn1;                 // Channel 1 value
    float Chn2;                 // Channel 2 value
    float Chn3;                 // Channel 3 value
    float Chn4;                 // Channel 4 value
    float Chn5;                 // Channel 5 value
    float Chn6;                 // Channel 6 value
    struct rtc_time rtc_tm;     // RTC timestamp
    unsigned int crc32;         // CRC32 checksum
} ad_record_t;
```

## Configuration

### Buffer Size

The default buffer size is configured for 72 samples per minute:
```c
#define BUFF_MAXLEN (72*60*1)   // 4320 samples buffer
```

### UART Configuration

Supported baud rates: 50 - 4000000 bps
Default configuration typically uses 115200 bps, 8 data bits, no parity, 1 stop bit.

## Thread Synchronization

The system uses the following synchronization mechanisms:
- **Read-Write Lock** (`pthread_rwlock_t`): Protects shared buffer access
- **Semaphore** (`sem_t`): Signals data availability between threads
- **Ping-Pong Buffer**: Double buffering for efficient data transfer

## Dependencies

- pthread (POSIX threads)
- Linux RTC subsystem
- Linux Watchdog subsystem

## License

[Specify your license here]

## Author

[Your name/organization]

## Notes

- The output binary is named `x2000_record_project`
- Data files are stored on TF card with timestamp-based filenames (format: YYYYMMDDHHMMSS.txt)
- Ensure proper permissions for accessing `/dev` devices (UART, RTC, etc.)
