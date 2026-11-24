#include <nrf_sdm.h>
#include <nrf_svc.h>
#include <nrf_soc.h>
#include <nrf_nvic.h>
#include <ble_gatt.h>
#include <ble_gap.h>
#include <ble_err.h>
#include <ble.h>
#include <nrf52833.h>
#include "ble_gattc.h"
#include <string.h>



#define APP_BLE_CONN_CFG_TAG  1
#define APP_RAM_ORIGIN        0x20004000UL
#define APP_ATT_MTU           128

volatile uint32_t ble_debug_error = 0;   // Stores the last initialization error
volatile uint32_t ble_required_ram = 0;  // Stores the RAM address reported by S140 used for determining if we need more ram for s140
static ble_gap_scan_params_t scan_params = {0};
static uint8_t scan_buffer[BLE_GAP_SCAN_BUFFER_MIN];
static ble_data_t scan_data;

        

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
    cfg.conn_cfg.params.gap_conn_cfg.event_length = BLE_GAP_EVENT_LENGTH_DEFAULT; // the number of concurrent connection th edevice can make, here the default value is 3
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
    cfg.gap_cfg.role_count_cfg.periph_role_count = 0; 
    cfg.gap_cfg.role_count_cfg.central_role_count = 1;
    cfg.gap_cfg.role_count_cfg.central_sec_count = 1;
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
}


/*
GATT for central side 
*/

static uint8_t m_uuid_type;

ble_uuid128_t base_uuid = { .uuid128 = {
        0x9E, 0xCA, 0xDC, 0x24, 0x0E, 0xE5, 0xA9, 0xE0,
        0x93, 0xF3, 0xA3, 0xB5, 0x00, 0x00, 0x40, 0x6E
    }};

void scanning_conf(void)
{
    scan_params.active = 0;
    scan_params.interval = 160;
    scan_params.window = 80;
    scan_params.timeout = 0;
    scan_params.scan_phys = BLE_GAP_PHY_1MBPS;
    scan_params.filter_policy = BLE_GAP_SCAN_FP_ACCEPT_ALL;

    scan_data.p_data = scan_buffer;// when scanning starts data enters here
    scan_data.len = sizeof(scan_buffer);

}
uint32_t scan_start(void)
{
    return sd_ble_gap_scan_start(&scan_params, &scan_data);// data is stored
}
static uint8_t name_match(const uint8_t *data, uint16_t data_len)
{
    static const uint8_t target[] = "UWB_KEY";

    uint16_t i = 0;

    while (i < data_len)
    {
        uint8_t field_len = data[i];

        if (field_len == 0)
        {
            break;
        }

        if (field_len > data_len - i - 1)
        {
            break;
        }

        uint8_t field_type = data[i + 1];

        if (field_type == BLE_GAP_AD_TYPE_COMPLETE_LOCAL_NAME)
        {
            uint16_t name_len = field_len - 1;

            if (name_len == sizeof(target) - 1)
            {
                uint8_t matched = 1;

                for (uint16_t j = 0; j < name_len; j++)
                {
                    if (data[i + 2 + j] != target[j])
                    {
                        matched = 0;
                        break;
                    }
                }

                if (matched)
                {
                    return 1;
                }
            }
        }

        i += field_len + 1;
    }

    return 0;
}
uint32_t received(int8_t *rssi, uint8_t *new_report)
{
    uint32_t err;

    static uint32_t event_buffer[256];
    uint16_t event_length = sizeof(event_buffer);

    *new_report = 0;

    err = sd_ble_evt_get(
        (uint8_t *)event_buffer,
        &event_length
    );// now we are accessing the stored data
/*so now there is all kinds of data stored in event buffer array */
    if (err != NRF_SUCCESS)
    {
        return err;
    }

    ble_evt_t *event = (ble_evt_t *)event_buffer;// here we access those data as a ble_evt_t structure

    if (event->header.evt_id == BLE_GAP_EVT_ADV_REPORT)
    {
        ble_gap_evt_adv_report_t *report =
            &event->evt.gap_evt.params.adv_report;

        if (name_match(report->data.p_data, report->data.len))
        {
            *rssi = report->rssi;
            *new_report = 1;
        }

        // Resume scanning, regardless of whether the name matched.
        scan_data.len = sizeof(scan_buffer);

        err = sd_ble_gap_scan_start(NULL, &scan_data);

        if (err != NRF_SUCCESS)
        {
            return err;
        }
    }

    return NRF_SUCCESS;
}