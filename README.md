# Circular Buffer Binary Logger

A compact binary logging system for resource-constrained embedded targets (ARM Cortex-M class).

## Overview

Log entries are encoded in a minimal binary format to reduce memory overhead on devices where RAM is scarce:

```
[1 byte level] [4 bytes timestamp_ms] [1 byte payload_len] [N bytes payload]
```

When the 256-byte ring buffer fills, the oldest entries are silently overwritten. This is intentional — on an embedded target you want the most recent trace data, not the oldest.

## Features

- Fixed 256-byte SRAM footprint, no dynamic allocation
- Binary encoding keeps per-entry overhead to 6 bytes
- Ring (overwrite) behavior on full buffer
- Log levels: DEBUG, INFO, WARN, ERROR, FAULT
- `log_dump()` outputs all buffered entries over stdout (or redirect to UART on target)

## Build and Run (host simulation)

```bash
gcc -o circular_logger circular_logger.c
./circular_logger
```

Expected output:
```
=== Log Dump (N bytes) ===
[  100 ms] INFO : DE AD BE EF
[  250 ms] WARN : 01 02 03
[  410 ms] FAULT: FF AB CD 00 11
[  600 ms] DEBUG: DE AD BE EF
=== End of Log ===
```

## Porting to an Embedded Target

Replace `get_tick_ms()` with your platform's SysTick counter (e.g. `HAL_GetTick()` on STM32).
Remove `main()` and call `log_write()` / `log_dump()` from your application code.
Redirect `printf` output to a UART or ITM trace port.

## Relevance

This is a simplified version of a logging subsystem implemented for an industrial embedded controller at Infiniti Electro-Optics on an ARM Cortex-M platform.
