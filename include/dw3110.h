#ifndef DW3110_H
#define DW3110_H

#include <stdint.h>
#include <stddef.h>

#define DW3110_EXPECTED_ID 0xDECA0302UL

uint32_t dw3110_read_reg(uint8_t reg_id, uint8_t offset, uint8_t *data, size_t length);
uint32_t dw3110_write_reg(uint8_t reg_id, uint8_t offset, const uint8_t *data, size_t length);
uint32_t dw3110_fast_cmd(uint8_t cmd_id);
uint32_t dw3110_masked_write(uint8_t reg_id, uint8_t offset, uint32_t and_mask, uint32_t or_mask, size_t mask_len);

#endif