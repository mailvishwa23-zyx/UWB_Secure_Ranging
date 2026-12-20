#include <stdint.h>

#define  DIG_DIAG  0x0fU // Digital diagnostics interface
#define  SYS_STATE 0x30U //state of system register


uint32_t dw3110_idlerc_check(void);

uint32_t dw3110_idlerc_check(){
    uint8_t sys_state_read[4]={0};
    uint8_t sys_state_pmsc;
    dw3110_read_reg(DIG_DIAG, SYS_STATE,sys_state_read , 4);
    sys_state_pmsc = sys_state_read[2];
    if(sys_state_pmsc == 0x01 || sys_state_pmsc == 0x02 ){
        return 1;
    }
    return 0;
}

//calbration for idle_rc

#define  OTP_IF   0x0bU // One Time Programmable memory interface file
#define  RF_CONF  0x07U // rf configuration file
#define  PMSC_CTRL   0x11U // Power management, timing and seq control file
#define  FS_CTRL    0x09U //  Frequency synthesiser control block file

#define  OTP_ADDR  0x04U // OTP address to which to program the data
#define  OTP_CFG  0x08U // OTP configuration register
#define  OTP_RDATA 0x10U // OTP read register
#define  LDO_TUNE_LOW  0x40U // ldo tuning register
#define  LDO_TUNE_HIGH  0x44U // ldo tuning register
#define  LDO_RLOAD   0x51U // ldo tuning register
#define  BIAS_CTRL    0x1fU // Analog blocks’ calibration values register
#define  XTAL    0x14U // Crystals may be trimmed using this register setting to tune out errors

static uint8_t otp_config[2];
void dw3110_otp_read(uint16_t address,uint32_t *data);

void dw3110_otp_read(uint16_t address,uint32_t *data){
    uint8_t otp_add[2];
    otp_add[0] = (uint8_t)(address & 0xFFU);
    otp_add[1] = (uint8_t)(address >> 8);
    otp_config[0] = 0x01U;
    otp_config[1] = 0x00U;
    uint8_t otp_data[4];
    dw3110_write_reg(OTP_IF,OTP_CFG,otp_config,2);
    dw3110_write_reg(OTP_IF,OTP_ADDR,otp_add,2);
    otp_config[0] = 0x02U;
    otp_config[1] = 0x00U;
    dw3110_write_reg(OTP_IF,OTP_CFG,otp_config,2);
    dw3110_read_reg(OTP_IF,OTP_RDATA,otp_data,4);
    *data = ( (uint32_t)otp_data[0] | (uint32_t)otp_data[1]<<8 | (uint32_t)otp_data[2]<<16 | (uint32_t)otp_data[3]<<24 );

}

void dw3110_calibration_idlerc(void);
void dw3110_calibration_idlerc(){
    //ldo calibration
    uint32_t ldo_data_low;
    uint32_t ldo_data_high;
    uint8_t ldo_tuning = 0x14U;
    dw3110_otp_read(0x0004U,&ldo_data_low);
    dw3110_otp_read(0x0005U,&ldo_data_high);
    if(ldo_data_low != 0x00U && ldo_data_high != 0x00U ){
        otp_config[0] = 0x80U;
        otp_config[1] = 0x00U;
        dw3110_write_reg(OTP_IF, OTP_CFG,otp_config, 2);
    }
    dw3110_write_reg(RF_CONF, LDO_RLOAD,&ldo_tuning , 1);

    // bias calibration
    uint32_t bias_data;
    dw3110_otp_read(0x000AU,&bias_data);
    if (bias_data !=0U){
        otp_config[0] = 0x00U;
        otp_config[1] = 0x01U;
        dw3110_write_reg(OTP_IF, OTP_CFG,otp_config, 2);
    }

    //crystal trim
    uint32_t xtal_data;
    dw3110_otp_read(0x001EU,&xtal_data);
    xtal_data = xtal_data & (0x3fu);
    if (xtal_data !=0U){
        dw3110_write_reg(FS_CTRL, XTAL, (uint8_t *)&xtal_data,1);
    }
}
uint32_t dw3110_write_reg(uint8_t reg_id, uint8_t offset, const uint8_t *data, size_t length);

// rf configuration for idle_rc
#define GEN_CFG_AES_1 0x01U // file

#define CHAN_CTRL 0x14 //Channel control register
#define RF_TX_CTRL_1 0x1A //Analog TX control registe
#define RF_TX_CTRL_2 0x1C //Analog TX control registe

#define PLL_CFG 0x00 //PLL configuration register in file 9
#define PLL_CC 0x04 //PLL coarse code register
#define PLL_CAL 0x08 //PLL calibration  register

#define  SEQ_CTRL 0x08 // PMSC sequencing control register

uint32_t rfconfig_idlerc(void);
uint32_t rfconfig_idlerc(void){
    uint32_t config_data = 0U | 3U<<1 | 9U<<3 | 9U<<8;
    dw3110_write_reg(GEN_CFG_AES_1,CHAN_CTRL,(uint8_t *)&config_data,2);
    config_data = 0x0EU;
    dw3110_write_reg(RF_CONF,RF_TX_CTRL_1,(uint8_t *)&config_data,1);
    config_data = 0x1C071134;
    dw3110_write_reg(RF_CONF,RF_TX_CTRL_2,(uint8_t *)&config_data,4);
    config_data = 0x1F3CU;
    dw3110_write_reg(FS_CTRL,PLL_CFG,(uint8_t *)&config_data,2);
    dw3110_otp_read(0x0035U,&config_data);
    if(config_data != 0){
        dw3110_masked_write(FS_CTRL, PLL_CC,0xFFC00080U, config_data & 0x003FFF7FU, 4);
        dw3110_masked_write(FS_CTRL,PLL_CAL,0xffffU,0x0002,2); 
    }
    dw3110_masked_write(FS_CTRL,PLL_CAL,0xFF03U,0x0080U,2);
    dw3110_masked_write(PMSC_CTRL,SEQ_CTRL,0xffffffffU,(1U << 8),4);//pll transition
}

// idle pll transition 
#define GEN_CFG_AES_0 0x00U // file

#define SYS_STATUS_44 0x44 //System event status register


uint32_t dw3110_idlepll_check(void);

uint32_t dw3110_idlepll_check(){
    uint32_t err=0;
    uint8_t sys_status_read[4];
    dw3110_read_reg(GEN_CFG_AES_0, SYS_STATUS_44,sys_status_read , 4);
    uint8_t pll_hilo = (sys_status_read[3] >>1) & 0x01;
    uint8_t cplock = (sys_status_read[0] >>1) & 0x01;
    if(pll_hilo == 1 || cplock == 0){
        err = 1;
        return err;
    }
    uint8_t sys_state_read[4]={0};
    uint8_t sys_state_pmsc;
    dw3110_read_reg(DIG_DIAG, SYS_STATE,sys_state_read , 4);
    sys_state_pmsc = sys_state_read[2];
    if(sys_state_pmsc == 0x3U){
        err =0;
        return 0;
    }
    return 1;
    // 1 is returned then error .
}

//transmit power configuration and pg calibration.
#define TX_CAL 0x08

#define TX_POWER 0x0c//TX power control register
#define PGC_STATUS 0x14
#define PG_CAL_TARGET 0x1C
#define PGC_CTRL 0x10

uint32_t dw3110_txpowerconfig(void);
uint32_t dw3110_txpowerconfig(){
    uint32_t txpowerconfig_data;
    dw3110_otp_read(0x0011,&txpowerconfig_data);
    if(txpowerconfig_data != 0U){
        dw3110_write_reg(GEN_CFG_AES_1,TX_POWER,(uint8_t *)&txpowerconfig_data,4);
    }
    uint32_t pg_cnt;
    uint8_t pg_status[2];
    uint32_t autocal_done=0;
    dw3110_otp_read(0x0018,&pg_cnt);
    uint16_t pg_cnt_16 = (uint16_t)((pg_cnt >> 16) & 0x0FFFU);
    if(pg_cnt_16 != 0U){
        dw3110_masked_write(TX_CAL, PG_CAL_TARGET,0xF000U, pg_cnt_16, 2);
        dw3110_masked_write(TX_CAL,PGC_CTRL,0xFFFFU, 0x0002U, 2);
        uint32_t timeout = 10000U;
        while(autocal_done == 0U && timeout != 0U){
            dw3110_read_reg(TX_CAL, PGC_STATUS, pg_status, 2);
            autocal_done = (pg_status[1] >> 4) & 0x01U;
            timeout--;
        }
        if(autocal_done == 0U){
            return 0U;
        }
    }
    return 1U;
    //return 1 on succes
}