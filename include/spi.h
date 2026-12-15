#ifndef SPI_H
#define SPI_H

#include <stdint.h>
#include <stddef.h>

uint32_t spi_init(void);
uint32_t spi_transfer(const uint8_t *tx_buffer, size_t tx_length, uint8_t *rx_buffer, size_t rx_length);

#endif
