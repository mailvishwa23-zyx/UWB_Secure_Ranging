#include <nrf_sdm.h>
#include <nrf_svc.h>
#include <nrf_soc.h>
#include <nrf_nvic.h>
#include <ble_gatt.h>
#include <ble_gap.h>
#include <ble_err.h>
#include <ble.h>
#include <nrf52833.h>
#include "ble_gatts.h"
#include <string.h>

#define APP_BLE_CONN_CFG_TAG  1
#define APP_RAM_ORIGIN        0x20004000UL
#define APP_ATT_MTU           128
static uint8_t adv_handle = BLE_GAP_ADV_SET_HANDLE_NOT_SET;

        

// If softDevice encounters any internal fault

static void sd_fault_handler(uint32_t id,uint32_t pc, uint32_t info){
    volatile uint32_t fault_id = id;  // Type of Fault
    volatile uint32_t fault_pc = pc;  // PC on that instruction
    volatile uint32_t fault_info = info;  // information about the fault

    while(1){
         __ASM volatile("bkpt #0");
    }  // bkpt --> breakpoint
}

/*
Enable SoftDevice
*/

void enable_softdevice(void){

    const nrf_clock_lf_cfg_t clock_config = {
        .source = NRF_CLOCK_LF_SRC_XTAL,
        .rc_ctiv = 0,
        .rc_temp_ctiv = 0,
        .accuracy = NRF_CLOCK_LF_ACCURACY_20_PPM
    };

    uint32_t err = sd_softdevice_enable(&clock_config, sd_fault_handler); // Calls the fault_handler in case of internal fault
    if(err != NRF_SUCCESS) {
        while(1);
    }  // If the function returns NRF_SUCCESS, enabled successfully
}

/*
ble stack configuration
*/

void ble_stack_config(void){
    ble_cfg_t cfg; // call the union ble_cfg_t and give it a variable named cfg
    uint32_t err; // function return variable 
 
    memset(&cfg, 0, sizeof(cfg));
    cfg.conn_cfg.conn_cfg_tag = 1;
    cfg.conn_cfg.params.gap_conn_cfg.conn_count = 1; // connection count = 1
    cfg.conn_cfg.params.gap_conn_cfg.event_length = BLE_GAP_EVENT_LENGTH_DEFAULT; 
    err = sd_ble_cfg_set(BLE_CONN_CFG_GAP, &cfg, APP_RAM_ORIGIN);  
    if(err != NRF_SUCCESS){
        while(1);
    }

    memset(&cfg, 0, sizeof(cfg));
    cfg.conn_cfg.conn_cfg_tag = 1;
    cfg.conn_cfg.params.gatt_conn_cfg.att_mtu = APP_ATT_MTU;
    err = sd_ble_cfg_set(BLE_CONN_CFG_GATT, &cfg, APP_RAM_ORIGIN);  
    if(err != NRF_SUCCESS){
        while(1);
    }


    memset(&cfg, 0, sizeof(cfg));
    cfg.gap_cfg.role_count_cfg.periph_role_count = 1; 
    cfg.gap_cfg.role_count_cfg.central_role_count = 0;
    err = sd_ble_cfg_set(BLE_GAP_CFG_ROLE_COUNT, &cfg, APP_RAM_ORIGIN);
    if(err != NRF_SUCCESS){
        while(1);
    }

    memset(&cfg, 0, sizeof(cfg));
    cfg.common_cfg.vs_uuid_cfg.vs_uuid_count = 1;
    err = sd_ble_cfg_set(BLE_COMMON_CFG_VS_UUID, &cfg, APP_RAM_ORIGIN);
    if(err != NRF_SUCCESS){
        while(1);
    }
}

/*
enable BLE
*/

void ble_enable(void){
    uint32_t  ram_base = APP_RAM_ORIGIN;
   
    uint32_t err = sd_ble_enable(&ram_base); // ble is enabled with the ram information

    if(err == NRF_ERROR_NO_MEM){
        while(1); // stalls if APP_RAM_ORIGIN is too small for BLE stack
    }

    if(err != NRF_SUCCESS){
        while(1);
    }
}

void ble_irq_enable(void){
    uint32_t err;

    err = sd_nvic_SetPriority(SWI2_EGU2_IRQn, 6);
    if(err != NRF_SUCCESS){ while(1); }

    err = sd_nvic_ClearPendingIRQ(SWI2_EGU2_IRQn);
    if(err != NRF_SUCCESS){ while(1); }

    err = sd_nvic_EnableIRQ(SWI2_EGU2_IRQn);
    if(err != NRF_SUCCESS){ while(1); }

}

/*
ADVERTISING
*/

void gap_init(void){
    uint32_t err;

    // Name of the device appearing and how easy it is to access

    static ble_gap_conn_sec_mode_t security_mode;
    BLE_GAP_CONN_SEC_MODE_SET_NO_ACCESS(&security_mode); // mode = 0 ; level = 0
    const char name[] = "UWB_KEY";
    err = sd_ble_gap_device_name_set(&security_mode,(const uint8_t*)name, sizeof(name) - 1);
    if(err != NRF_SUCCESS){
        while(1);
    }

    // Connection timing parameters of peripherals

    static ble_gap_conn_params_t ppcp = {0}; // Initialise to zero
    ppcp.conn_sup_timeout = 400;
    ppcp.max_conn_interval = 60;
    ppcp.min_conn_interval = 16;
    ppcp.slave_latency = 0;
    err = sd_ble_gap_ppcp_set(&ppcp);
    if(err != NRF_SUCCESS){
        while(1);
    }
}


/*
GATT for peripheral side 
*/


static uint16_t m_service_handle;
static ble_gatts_char_handles_t m_rx_handles;
static ble_gatts_char_handles_t m_tx_handles;
static uint8_t m_uuid_type;



ble_uuid128_t base_uuid = { .uuid128 = {
        0x9E, 0xCA, 0xDC, 0x24, 0x0E, 0xE5, 0xA9, 0xE0,
        0x93, 0xF3, 0xA3, 0xB5, 0x00, 0x00, 0x40, 0x6E
    }};



uint32_t ble_gatt_periph(void){
    uint32_t err;


    err = sd_ble_uuid_vs_add(&base_uuid, &m_uuid_type);
    if(err != NRF_SUCCESS){
        return err;
    }

    ble_uuid_t srvc_uuid = {.uuid = 0x0001, .type = m_uuid_type};
    err = sd_ble_gatts_service_add(BLE_GATTS_SRVC_TYPE_PRIMARY, &srvc_uuid, &m_service_handle);
    if(err != NRF_SUCCESS){
        return err;
    }


    // RX characteristics

    ble_gatts_char_md_t rx_char_md = {0};
    rx_char_md.char_props.write         = 1; 
    rx_char_md.char_props.write_wo_resp = 1; 

    ble_gatts_attr_md_t rx_attr_md = {0};
    BLE_GAP_CONN_SEC_MODE_SET_NO_ACCESS(&rx_attr_md.read_perm);
    BLE_GAP_CONN_SEC_MODE_SET_OPEN(&rx_attr_md.write_perm); 
    rx_attr_md.vloc    = BLE_GATTS_VLOC_STACK;
    rx_attr_md.vlen    = 1;    
    
    ble_uuid_t rx_uuid = { .uuid = 0x0002, .type = m_uuid_type };
    ble_gatts_attr_t rx_attr = {0};
    rx_attr.p_uuid    = &rx_uuid;
    rx_attr.p_attr_md = &rx_attr_md;
    rx_attr.max_len   = APP_ATT_MTU - 3;

    err = sd_ble_gatts_characteristic_add(m_service_handle, &rx_char_md, &rx_attr, &m_rx_handles);
    if (err != NRF_SUCCESS) {
        return err;
    }

    // TX characteristics

    ble_gatts_attr_md_t cccd_md = {0}; 
    BLE_GAP_CONN_SEC_MODE_SET_OPEN(&cccd_md.read_perm);
    BLE_GAP_CONN_SEC_MODE_SET_OPEN(&cccd_md.write_perm);
    cccd_md.vloc = BLE_GATTS_VLOC_STACK;

    ble_gatts_char_md_t tx_char_md = {0};
    tx_char_md.char_props.notify = 1;
    tx_char_md.p_cccd_md         = &cccd_md;

    ble_gatts_attr_md_t tx_attr_md = {0};
    BLE_GAP_CONN_SEC_MODE_SET_NO_ACCESS(&tx_attr_md.read_perm);
    BLE_GAP_CONN_SEC_MODE_SET_NO_ACCESS(&tx_attr_md.write_perm);
    tx_attr_md.vloc = BLE_GATTS_VLOC_STACK;
    tx_attr_md.vlen = 1;

    ble_uuid_t tx_uuid = { .uuid = 0x0003, .type = m_uuid_type };
    ble_gatts_attr_t tx_attr = {0};
    tx_attr.p_uuid    = &tx_uuid;
    tx_attr.p_attr_md = &tx_attr_md;
    tx_attr.max_len   = APP_ATT_MTU - 3;

    return sd_ble_gatts_characteristic_add(m_service_handle, &tx_char_md, &tx_attr, &m_tx_handles);
}


uint32_t advertising(void)
{
    uint32_t err;

    static uint8_t adv_payload[] ={0x02,0x01,0x06,0x08,0x09,'U','W','B','_','K','E','Y'};

    ble_gap_adv_data_t adv_data = {0};
    adv_data.adv_data.p_data = adv_payload;
    adv_data.adv_data.len = sizeof(adv_payload);

    ble_gap_adv_params_t adv_params = {0};

    adv_params.properties.type = BLE_GAP_ADV_TYPE_CONNECTABLE_SCANNABLE_UNDIRECTED;
    adv_params.interval = 160;
    adv_params.duration = 0;
    adv_params.primary_phy = BLE_GAP_PHY_1MBPS;
    adv_params.filter_policy =BLE_GAP_ADV_FP_ANY;

    err = sd_ble_gap_adv_set_configure(&adv_handle, &adv_data, &adv_params);
    return err;
}
uint32_t adv_start(void)
{
    return sd_ble_gap_adv_start(
        adv_handle,
        APP_BLE_CONN_CFG_TAG
    );
}

