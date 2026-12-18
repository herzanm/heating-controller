#ifndef HEATING_CONTROLLER_LED_H
#define HEATING_CONTROLLER_LED_H

#include <cstdint>

class LED
{
public:
    explicit LED(uint8_t pin);

    void Initialize();
    void TurnOn();
    void TurnOff();
    void SetState(bool state);
    bool IsOn() const;

private:
    uint8_t pin;
    bool isOn;
};


#endif //HEATING_CONTROLLER_LED_H
