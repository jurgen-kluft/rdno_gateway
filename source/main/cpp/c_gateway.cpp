#include "rdno_gateway/c_gateway.h"

#include "rdno_core/c_malloc.h"
#include "rdno_core/c_gpio.h"
#include "rdno_core/c_timer.h"
#include "rdno_core/c_serial.h"
#include "rdno_core/c_packet.h"
#include "rdno_core/c_str.h"
#include "rdno_core/c_system.h"
#include "rdno_core/c_task.h"
#include "rdno_core/c_wire.h"

namespace ncore
{
    struct state_app_t
    {
        npacket::packet_t gSensorPacket;  // Sensor packet for sending data
    };
    state_app_t  gAppState;
    state_task_t gAppTask;

}  // namespace ncore

namespace ncore
{
    namespace napp
    {

        void main_program(ntask::scheduler_t* exec, state_t* state)
        {
            if (ntask::is_first_call(exec))
            {
                // Initialization code here
            }

            // Main program code here
        }

        ntask::program_t gMainProgram(main_program);

        void presetup()
        {
            // Initialize before setup
        }

        void setup(state_t* state)
        {
            // Setup code here
        }

        void tick(state_t* state)
        {
            nserial::println("Tick");

            ntask::tick(state, &gAppTask);
        }

    }  // namespace napp
}  // namespace ncore