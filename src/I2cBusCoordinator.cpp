#include "I2cBusCoordinator.h"

I2cBusCoordinator::I2cBusCoordinator(int sdaPin, int sclPin)
    : sdaPin_(sdaPin), sclPin_(sclPin) {
}

void I2cBusCoordinator::initialize() {
    Wire.begin(sdaPin_, sclPin_, I2C_FREQ);
    initialized_ = true;
}