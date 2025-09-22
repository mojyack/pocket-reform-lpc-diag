#!/bin/sh

set -e
if [[ $1 == -u ]]; then
    echo > /sys/bus/spi/devices/spi1.0/driver_override
    echo spi1.0 > /sys/bus/spi/drivers/spidev/unbind
    echo spi1.0 > /sys/bus/spi/drivers/reform2_lpc/bind
else
    modprobe spidev
    echo spidev > /sys/bus/spi/devices/spi1.0/driver_override
    echo spi1.0 > /sys/bus/spi/drivers/reform2_lpc/unbind
    echo spi1.0 > /sys/bus/spi/drivers/spidev/bind
fi
