#include <stddef.h>
#include "dw3110_sts_cia.h"
#include "dw3110.h"

#define DW3110_ERROR_INVALID_PARAM 1U

uint32_t dw3110_configure_sts(const dw3110_stsconfig_t *config){

    if((config == NULL) || (config->sts_mode > 3) || ((config->sts_len) < 32 || (config->sts_len) > 2048 || ((config->sts_len) % 8) != 0)){
        return DW3110_ERROR_INVALID_PARAM;
    }

    uint8_t sts_len = (uint8_t)(((config->sts_len) / 8) - 1);

    uint32_t sys_cfg_or_mask = ((config->sts_mode) << 12) | ((config->sts_sdc) << 15);
    dw3110_masked_write(0x00, 0x10, 0x4FFF, sys_cfg_or_mask, 2);

    dw3110_write_reg(0x02, 0x00, &sts_len, 1);
    dw3110_write_reg(0x02, 0x0C, config->sts_key, 16);
    dw3110_write_reg(0x02, 0x1C, config->sts_iv, 16);
    dw3110_masked_write(0x02, 0x04, 0xFF, 0x01, 1); // LOAD_IV

    return 0;
}

uint32_t dw3110_configure_cia(const dw3110_ciaconfig_t *config, uint16_t sts_len){

    if(config == NULL || (sts_len < 32 || sts_len > 2048 || (sts_len % 8) != 0)){
        return DW3110_ERROR_INVALID_PARAM;
    }
    uint32_t seq_ctrl3_or_mask = ((config->cia_run_enable) << 1);
    dw3110_masked_write(0x11, 0x0A, 0xFD, seq_ctrl3_or_mask, 1);

    uint32_t sys_cfg_or_mask = ((config->pre_cia) << 7 | (config->sts_cia) << 8);
    dw3110_masked_write(0x00, 0x10, 0xFE7F, sys_cfg_or_mask, 2);

    uint32_t cia_conf_or_mask = ((config->min_diag) << 4);
    dw3110_masked_write(0x0E, 0x02, 0xEF, cia_conf_or_mask, 1);

    uint32_t diag_tmc4_or_mask = (config->cia_wden);
    dw3110_masked_write(0x0F, 0x27, 0xFE, diag_tmc4_or_mask, 1);

    uint32_t sts_conf1_or_mask = ((config->fp_agreed_en) << 4 | (config->sts_cq_en) << 5 | (config->sts_ss_en) << 6 | (config->sts_pgr_en) << 7);
    dw3110_masked_write(0x0E, 0x19, 0x0F, sts_conf1_or_mask, 1);

    if(config->cia_opt){
        uint8_t cia_opt = 0x9B;
        dw3110_write_reg(0x0E, 0x16, &cia_opt, 1);
    }

    uint8_t sts_mnth = 0;
    switch(sts_len){
        case 64:
            sts_mnth = 12;
            break;
        case 128:
            sts_mnth = 17;
            break;
        case 256:
            sts_mnth = 24;
            break;
        default:
            while (((2U * sts_mnth + 1U) * (2U * sts_mnth + 1U)) <= (9UL * sts_len)){
                sts_mnth++;
            }
            break;
    }
    dw3110_masked_write(0x0E, 0x14, 0x80, sts_mnth, 1);

    return 0;
}

