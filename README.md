# Linux Kernel Drivers

A collection of custom Linux kernel drivers developed and tested on **Raspberry Pi 3B+**. This repository covers fundamental kernel driver concepts including GPIO control, SPI communication, character devices, and LED management — built from scratch using the Linux kernel module framework.

---

## Repository Structure

```
linux-kernel-driver/
├── char_driver/          # Character device driver
├── gpio_driver/          # GPIO input/output driver
├── hello_kernel/         # Hello World kernel module (getting started)
├── led_button_driver/    # LED controlled by button press
├── led_driver/           # Basic LED driver
└── spi_bme280/           # SPI driver for BME280 sensor
```

---

## Hardware

| Component | Details |
|---|---|
| Platform | Raspberry Pi 3B+ |
| OS | Raspberry Pi OS (Linux kernel 6.x) |
| SPI Sensor | BME280 (Temperature, Humidity, Pressure) |
| GPIO | On-board 40-pin GPIO header |

---

## Modules Overview

### `hello_kernel` — Hello World Module
The starting point. A minimal kernel module that prints to the kernel log on load and unload. Demonstrates `module_init()`, `module_exit()`, and `printk()`.

### `char_driver` — Character Device Driver
Implements a custom character device (`/dev/mychardev`). Supports `open`, `read`, `write`, and `release` file operations. Demonstrates device registration using `alloc_chrdev_region()` and `cdev_add()`.

### `gpio_driver` — GPIO Driver
Controls GPIO pins directly from a kernel module. Configures pins as input or output using `gpio_request()`, `gpio_direction_output()`, and `gpio_get_value()`.

### `led_driver` — LED Driver
Drives an LED connected to a GPIO pin from kernel space. Toggles the LED state through a kernel module interface.

### `led_button_driver` — LED + Button Driver
Combines GPIO input (button) with GPIO output (LED). Uses interrupts (`request_irq()`) to toggle the LED on every button press without polling.

### `spi_bme280` — SPI Driver for BME280 Sensor
A kernel-space SPI driver for the Bosch BME280 environmental sensor. Reads temperature, humidity, and pressure over the Raspberry Pi SPI bus using the kernel SPI framework (`spi_read()`, `spi_write()`, `spi_transfer`).

---

## Getting Started

### Prerequisites

```bash
# Install kernel headers (match your running kernel)
sudo apt update
sudo apt install raspberrypi-kernel-headers build-essential
```

Verify your kernel version:
```bash
uname -r
```

### Build a Module

Navigate to any driver directory and run:

```bash
cd gpio_driver/
make
```

### Load a Module

```bash
sudo insmod gpio_driver.ko
```

Check kernel log output:
```bash
dmesg | tail -20
```

### Unload a Module

```bash
sudo rmmod gpio_driver
```

### Check Loaded Modules

```bash
lsmod | grep gpio_driver
```

---

## SPI BME280 Driver — Setup

### Wiring (Raspberry Pi 3B+ → BME280)

| BME280 Pin | Raspberry Pi Pin | GPIO |
|---|---|---|
| VCC | Pin 1 (3.3V) | — |
| GND | Pin 6 (GND) | — |
| SCK | Pin 23 | GPIO11 (SPI0 CLK) |
| MISO | Pin 21 | GPIO9 (SPI0 MISO) |
| MOSI | Pin 19 | GPIO10 (SPI0 MOSI) |
| CS | Pin 24 | GPIO8 (SPI0 CE0) |

### Enable SPI on Raspberry Pi

```bash
sudo raspi-config
# Interface Options → SPI → Enable
sudo reboot
```

Verify SPI is enabled:
```bash
ls /dev/spi*
# Expected: /dev/spidev0.0
```

### Build and Load the SPI Driver

```bash
cd spi_bme280/
make
sudo insmod spi_bme280.ko
dmesg | tail -20
```

---

## Makefile Template

Each driver directory contains a standard Makefile:

```makefile
obj-m += driver_name.o

all:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) modules

clean:
	make -C /lib/modules/$(shell uname -r)/build M=$(PWD) clean
```

---

## Concepts Covered

- Linux kernel module lifecycle (`init` / `exit`)
- `printk()` and kernel log levels (`KERN_INFO`, `KERN_ERR`)
- Character device registration and file operations
- GPIO request, direction config, and value read/write
- Interrupt handling with `request_irq()` and `free_irq()`
- SPI bus communication using `spi_sync()` and `spi_transfer`
- Device Tree overlay basics for Raspberry Pi

---
