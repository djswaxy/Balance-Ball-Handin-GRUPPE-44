#include <cstdint>
#include <cstring>
#include <thread>
#include <iostream>
#include <algorithm>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include "broker.hpp"
#include "accelerometer.hpp"

// Initialize SPI bus
void Accelerometer::initSPI(std::string path_name) {
    /*
     * TODO: See exercise text
     */


    // from BMI160.cpp
    // Open SPI device
  fd = open(path_name.c_str(), O_RDWR);
  if (fd < 0) { perror("open()"); throw std::runtime_error("open() failed"); }

  // Define SPI protocol settings
  uint8_t mode = SPI_MODE_0;
  uint8_t bits = SPI_BITS_PER_WORD;
  uint32_t speed = SPI_SPEED;

  // Write settings to kernel SPI interface
  ioctl(fd, SPI_IOC_RD_MODE, &mode);
  ioctl(fd, SPI_IOC_RD_BITS_PER_WORD, &bits);
  ioctl(fd, SPI_IOC_RD_MAX_SPEED_HZ, &speed);
  ioctl(fd, SPI_IOC_WR_MODE, &mode);
  ioctl(fd, SPI_IOC_WR_BITS_PER_WORD, &bits);
  ioctl(fd, SPI_IOC_WR_MAX_SPEED_HZ, &speed);

}

// Read from register
int Accelerometer::readReg(uint8_t reg, uint8_t nbytes) {
    /*
     * TODO: See exercise text
     */


    // from BMI160.cpp
  if (nbytes > MAXBUFSIZE) { return -1; }

  uint8_t buf[nbytes+1] = {0}; // Internal buffer with all array elements initialized to 0
  buf[0] = reg | (1<<7); // Address of BMI160 register to read from, with READ bit set to 1

  // Initialize all SPI data transfer settings
  tx[0].tx_buf = (__u64)buf;
  tx[0].rx_buf = (__u64)buf;
  tx[0].len = (__u32)nbytes + 1;
  tx[0].cs_change = 0;
  tx[0].delay_usecs = 0;
  tx[0].speed_hz = SPI_SPEED;
  tx[0].bits_per_word = SPI_BITS_PER_WORD;

  // Start SPI data transfer
  if (ioctl(fd, SPI_IOC_MESSAGE(1), &tx[0]) < 0) { perror("ioctl()"); close(fd); return -1; }

  // Copy all data to external buffer
  for (int i = 0; i < nbytes; ++i) { buffer[i] = buf[i+1]; }
  return 0;
  
}

// Write to register
int Accelerometer::writeReg(uint8_t reg, uint8_t data) {
    /*
     * TODO: See exercise text
     */
  uint8_t buf[2] = {0}; // Internal buffer with all array elements initialized to 0
  buf[0] = reg & ~(1<<7); // Address of BMI160 register to write to, with READ bit set to 0
  buf[1] = data; // Data byte to write to BMI160 register

  // Initialize all SPI data transfer settings
  tx[0].tx_buf = (__u64)buf;
  tx[0].rx_buf = (__u64)buf;
  tx[0].len = (__u32)sizeof(buf);
  tx[0].cs_change = 0;
  tx[0].delay_usecs = 0;
  tx[0].speed_hz = SPI_SPEED;
  tx[0].bits_per_word = SPI_BITS_PER_WORD;

  // Start SPI data transfer
  if (ioctl(fd, SPI_IOC_MESSAGE(1), &tx[0]) < 0) { perror("ioctl()"); close(fd); return -1; }
  return 0;
}

//Turn on accelerometer
void Accelerometer::startAccel(void) {
    /*
     * TODO: See exercise text
     */

  memset(&tx,0,sizeof(tx));
  memset(&buffer,0,sizeof(buffer));

  if (writeReg(BMI160_CMD_REG, 0x11) < 0) {
    std::cerr << "writeReg in startaccell() failed\n";
    close(fd);
    throw std::runtime_error("writeReg() failed");
  }

  // Sleep to allow gyro to start up
  usleep(10000);
}

// Check if accelerometer data is available
bool Accelerometer::isAccelDataAvailable(void) {
    /*
     * TODO: See exercise text
     */

  memset(&tx,0,sizeof(tx));
  memset(&buffer,0,sizeof(buffer));


  if (readReg(BMI160_STATUS_REG, 1) < 0) {
    std::cerr << "readReg() failed\n";
    close(fd);
    throw std::runtime_error("readReg() failed");
    return false;
  }
  return ((buffer[0] & 0b10000000) == 0b10000000);
}

// Read accelerometer data (6 bytes)
void Accelerometer::readAccel(void) {
    /*
     * TODO: See exercise text
     */

  memset(&tx,0,sizeof(tx));
  memset(&buffer,0,sizeof(buffer));

  if (readReg(BMI160_ACCEL_REG, 6) < 0) {
    std::cerr << "readReg() failed\n";
    close(fd);
     throw std::runtime_error("readReg() failed");
  }
}

Accelerometer::Accelerometer(std::string path_name)
{
    /* 
     * TODO:
     * `initSPI` and `startAccel`
     */
    
     initSPI(path_name); 
     startAccel();

    isActive = true;
}

Accelerometer::~Accelerometer()
{
    isActive = false;
    /*
     * TODO:
     * Close File descriptors
     */
    close(fd);
}

void Accelerometer::accelerometerThread()
{
    char buf[16];
    while (isActive)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(500));

        // Check if Accelerometer data is available
        // in while loop. Sleep for 100 
        // microseconds, if not
        while (!isAccelDataAvailable()) {
            std::this_thread::sleep_for(std::chrono::microseconds(100));
        }

        // Read acceleration data
        readAccel();

        // Convert to doubles (x,y,z)
        double ax = (double)(((int16_t)(buffer[1] << 8 | buffer[0])) / BMI160_ACCEL_SENS);// * 9.81 if no work
        double ay = (double)(((int16_t)(buffer[3] << 8 | buffer[2])) / BMI160_ACCEL_SENS); // * 9.81 if no work
        double az = (double)(((int16_t)(buffer[5] << 8 | buffer[4])) / BMI160_ACCEL_SENS); // * 9.81 if no work

        // Encode data
        std::string acceldata = Message::encodeAccelerometerData(ax, ay, az);
        // Create message & publish
         
        auto message = std::make_unique<Message>("accl", acceldata);
        Broker::getInstance().publish(std::move(message));
    }
}
