#include "driver/spi_master.h"
#include "esp_err.h"

class MyOctalSPI {
  spi_device_handle_t handle;
  int data_pins[8];
  int clk_pin;
  int cs_pin;

  // Initialize the SPI Bus: Configure and initialize the SPI bus with the correct pin mappings for Octal SPI.
  void init_spi_bus(void) {
    spi_bus_config_t buscfg = {
      .mosi_io_num = data_pins[0],//FSPIQ, data 0
      .miso_io_num = data_pins[1],//FSPID, data 1
      .sclk_io_num = clk_pin,
      .quadwp_io_num = data_pins[2],//FSPIWP, data 2
      .quadhd_io_num = data_pins[3], //FSPIHD, data 3
      .data4_io_num = data_pins[4], //FSPIIO4, data 4
      .data5_io_num = data_pins[5], //FSPIIO5, data 5
      .data6_io_num = data_pins[6], //FSPIIO6, data 6
      .data7_io_num = data_pins[7],//FSPIIO7, data 7
      .max_transfer_sz = 4096, // Adjust based on your requirements
      .flags = SPICOMMON_BUSFLAG_OCTAL,
    };

    // Initialize the SPI bus
    esp_err_t ret = spi_bus_initialize(FSPI_HOST, &buscfg, 1);
    if (ret != ESP_OK) {
        Serial.printf("Failed to initialize SPI bus: %s\n", esp_err_to_name(ret));
        return;
    }
  }

// Configure the SPI Device: Set up the SPI device interface configuration, including clock speed, mode, and chip select pin.
  void init_spi_device(void) {
    spi_device_interface_config_t devcfg = {
        .mode = 0,                          // SPI mode 0
        .clock_speed_hz = 16 * 1000 * 1000, // Clock out at 16 MHz
        .spics_io_num = cs_pin,            // CS pin
        .flags = SPI_DEVICE_HALFDUPLEX,
        .queue_size = 32,                    // Queue up to 32 transactions
    };

    esp_err_t ret = spi_bus_add_device(FSPI_HOST, &devcfg, &handle);
    if (ret != ESP_OK) {
        Serial.printf("Failed to add SPI device: %s\n", esp_err_to_name(ret));
        return;
    }
}

  public:
    MyOctalSPI(int *dataPins, int clkPin, int csPin){
      for (int k=0; k<8; k++) data_pins[k] = dataPins[k];
      clk_pin = clkPin;
      cs_pin = csPin;

    };

    void init(){
      for ( int k = 0 ; k < 8; k++ ) { pinMode( data_pins[k], OUTPUT ); }
      pinMode( clk_pin, OUTPUT );
      pinMode( cs_pin, OUTPUT );
      init_spi_bus();
      init_spi_device();
    };

    spi_transaction_t trans;
    void transfer(uint8_t *buffer, int size){
      spi_transaction_t t = {
          .flags = SPI_TRANS_MODE_OCT,
          .length = size * 8,                  // Length in bits
          .tx_buffer = buffer,
      };
      
      esp_err_t ret = spi_device_polling_transmit(handle, &t);
      if (ret != ESP_OK) {
          Serial.printf("SPI transaction failed: %s\n", esp_err_to_name(ret));
      }
    };

    void IRAM_ATTR transfer_async(uint8_t *buffer, int size){
      spi_transaction_t t = {
          .flags = SPI_TRANS_MODE_OCT,
          .length = size * 8,                  // Length in bits
          .tx_buffer = buffer,
      };
      trans = t;

      esp_err_t ret = spi_device_queue_trans(handle, &trans, 0);
      if (ret != ESP_OK) {
          Serial.printf("Failed to queue SPI transaction: %s\n", esp_err_to_name(ret));
      }
    }
};