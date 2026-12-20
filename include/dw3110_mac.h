#ifndef DW3110_MAC
#define DW3110_MAC

#include <stdint.h>
#include <stdbool.h>

typedef struct{
    uint16_t pan_id;
    uint16_t short_addr;
    bool ffen;              // Frame Filter Enable
    bool auto_fcs;          // Auto Frame Check Sequence (CRC) Enable
    bool fce_en;            // Frame Check Error Enable
    bool double_rxbuffer;    // Double RX Buffer Enable
    bool auto_ack;          // Auto acknowledgement Enable
    uint16_t w4r_time;      // Wait for Response Time (ms)
    bool rx_wtoe;           // RX wait timeout enable
    uint16_t rx_fwto;       // RX frame wait timeout (ms)
}dw3110_macconfig_t;

typedef struct{
    uint8_t seq_no;
    uint16_t src_addr;
    const uint8_t *payload;
    uint16_t payload_len;
}dw3110_macparsed_t;

uint32_t dw3110_configure_mac(const dw3110_macconfig_t *config);

uint32_t dw3110_build_mac_frame(
    uint8_t seq_no, 
    uint16_t pan_id, 
    uint16_t dest_addr, 
    uint16_t src_addr, 
    const uint8_t *payload, 
    size_t payload_len, 
    uint8_t *frame, 
    size_t frame_capacity, 
    uint8_t *frame_len
);

uint32_t dw3110_mac_parser(const uint8_t *frame, size_t frame_len, dw3110_macparsed_t *parsed);

#endif

