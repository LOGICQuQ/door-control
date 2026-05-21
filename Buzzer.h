#pragma once
#include "mbed.h"

/**
 * Active-low buzzer driver.
 * - low = ON
 * - high = OFF
 */
class Buzzer {
public:
    explicit Buzzer(PinName pin, bool active_low = true)
        : _out(pin, active_low ? 1 : 0), _active_low(active_low)
    {}

    void off() { _out = _active_low ? 1 : 0; }
    void on()  { _out = _active_low ? 0 : 1; }

    void buzz_for(chrono::milliseconds duration)
    {
        on();
        ThisThread::sleep_for(duration);
        off();
    }

    void short_buzz() { buzz_for(120ms); }
    void long_buzz()  { buzz_for(600ms); }

private:
    DigitalOut _out;
    bool _active_low;
};