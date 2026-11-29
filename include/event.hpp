#ifndef EVENT_HPP
#define EVENT_HPP

#include <cstdint>
#include "RtypesCore.h"

struct Event
{
    // --- Raw detector data ---
    uint16_t det;
    uint16_t  adc;
    ULong64_t time;

    uint32_t extra;
    bool     pileup;

    bool     acs;
    bool     vibration;

    int      acs_Nplates;
    
    int      acs_det[8];
    double   acs_dt[8];


};



#endif
