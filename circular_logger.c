/*
 * circular_logger.c
 *
 * Compact binary logging system using a fixed-size circular buffer.
 * Designed for resource-constrained embedded targets (ARM Cortex-M class).
 *
 * Log entries use a compact binary format to minimize overhead:
 *   [1 byte level][4 bytes timestamp_ms][1 byte payload_len][N bytes payload]
 *
 * When the buffer is full, the oldest entry is overwritten (ring behavior).
 */

#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdbool.h>

#define LOG_BUFFER_SIZE   256
#define MAX_PAYLOAD_LEN   32

typedef enum {
    LOG_DEBUG = 0x01,
    LOG_INFO  = 0x02,
    LOG_WARN  = 0x03,
    LOG_ERROR = 0x04,
    LOG_FAULT = 0x05,
} log_level_t;

typedef struct {
    uint8_t  level;
    uint32_t timestamp_ms;
    uint8_t  payload_len;
    uint8_t  payload[MAX_PAYLOAD_LEN];
} log_entry_t;

/* Circular buffer state */
static uint8_t  log_buf[LOG_BUFFER_SIZE];
static uint16_t write_idx = 0;
static uint16_t read_idx  = 0;
static uint16_t count     = 0;

/* Simulated tick counter - on real hardware this comes from SysTick */
static uint32_t tick_ms = 0;

static uint32_t get_tick_ms(void) {
    return tick_ms;
}

/*
 * Write raw bytes into the circular buffer.
 * Overwrites oldest data if full (ring behavior).
 */
static void buf_write(const uint8_t *data, uint16_t len) {
    for (uint16_t i = 0; i < len; i++) {
        log_buf[write_idx] = data[i];
        write_idx = (write_idx + 1) % LOG_BUFFER_SIZE;

        if (count == LOG_BUFFER_SIZE) {
            /* Overwrite: advance read pointer to discard oldest byte */
            read_idx = (read_idx + 1) % LOG_BUFFER_SIZE;
        } else {
            count++;
        }
    }
}

/*
 * Read raw bytes from the circular buffer.
 * Returns number of bytes actually read.
 */
static uint16_t buf_read(uint8_t *out, uint16_t len) {
    uint16_t n = (len < count) ? len : count;
    for (uint16_t i = 0; i < n; i++) {
        out[i] = log_buf[read_idx];
        read_idx = (read_idx + 1) % LOG_BUFFER_SIZE;
        count--;
    }
    return n;
}

/*
 * Encode and write a log entry into the circular buffer.
 */
void log_write(log_level_t level, const uint8_t *payload, uint8_t payload_len) {
    if (payload_len > MAX_PAYLOAD_LEN) {
        payload_len = MAX_PAYLOAD_LEN;
    }

    uint8_t frame[1 + 4 + 1 + MAX_PAYLOAD_LEN];
    uint8_t pos = 0;

    uint32_t ts = get_tick_ms();

    frame[pos++] = (uint8_t)level;
    frame[pos++] = (uint8_t)((ts >> 24) & 0xFF);
    frame[pos++] = (uint8_t)((ts >> 16) & 0xFF);
    frame[pos++] = (uint8_t)((ts >>  8) & 0xFF);
    frame[pos++] = (uint8_t)((ts      ) & 0xFF);
    frame[pos++] = payload_len;
    memcpy(&frame[pos], payload, payload_len);
    pos += payload_len;

    buf_write(frame, pos);
}

/*
 * Decode and print all entries currently in the buffer to stdout.
 * Useful for dumping the log over a debug UART or via GDB.
 */
void log_dump(void) {
    static const char *level_str[] = {
        [LOG_DEBUG] = "DEBUG",
        [LOG_INFO]  = "INFO ",
        [LOG_WARN]  = "WARN ",
        [LOG_ERROR] = "ERROR",
        [LOG_FAULT] = "FAULT",
    };

    uint8_t raw[LOG_BUFFER_SIZE];
    uint16_t n = buf_read(raw, LOG_BUFFER_SIZE);
    uint16_t pos = 0;

    printf("=== Log Dump (%u bytes) ===\n", n);

    while (pos + 6 <= n) {
        uint8_t level       = raw[pos++];
        uint32_t ts         = ((uint32_t)raw[pos]   << 24) |
                              ((uint32_t)raw[pos+1] << 16) |
                              ((uint32_t)raw[pos+2] <<  8) |
                              ((uint32_t)raw[pos+3]);
        pos += 4;
        uint8_t plen        = raw[pos++];

        if (pos + plen > n) break;

        printf("[%5lu ms] %s: ", (unsigned long)ts,
               (level >= LOG_DEBUG && level <= LOG_FAULT)
               ? level_str[level] : "?????");

        /* Print payload as hex */
        for (uint8_t i = 0; i < plen; i++) {
            printf("%02X ", raw[pos + i]);
        }
        printf("\n");
        pos += plen;
    }
    printf("=== End of Log ===\n");
}

/* --- Simple test harness (remove on embedded target) --- */
int main(void) {
    uint8_t msg1[] = {0xDE, 0xAD, 0xBE, 0xEF};
    uint8_t msg2[] = {0x01, 0x02, 0x03};
    uint8_t msg3[] = {0xFF, 0xAB, 0xCD, 0x00, 0x11};

    tick_ms = 100;
    log_write(LOG_INFO,  msg1, sizeof(msg1));

    tick_ms = 250;
    log_write(LOG_WARN,  msg2, sizeof(msg2));

    tick_ms = 410;
    log_write(LOG_FAULT, msg3, sizeof(msg3));

    tick_ms = 600;
    log_write(LOG_DEBUG, msg1, sizeof(msg1));

    log_dump();
    return 0;
}
