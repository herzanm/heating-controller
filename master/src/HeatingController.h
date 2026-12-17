//
// Created by herza on 16.12.2026.
//

#ifndef HEATING_CONTROLLER_HEATINGCONTROLLER_H
#define HEATING_CONTROLLER_HEATINGCONTROLLER_H
#include "models/SystemState.h"

class HeatingController
{
public:
    void InitializePins();
    void UpdateState(SystemState& systemState);
};


#endif //HEATING_CONTROLLER_HEATINGCONTROLLER_H
