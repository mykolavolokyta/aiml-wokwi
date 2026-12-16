#pragma once
#include <stdio.h>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/spi_master.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_rom_sys.h"

#define PIR 5
#define LAMP 6
#define PERIOD_PIN 16
#define COMMAND_PIN 17
static i2c_master_dev_handle_t imu, lcd;
static adc_oneshot_unit_handle_t adc;
static spi_device_handle_t reader;
static uint8_t rfid_ver, imu_id;

static i2c_master_dev_handle_t device(i2c_master_bus_handle_t bus, unsigned addr) {
    i2c_master_dev_handle_t dev;
    i2c_device_config_t cfg = {.dev_addr_length=I2C_ADDR_BIT_LEN_7,
        .device_address=addr,.scl_speed_hz=100000};
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus,&cfg,&dev));
    return dev;
}

static bool imu_read(uint8_t reg, uint8_t *buf, size_t n) {
    return i2c_master_transmit_receive(imu,&reg,1,buf,n,5)==ESP_OK;
}

// MFRC522 register addressing: bit 7 selects read, bits 6..1 select register.
static uint8_t rc(uint8_t reg, int value) {
    spi_transaction_t t={.flags=SPI_TRANS_USE_TXDATA|SPI_TRANS_USE_RXDATA,.length=16};
    t.tx_data[0]=(reg<<1)|(value<0 ? 0x80 : 0);
    t.tx_data[1]=(value<0 ? 0 : value);
    if(spi_device_polling_transmit(reader,&t)!=ESP_OK) return 0xff;
    return t.rx_data[1];
}
static void start_probe(void) {
    rc(0x01,0);                 // Idle
    rc(0x04,0x7f);              // clear ComIrqReg
    rc(0x0a,0x80);              // flush FIFO
    rc(0x09,0x52);              // WUPA, seven significant bits
    rc(0x0d,7);
    rc(0x01,0x0c);              // Transceive
    rc(0x0d,0x87);              // StartSend
}
static bool poll_card(void) {
    // Read the previous reply on the next sample instead of busy-waiting.
    bool ok=(rc(0x04,-1)&0x20) && !(rc(0x06,-1)&0x1b) && rc(0x0a,-1)==2;
    if(ok) { rc(0x09,-1); rc(0x09,-1); }
    start_probe();
    return ok;
}

static void init_io(void) {
    gpio_config_t out={.pin_bit_mask=(1ULL<<LAMP)|(1ULL<<PERIOD_PIN)|(1ULL<<COMMAND_PIN),
        .mode=GPIO_MODE_OUTPUT};
    gpio_config_t input={.pin_bit_mask=1ULL<<PIR,.mode=GPIO_MODE_INPUT,
        .pull_down_en=GPIO_PULLDOWN_ENABLE};
    ESP_ERROR_CHECK(gpio_config(&out));
    ESP_ERROR_CHECK(gpio_config(&input));
    i2c_master_bus_handle_t bus;
    i2c_master_bus_config_t buscfg={.i2c_port=0,.sda_io_num=8,.scl_io_num=9,
        .clk_source=I2C_CLK_SRC_DEFAULT,.glitch_ignore_cnt=7,.flags.enable_internal_pullup=true};
    ESP_ERROR_CHECK(i2c_new_master_bus(&buscfg,&bus));
    imu=device(bus,0x68);
    lcd=device(bus,0x27);
    uint8_t wake[]={0x6b,0};
    ESP_ERROR_CHECK(i2c_master_transmit(imu,wake,2,50));
    imu_read(0x75,&imu_id,1);

    adc_oneshot_unit_init_cfg_t unit={.unit_id=ADC_UNIT_1};
    adc_oneshot_chan_cfg_t channel={.atten=ADC_ATTEN_DB_12,.bitwidth=ADC_BITWIDTH_12};
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit,&adc));
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc,ADC_CHANNEL_3,&channel));
    spi_bus_config_t spi={.mosi_io_num=11,.miso_io_num=13,.sclk_io_num=12,
        .quadwp_io_num=-1,.quadhd_io_num=-1};
    spi_device_interface_config_t cfg={.clock_speed_hz=1000000,.mode=0,
        .spics_io_num=10,.queue_size=1};
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST,&spi,SPI_DMA_DISABLED));
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST,&cfg,&reader));
    rc(1,0x0f);
    vTaskDelay(pdMS_TO_TICKS(55));
    rfid_ver=rc(0x37,-1);
    rc(0x2a,0x80); rc(0x2b,0xa9); rc(0x2c,0); rc(0x2d,200);
    rc(0x15,0x40); rc(0x11,0x3d); rc(0x14,0x83);
    start_probe();
}

// PCF8574 P7..P4 = data, P3 = backlight, P2 = E, P0 = RS.
static void nibble(uint8_t hi, bool data) {
    uint8_t v=(hi&0xf0)|8|(data?1:0);
    uint8_t bytes[]={v,v|4,v};
    i2c_master_transmit(lcd,bytes,3,10);
}
static void put_lcd(uint8_t ch, bool data) {
    nibble(ch,data); nibble(ch<<4,data);
}
static void lcd_start(void) {
    vTaskDelay(pdMS_TO_TICKS(45));
    for(int n=0;n<3;n++) {
        nibble(0x30,false);
        vTaskDelay(pdMS_TO_TICKS(6));
    }
    nibble(0x20,false);
    put_lcd(0x28,false); put_lcd(0x0c,false);
    put_lcd(6,false); put_lcd(1,false);
    vTaskDelay(pdMS_TO_TICKS(3));
}
static void lcd_line(int row,const char *s) {
    put_lcd(row?0xc0:0x80,false);
    for(int i=0;i<16;i++) put_lcd(*s?*s++:' ',true);
}
