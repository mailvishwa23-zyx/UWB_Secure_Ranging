#include "dw3110.h"
#include "spi.h"
#include <stddef.h>
#include <stdbool.h>

#define DW3110_ERROR_INVALID_PARAM 1U
#define DW3110_MAX_REG_DATA 128U
#define DW3110_MAX_HEADER 2U
#define DW3110_SPI_MODE_NORMAL   0U
#define DW3110_SPI_MODE_MASK8    1U
#define DW3110_SPI_MODE_MASK16   2U
#define DW3110_SPI_MODE_MASK32   3U

static uint8_t spi_buffer[DW3110_MAX_REG_DATA + DW3110_MAX_HEADER];

static uint8_t dw3110_build_header(uint8_t reg_id, uint8_t offset, bool is_write, uint8_t mode, uint8_t *header){

    header[0] = (uint8_t)(reg_id << 1);

    if(is_write){
        header[0] |= (1U << 7);
    }

    if((offset == 0) && (mode == DW3110_SPI_MODE_NORMAL)){
        return 1;
    }
    else {
        header[0] |= (uint8_t)(offset >> 6) | (1U << 6);
        header[1] = (uint8_t)(((offset & 0x3FU) << 2) | mode);

        return 2;
    }
}

uint32_t dw3110_read_reg(uint8_t reg_id, uint8_t offset, uint8_t *data, size_t length){

    if((reg_id > 0x1F) || (offset > 0x7F) || (data == NULL) || (length == 0 || length > DW3110_MAX_REG_DATA)){
        return DW3110_ERROR_INVALID_PARAM;
    }
    
    uint8_t h_buffer[DW3110_MAX_HEADER];
    uint8_t header_len = dw3110_build_header(reg_id, offset, false, DW3110_SPI_MODE_NORMAL, h_buffer);

    uint32_t err;
    err = spi_transfer(h_buffer, header_len, spi_buffer, length+header_len);

    if(err != 0){
        return err;
    }

    for(size_t i=0; i<length; i++){
        data[i] = spi_buffer[i+header_len];
    }
    return 0;

}

uint32_t dw3110_write_reg(uint8_t reg_id, uint8_t offset, const uint8_t *data, size_t length){

    if((reg_id > 0x1F) || (offset > 0x7F) || (data == NULL) || (length == 0 || length > DW3110_MAX_REG_DATA)){
        return DW3110_ERROR_INVALID_PARAM;
    }

    uint8_t header_len = dw3110_build_header(reg_id, offset, true, DW3110_SPI_MODE_NORMAL, spi_buffer);

    for(size_t i=0; i<length; i++){
        spi_buffer[i+header_len] = data[i];
    }

    return spi_transfer(spi_buffer, header_len+length, NULL, 0);

}

uint32_t dw3110_fast_cmd(uint8_t cmd_id){

    if(cmd_id > 0x13){
        return DW3110_ERROR_INVALID_PARAM;
    }

    uint8_t cmd = (uint8_t)((1U << 7) | (cmd_id << 1) | 1U);

    return spi_transfer(&cmd, 1, NULL, 0);

}

uint32_t dw3110_masked_write(uint8_t reg_id, uint8_t offset, uint32_t and_mask, uint32_t or_mask, size_t mask_len){

    if((reg_id > 0x1F) || (offset > 0x7F)){
        return DW3110_ERROR_INVALID_PARAM;
    }

    uint8_t mode;

    switch(mask_len){
    case 1:
        mode = DW3110_SPI_MODE_MASK8;
        break;

    case 2:
        mode = DW3110_SPI_MODE_MASK16;
        break;

    case 4:
        mode = DW3110_SPI_MODE_MASK32;
        break;

    default:
        return DW3110_ERROR_INVALID_PARAM;
    }

    uint8_t header_len = dw3110_build_header(reg_id, offset, true, mode, spi_buffer);

    for(size_t i = 0; i < mask_len; i++){
    spi_buffer[i+header_len] = (uint8_t)(and_mask >> (8U * i));
    spi_buffer[i+header_len+mask_len] = (uint8_t)(or_mask >> (8U * i));
    }

    return spi_transfer(spi_buffer, header_len +(2U*mask_len), NULL, 0);

}

