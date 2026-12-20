#ifndef DW3110_STS_CIA
#define DW3110_STS_CIA

#include <stdint.h>
#include <stdbool.h>

typedef struct{
    uint8_t sts_mode;
    uint16_t sts_len;
    bool sts_sdc;
    uint8_t sts_key[16];
    uint8_t sts_iv[16];
}dw3110_stsconfig_t;

typedef struct{
    bool cia_run_enable;
    bool pre_cia;
    bool sts_cia;
    bool min_diag;
    bool cia_opt;
    bool cia_wden;
    bool fp_agreed_en;
    bool sts_cq_en;
    bool sts_ss_en;
    bool sts_pgr_en;
}dw3110_ciaconfig_t;

uint32_t dw3110_configure_sts(const dw3110_stsconfig_t *config);
uint32_t dw3110_configure_cia(const dw3110_ciaconfig_t *config, uint16_t sts_len);

#endif