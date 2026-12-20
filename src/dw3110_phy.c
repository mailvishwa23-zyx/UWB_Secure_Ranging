#include "dw3110_phy.h"
#include "dw3110.h"
#include <stdint.h>
#include <stddef.h>     

#define REG_FILE0 0x00U
#define REG_FILE1 0x01U
#define REG_FILE3 0x03U
#define REG_FILE6 0x06U
#define SYS_CFG_OFFSET 0x10U
#define CHAN_CTRL_OFFSET 0x14U
#define RX_SFD_TOC_OFFSET 0x2U
#define TX_FCTRL_OFFSET 0x24U
#define TX_FCTRL_OFFSET0 0x28U
#define PRE_TOC_OFFSET 0x04U
#define DTUNE3_OFFSET 0x0CU
#define DGC_CFG_OFFSET 0x18U
#define DGC_CFG0_OFFSET 0x1CU
#define DGC_CFG1_OFFSET 0x20U
#define DGC_LUT_0_OFFSET 0x38U
#define DGC_LUT_1_OFFSET 0x3CU
#define DGC_LUT_2_OFFSET 0x40U
#define DGC_LUT_3_OFFSET 0x44U
#define DGC_LUT_4_OFFSET 0x48U
#define DGC_LUT_5_OFFSET 0x4CU
#define DGC_LUT_6_OFFSET 0x50U


static uint32_t encode_pac(uint8_t pac_size, uint8_t *encode);

static uint32_t encode_preamble_length(uint16_t preamble_length, uint8_t *encode);


static uint32_t config_chan_ctrl(const dw3110_phyconfg_t *config){
    uint16_t reg = 0;
    uint32_t err;

    err = dw3110_read_reg(REG_FILE1, CHAN_CTRL_OFFSET, (uint8_t *)&reg, sizeof(reg));

    if(err != 0U){
        return err;
    }

    reg &= ~(0x1FFFU);

    if(config->channel == 9){
        reg |= 1U;
    }

    if(config->channel != 5U && config->channel != 9U){
        return 1U;
}

    reg |= ((uint32_t)config->sfd_type << 1);
    reg |= ((uint32_t)config->tx_preamble_code << 3);
    reg |= ((uint32_t)config->rx_preamble_code << 8);

    return dw3110_write_reg(REG_FILE1, CHAN_CTRL_OFFSET, (const uint8_t *)&reg, sizeof(reg));

}



static uint32_t config_tx_fctrl(const dw3110_phyconfg_t *config){
    uint32_t reg;
    uint16_t reg0 = 0U;
    uint32_t err;

    uint32_t preamble_length = (uint32_t)config->preamble_length;
    uint8_t encoded_preamble = 0U;

    err =  encode_preamble_length(preamble_length, &encoded_preamble);
    
    if(err != 0U){
        return err;
    }

    err = dw3110_read_reg(REG_FILE0, TX_FCTRL_OFFSET, (uint8_t *)&reg, sizeof(reg));

    if(err != 0U){
        return err;
    }

    reg &= ~(0x3ff | (0x0f << 12) | (1U << 10));

    reg |= (config->data_rate << 10) | (encoded_preamble<< 12) | (config->frame_length);

    err = dw3110_write_reg(REG_FILE0, TX_FCTRL_OFFSET0, (const uint8_t *)&reg0, sizeof(reg0));

    if(err != 0U){
        return err;
    }

    return dw3110_write_reg(REG_FILE0, TX_FCTRL_OFFSET, (const uint8_t *)&reg, sizeof(reg));
}

static uint32_t config_sys_cfg(const dw3110_phyconfg_t *config){
    uint32_t reg;
    uint32_t err;

    err = dw3110_read_reg(REG_FILE0, SYS_CFG_OFFSET, (uint8_t *)&reg, sizeof(reg));

    if(err != 0U){
        return err;
    }

    reg &= ~(0x03U << 4);

    reg |= ((uint32_t)config->phr_mode << 4) | ((uint32_t)config->phr_rate << 5);

    return dw3110_write_reg(REG_FILE0, SYS_CFG_OFFSET, (const uint8_t *)&reg, sizeof(reg));

}

 /* Data Rate, 1 is expected for for 6.81Mb/s and 0 is expected for for 850 kb/s */

    /* Frame length from 127 bytes(which is the IEEE802.15.4 standard) to 1023 bytes*/

    /* Preamble lengths are available from 32 to 4096, 0101 is expected for 128 symbols, which is 5 */

static uint32_t config_rx_sfd_toc(const dw3110_phyconfg_t *config){
    

    uint32_t preamble_length =config->preamble_length;
    uint32_t pac_size = config->pac_size;
    uint32_t sfd = (config->sfd_type == 2U) ? 16U : 8U;

    uint32_t total = preamble_length + sfd + 1;
    
    if(total <= pac_size || total - pac_size > UINT16_MAX){
        return 1U;
    }

    uint16_t reg = (uint16_t)(total - pac_size);

    return dw3110_write_reg(REG_FILE6,  RX_SFD_TOC_OFFSET, (const uint8_t *)&reg, sizeof(reg));

    //Timeout =  preamble length + 1 – PAC size + SFD length
}

static uint32_t config_dtune0(const dw3110_phyconfg_t *config){
    uint16_t reg = 0;
    uint32_t err;

    uint32_t pac_size = config->pac_size;
    uint8_t encoded_pac = 0U;
    err = encode_pac(pac_size, &encoded_pac);

    if(err != 0U){
        return err;
    }
    

    err = dw3110_read_reg(REG_FILE6, 0, (uint8_t *)&reg, sizeof(reg));

    if(err != 0U){
        return err;
    }

    reg &= ~(0x03U | (1U << 4));
    reg |= (uint32_t)encoded_pac;

    return dw3110_write_reg(REG_FILE6, 0, (const uint8_t *)&reg , sizeof(reg));

}
/* pac_size are as follows:
    0x00 – is used for a PAC of 8
    0x01 – is used for a PAC of 16
    0x02 – is used for a PAC of 32
    0x03 – is used for a PAC of 4.
    */


static uint32_t config_pre_toc(const dw3110_phyconfg_t *config){
    uint16_t reg = 0U;
    uint16_t preamble_timeout_detection = config->preamble_detection_timeout;
    // Use preamble timeout detection while testing // 

    return dw3110_write_reg(REG_FILE6, PRE_TOC_OFFSET, (const uint8_t *)&reg, sizeof(reg));
}

static uint32_t config_dtune3(const dw3110_phyconfg_t *config){
    uint32_t reg = 0U;

    reg |= 0xAF5F35CCU;

    return dw3110_write_reg(REG_FILE6, DTUNE3_OFFSET, (const uint8_t *)&reg, sizeof(reg));

}


static uint32_t config_rtune_dgc(const dw3110_phyconfg_t *config){
    uint32_t reg;
    uint32_t err;

    if(config->rx_preamble_code >= 9 && config->rx_preamble_code <= 24 ){
        // DGC_CFG
        uint16_t reg_0 = 0U;
        reg_0 |= (0x32U << 9 | 1U);
        err = dw3110_write_reg(REG_FILE3, DGC_CFG_OFFSET, (const uint8_t *)&reg_0, sizeof(reg_0));
        if(err != 0){
            return err;
        }

        // DGC_CFG0
        uint32_t reg = 0U;
        if(config->channel == 9 || config->channel == 5){
            reg |= 0x10000240U;
        }else {
            return 1U;
        }

        err = dw3110_write_reg(REG_FILE3, DGC_CFG0_OFFSET, (const uint8_t *)&reg, sizeof(reg));
        if(err != 0){
            return err;
        }
        reg = 0U;


        // DGC_CFG1
        
        if(config->channel == 9 || config->channel == 5){
            reg |= 0x1b6da489U;
        }else {
            return 1U;
        }

        err = dw3110_write_reg(REG_FILE3, DGC_CFG1_OFFSET, (const uint8_t *)&reg, sizeof(reg));

        if(err != 0){
            return err;
        }
        reg = 0U;

        // DGC_LUT_0
        
        if(config->channel == 9){
            reg |= 0x0002A8FEU;
        }else if(config->channel == 5){
            reg |= 0x0001C0FDU;
        }else {
            return 1U;
        }

        err = dw3110_write_reg(REG_FILE3, DGC_LUT_0_OFFSET, (const uint8_t *)&reg, sizeof(reg));

        if(err != 0){
            return err;
        }
        reg = 0U;

        // DGC_LUT_1
        
        if(config->channel == 9){
            reg |= 0x0002AC36U;
        }else if(config->channel == 5){
            reg |= 0x0001C43EU;
        }else {
            return 1U;
        }

        err = dw3110_write_reg(REG_FILE3, DGC_LUT_1_OFFSET, (const uint8_t *)&reg, sizeof(reg));

        if(err != 0){
            return err;
        }
        reg = 0U;

        // DGC_LUT_2
        
        if(config->channel == 9){
            reg |= 0x0002A5FEU;
        }else if(config->channel == 5){
            reg |= 0x0001C6BEU;
        }else {
            return 1U;
        }

        err = dw3110_write_reg(REG_FILE3, DGC_LUT_2_OFFSET, (const uint8_t *)&reg, sizeof(reg));

        if(err != 0){
            return err;
        }
        reg = 0U;

        // DGC_LUT_3
        
        if(config->channel == 9){
            reg |= 0x0002AF3EU;
        }else if(config->channel == 5){
            reg |= 0x0001C77EU;
        }else {
            return 1U;
        }

        err = dw3110_write_reg(REG_FILE3, DGC_LUT_3_OFFSET, (const uint8_t *)&reg, sizeof(reg));

        if(err != 0){
            return err;
        }
        reg = 0U;

        // DGC_LUT_4
        
        if(config->channel == 9){
            reg |= 0x0002AF7dU;
        }else if(config->channel == 5){
            reg |= 0x0001CF36U;
        }else {
            return 1U;
        }

        err = dw3110_write_reg(REG_FILE3, DGC_LUT_4_OFFSET, (const uint8_t *)&reg, sizeof(reg));

        if(err != 0){
            return err;
        }
        reg = 0U;

        // DGC_LUT_5
           
        if(config->channel == 9){
            reg |= 0x0002AFB5U;
        }else if(config->channel == 5){
            reg |= 0x0001CFB5U;
        }else {
            return 1U;
        }
        err = dw3110_write_reg(REG_FILE3, DGC_LUT_5_OFFSET, (const uint8_t *)&reg, sizeof(reg));

        if(err != 0){
            return err;
        }
        reg = 0U;

        // DGC_LUT_6
    
        if(config->channel == 9){
            reg |= 0x0002AFB5U;
        }else if(config->channel == 5){
            reg |= 0x0001CFF5U;
        }else {
            return 1U;
        }
        err = dw3110_write_reg(REG_FILE3, DGC_LUT_6_OFFSET, (const uint8_t *)&reg, sizeof(reg));

        if(err != 0){
            return err;
        }

    }
    return 0U;
}







static uint32_t encode_pac(uint8_t pac_size, uint8_t *encode){
    switch (pac_size)
    {
    case 8:
        *encode = 0U;
        break;
    case 16:
        *encode = 1U;
        break;      
    case 32:
        *encode = 2U;
        break;    
    case 4:
        *encode = 3U;
        break;
    default: return 1;
    }
    return 0;
}



static uint32_t encode_preamble_length(uint16_t preamble_length, uint8_t *encode){
    switch (preamble_length)
    {
    case 32:
        *encode = 0x04;
        break;
    case 64:
        *encode = 0x01;
        break;
    case 128:
        *encode = 0x05;
        break;
    case 256:
        *encode = 0x09;
        break;
    case 512:
        *encode = 0x0d;
        break;
    case 1024:
        *encode = 0x02;
        break;
    case 1536:
        *encode = 0x06;
        break;
    case 2048:
        *encode = 0x0a;
        break;
    case 4096:
        *encode = 0x03;
        break;
    default: return 1;
    }
    return 0;
}

uint32_t dw3110_configure_phy(const dw3110_phyconfg_t *config){
    if(config == NULL){
        return 1U;
    }
    
    uint32_t err;

    err = config_chan_ctrl(config);
    if(err != 0U){
        return err;
    }
    
    err = config_tx_fctrl(config);
    if(err != 0U){
        return err;
    }

    err = config_rx_sfd_toc(config);
    if(err != 0U){
        return err;
    }

    err = config_dtune0(config);
    if(err != 0U){
        return err;
    }

    err = config_sys_cfg(config);
    if(err != 0U){
        return err;
    }

    err = config_pre_toc(config);
    if(err != 0U){
        return err;
    }

    err = config_dtune3(config);
    if(err != 0U){
        return err;
    }

    err = config_rtune_dgc(config);
    if(err != 0U){
        return err;
    }

    return 0;
}