#include "./nextion.hpp"

#include "../../validation/validate.hpp"
#include "../../config/config.hpp"
#include "../../languages/languages.hpp"
#include "../../sensors/sensors.hpp"

/**
 * Display pressure
 */
void Nextion::_showPres() {
    if(_prevPresOut != _presOut or _forced) {
        int presInt = round(_presOut);
        String buf = (config.units_pres() == HPA ? validate.presHPA(_presOut) : validate.presMM(_presOut)) 
            ? String(presInt) 
            : "--";
        buf += config.units_pres() == HPA ? lang.hpa() : lang.mm();
        _nextion.writeStr("Main.presOutside.txt", buf);
        _nextion.writeNum("Main.presOutside.font", presInt < 1000 ? 2 : 1);
        _prevPresOut = _presOut;
    }
}