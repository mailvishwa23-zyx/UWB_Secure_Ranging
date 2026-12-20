#ifndef DW3110_PHY
#define DW3110_PHY

#include <stdint.h>

typedef struct 
{
    uint8_t channel;           // CHAN_CTRL
    uint8_t tx_preamble_code;  // CHAN_CTRL
    uint8_t rx_preamble_code;  // CHAN_CTRL
    uint8_t sfd_type;          // CHAN_CTRL
    uint16_t preamble_length;  // TX_FCTRL
    uint8_t data_rate;         // TX_FCTRL
    uint8_t frame_length;      // TX_FCTRL
    uint8_t pac_size;          // DTUNE0
    uint16_t sfd_timeout;      // RX_SFD_TOC
    uint8_t phr_mode;          // SYS_CFG
    uint8_t phr_rate;          // SYS_CFG
    uint16_t preamble_detection_timeout;  // PRE_TOC
}dw3110_phyconfg_t; 

    /* Channel is between channel 5 and channel 9, as these are the available ones in DW3110
    Channel 5 for better penetration and better distance coverage,
    Channel 9 for lower propagation losses*/

    /* pac_size are as follows:
    0x00 – is used for a PAC of 8
    0x01 – is used for a PAC of 16
    0x02 – is used for a PAC of 32
    0x03 – is used for a PAC of 4.
    */

    /* Data Rate, 1 is expected for for 6.81Mb/s and 0 is expected for for 850 kb/s */

    /* Frame length from 127 bytes(which is the IEEE802.15.4 standard) to 1027 bytes*/

    /* Preamble lengths are available from 32 to 4096, 0101 is expected for 128 symbols, which is 5 */


uint32_t dw3110_configure_phy(const dw3110_phyconfg_t *config);

#endif