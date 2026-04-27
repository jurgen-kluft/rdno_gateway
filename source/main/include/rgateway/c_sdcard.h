#ifndef __ARDUINO_GATEWAY_SDCARD_H__
#define __ARDUINO_GATEWAY_SDCARD_H__
#include "rcore/c_target.h"
#ifdef USE_PRAGMA_ONCE
#    pragma once
#endif

namespace ncore
{
    namespace nsd
    {
        bool mount();
        u64  size();

       
    }  // namespace nsd
}  // namespace ncore

#endif // __ARDUINO_GATEWAY_SDCARD_H__