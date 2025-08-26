/*
 * Project: avr_i2c_master_slave.c
 * Description: AVR TWI (I2C) unified example – Master/Slave – Read/Write in one file.
 * Usage: Enable one build variant below by uncommenting it OR pass -D flag to the compiler.
 */

// #define BUILD_MASTER_WRITE
// #define BUILD_MASTER_READ
// #define BUILD_SLAVE_WRITE
// #define BUILD_SLAVE_READ

#include <avr/io.h>
#include <stdint.h>

// 7-bit I2C slave address (e.g., 0x68 = 1101000)
#define I2C_ADDR 0x68

/* --------------------------------------------------------------------------
   MASTER SIDE (shared master helpers)
---------------------------------------------------------------------------*/
#if defined(BUILD_MASTER_WRITE) || defined(BUILD_MASTER_READ)
// Init master: SCL ≈ 50 kHz @ F_CPU = 8 MHz with TWBR = 0x47, prescaler = 1
static void i2c_init_master(void)
{
    TWSR = 0x00;            // prescaler = 1
    TWBR = 0x47;            // ~50 kHz
    TWCR = (1 << TWEN);     // TWI enable
}

// Send START condition
static void i2c_start(void)
{
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
    while ((TWCR & (1 << TWINT)) == 0) ;
}

// Write a byte (SLA or data)
static void i2c_write(uint8_t data)
{
    TWDR = data;
    TWCR = (1 << TWINT) | (1 << TWEN);
    while ((TWCR & (1 << TWINT)) == 0) ;
}

// Read a byte as master; last=0 -> ACK (more to read), last=1 -> NACK (last byte)
static uint8_t i2c_read_master(uint8_t last)
{
    if (last == 0)
        TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWEA);
    else
        TWCR = (1 << TWINT) | (1 << TWEN);
    while ((TWCR & (1 << TWINT)) == 0) ;
    return TWDR;
}

// Send STOP condition
static void i2c_stop(void)
{
    TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);
}
#endif

/* --------------------------------------------------------------------------
   SLAVE SIDE
---------------------------------------------------------------------------*/
#if defined(BUILD_SLAVE_WRITE) || defined(BUILD_SLAVE_READ)
// Init slave: write (7-bit << 1) to TWAR (R/W bit is not part of address)
static void i2c_init_slave(uint8_t slave7)
{
    TWCR = (1 << TWEN);                // TWI enable
    TWAR = (uint8_t)(slave7 << 1);     // 7-bit address
    // Clear INT flag and enable ACK
    TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWEA);
}

// Wait until addressed by master
static void i2c_listen(void)
{
    while ((TWCR & (1 << TWINT)) == 0) ;
}

// Read a byte as slave; last=0 -> ACK (more to read), last=1 -> NACK (single byte)
static uint8_t i2c_read_slave(uint8_t last)
{
    if (last == 0)
        TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWEA);
    else
        TWCR = (1 << TWINT) | (1 << TWEN);
    while ((TWCR & (1 << TWINT)) == 0) ;
    return TWDR;
}

// Send a byte as slave (when master requests read)
static void i2c_send(uint8_t data)
{
    TWDR = data;
    TWCR = (1 << TWINT) | (1 << TWEN);
    while ((TWCR & (1 << TWINT)) == 0) ;
}
#endif

/* --------------------------------------------------------------------------
   MAIN – Build-variant examples
---------------------------------------------------------------------------*/
#if defined(BUILD_MASTER_WRITE)
int main(void)
{
    i2c_init_master();                 // master init
    i2c_start();                       // START
    i2c_write((I2C_ADDR << 1) | 0);    // SLA+W
    i2c_write(0xF0);                   // example data byte
    i2c_stop();                        // STOP
    while (1) ;
    return 0;
}

#elif defined(BUILD_MASTER_READ)
int main(void)
{
    uint8_t val;
    DDRD = 0xFF;                       // display read byte on PORTD
    i2c_init_master();
    i2c_start();
    i2c_write((I2C_ADDR << 1) | 1);    // SLA+R
    val = i2c_read_master(1);          // read single byte (NACK)
    i2c_stop();
    PORTD = val;
    while (1) ;
    return 0;
}

#elif defined(BUILD_SLAVE_WRITE)
int main(void)
{
    i2c_init_slave(I2C_ADDR);          // this MCU is slave
    i2c_listen();                      // wait to be addressed
    i2c_send('E');                     // send one byte
    while (1) ;
    return 0;
}

#elif defined(BUILD_SLAVE_READ)
int main(void)
{
    uint8_t val;
    DDRD = 0xFF;                       // show received byte
    i2c_init_slave(I2C_ADDR);
    i2c_listen();
    val = i2c_read_slave(1);           // read single byte
    PORTD = val;
    while (1) ;
    return 0;
}

#else
int main(void)
{
    // No variant selected. Define one of:
    // BUILD_MASTER_WRITE, BUILD_MASTER_READ, BUILD_SLAVE_WRITE, BUILD_SLAVE_READ
    while (1) ;
    return 0;
}
#endif
