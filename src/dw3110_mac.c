#include <stddef.h>
#include "dw3110_mac.h"
#include "dw3110.h"

#define DW3110_ERROR_INVALID_PARAM 1U
#define DW3110_ERROR_INVALID_FRAME 2U

uint32_t dw3110_configure_mac(const dw3110_macconfig_t *config){

    if((config == NULL) || (config->w4r_time) > 1075 || (config->rx_fwto) > 1075){
        return DW3110_ERROR_INVALID_PARAM;
    }

    uint32_t w4r_time = (uint32_t)(config->w4r_time) * 975U;
    uint32_t rx_fwto = (uint32_t)(config->rx_fwto) * 975U;
    uint16_t shortaddr = config->short_addr;
    uint16_t pan_id = config->pan_id;

    dw3110_write_reg(0x00, 0x0C, (const uint8_t *)&shortaddr, 2);
    dw3110_write_reg(0x00, 0x0E, (const uint8_t *)&pan_id, 2);

    dw3110_masked_write(0x00, 0x14, 0xFC00, 0x0002, 2);   // Frame Filter Configuration (Allow only data type frames)

    dw3110_masked_write(0x01, 0x08, 0xFFF00000, w4r_time, 4);
    dw3110_write_reg(0x00, 0x34, (const uint8_t *)&rx_fwto, 2);
    dw3110_masked_write(0x00, 0x36, 0xF0, (rx_fwto >> 16) & 0x0F, 1);

    uint32_t sys_cfg_or_mask = ((config->ffen) << 0) | ((!config->auto_fcs) << 1) | 
                               ((!config->fce_en) << 2) | ((!config->double_rxbuffer) << 3) | 
                               ((config->rx_wtoe) << 9) | ((config->auto_ack) << 11);
    dw3110_masked_write(0x00, 0x10, 0xF5F0, sys_cfg_or_mask, 2);

    return 0;
}

uint32_t dw3110_build_mac_frame(uint8_t seq_no, uint16_t pan_id, uint16_t dest_addr, uint16_t src_addr, const uint8_t *payload, size_t payload_len, uint8_t *frame, size_t frame_capacity, uint8_t *frame_len){

    if((payload_len > 0 && payload == NULL) || frame == NULL || frame_len == NULL || (frame_capacity < 9) || payload_len > (frame_capacity - 9) || payload_len > 116){
        return DW3110_ERROR_INVALID_PARAM;
    }

    frame[0] = 0x41;
    frame[1] = 0x88;
    frame[2] = seq_no;
    frame[3] = (uint8_t)(pan_id & 0x00FF);
    frame[4] = (uint8_t)(pan_id >> 8);
    frame[5] = (uint8_t)(dest_addr & 0x00FF);
    frame[6] = (uint8_t)(dest_addr >> 8);
    frame[7] = (uint8_t)(src_addr & 0x00FF);
    frame[8] = (uint8_t)(src_addr >> 8);

    for(size_t i=0; i<payload_len; i++){
        frame[i+9] = payload[i];
    }

    *frame_len = (uint8_t)(payload_len + 9);

    return 0;
}

uint32_t dw3110_mac_parser(const uint8_t *frame, size_t frame_len, dw3110_macparsed_t *parsed){

    if(frame == NULL || parsed == NULL || (frame_len < 9 || frame_len > 125)){
        return DW3110_ERROR_INVALID_PARAM;
    }

    uint16_t fcf = (uint16_t)frame[0] | (uint16_t)(frame[1] << 8);
    if(fcf != 0x8841){
        return DW3110_ERROR_INVALID_FRAME;
    }

    parsed->seq_no = frame[2];
    parsed->src_addr = (uint16_t)frame[7] | (uint16_t)(frame[8] << 8);
    parsed->payload = &frame[9];
    parsed=>payload_len = (uint16_t)(frame_len - 9);

    return 0;
}

