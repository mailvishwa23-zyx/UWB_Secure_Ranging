#include "spi.h"
#include "nrfx_spim.h"
#include "nrf_gpio.h"
#include <stdbool.h>

#define SPI_SCK_PIN NRF_GPIO_PIN_MAP(0,3)
#define SPI_MOSI_PIN NRF_GPIO_PIN_MAP(0,8)
#define SPI_MISO_PIN NRF_GPIO_PIN_MAP(0,29)
#define SPI_CS_PIN NRF_GPIO_PIN_MAP(1,6)

static const nrfx_spim_t spi_instance = NRFX_SPIM_INSTANCE(2);

uint32_t spi_init(void){

    nrfx_spim_config_t config = {0};
    config.sck_pin = SPI_SCK_PIN;
    config.mosi_pin = SPI_MOSI_PIN;
    config.miso_pin = SPI_MISO_PIN;
    config.ss_pin = SPI_CS_PIN;
    config.ss_active_high = false;
    config.irq_priority = 6;
    config.orc = 0x00;
    config.frequency = NRF_SPIM_FREQ_1M;
    config.mode = NRF_SPIM_MODE_0;
    config.bit_order = NRF_SPIM_BIT_ORDER_MSB_FIRST;
    config.miso_pull = NRF_GPIO_PIN_NOPULL;
    config.skip_gpio_cfg = false;
    config.skip_psel_cfg = false;

    nrfx_err_t err;

    err = nrfx_spim_init(
        &spi_instance,
        &config,
        NULL,
        NULL
    );
    
    if(err != NRFX_SUCCESS){
        return err;
    }
    return 0;
    
}

uint32_t spi_transfer(const uint8_t *tx_buffer, size_t tx_length, uint8_t *rx_buffer, size_t rx_length){

    if ((tx_length > 0 && tx_buffer == NULL) || (rx_length > 0 && rx_buffer == NULL) || (tx_length == 0 && rx_length == 0)){
        return NRFX_ERROR_INVALID_PARAM;
    }

    nrfx_spim_xfer_desc_t xfer = {0};
    xfer.p_tx_buffer = tx_buffer;
    xfer.tx_length = tx_length;
    xfer.p_rx_buffer = rx_buffer;
    xfer.rx_length = rx_length;

    nrfx_err_t err;

    err = nrfx_spim_xfer(
        &spi_instance,
        &xfer,
        0
    );

    if(err != NRFX_SUCCESS){
        return err;
    }
    return 0;
}