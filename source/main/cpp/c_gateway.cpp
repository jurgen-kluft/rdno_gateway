#include "rdno_gateway/c_gateway.h"

#include "rdno_core/c_malloc.h"
#include "rdno_core/c_gpio.h"
#include "rdno_core/c_timer.h"
#include "rdno_core/c_serial.h"
#include "rdno_core/c_packet.h"
#include "rdno_core/c_str.h"
#include "rdno_core/c_system.h"
#include "rdno_core/c_wire.h"

#include "rdno_wifi/c_wifi.h"
#include "rdno_wifi/c_udp.h"
#include "rdno_wifi/c_tcp.h"

// Fail compilation when the target is different from LILYGO_T_ETH_LITE
// and not TARGET_ESP32S3.
#if !defined(TARGET_LILYGO_T_ETH_LITE)
//    #error "This gateway application only supports LILYGO_T_ETH_LITE"
#endif
#if !defined(TARGET_ESP32S3)
    #error "This gateway application only supports ESP32-S3 boards."
#endif

namespace ncore
{
    enum EState
    {
        CONNECT_WIFI,
        WAIT_FOR_WIFI_CONNECTION,
        SERVER_DISCOVERY_PING_NETWORK,
        SERVER_DISCOVERY_WAIT_RESPONSE,
        DISCONNECT_WIFI,
        CONNECT_ESPNOW,
    };

    struct state_app_t
    {
        npacket::packet_t* mSensorPacketBuffer;            // PSRAM memory for buffering sensor packets
        s32                mSensorPacketBufferMaxIndex;    //
        s32                mSensorPacketBufferWriteIndex;  //
        s32                mSensorPacketBufferReadIndex;   //
        npacket::packet_t  mSensorPacket;                  //
        EState             mState;                         // State of the application
        u64                mServerDiscoveryPeriod;         // Broadcast every N seconds (unit = milliseconds)
        u64                mServerDiscoveryLastTime;       // Last time we send a UDP broadcast (unit = milliseconds)

        void initialize()
        {
            mSensorPacketBufferMaxIndex   = 1024 * 16;
            mSensorPacketBuffer           = (npacket::packet_t*)nsystem::malloc_psram(sizeof(npacket::packet_t) * mSensorPacketBufferMaxIndex);
            mSensorPacketBufferWriteIndex = 0;
            mSensorPacketBufferReadIndex  = 0;
            mState                        = CONNECT_WIFI;
            mServerDiscoveryPeriod        = 5000;  // 5 seconds
            mServerDiscoveryLastTime      = 0;
        }
    };
    state_app_t gAppState;

}  // namespace ncore

namespace ncore
{
    namespace napp
    {
        void presetup()
        {
            // Initialize before setup
            gAppState.initialize();
        }

        void setup(state_t* state)
        {
            // Initialize the WiFi state
            nwifi::init_state(state, true);
        }

        void tick(state_t* state)
        {
            switch (gAppState.mState)
            {
                case CONNECT_WIFI:
                    nwifi::connect(state, true);
                    gAppState.mState                   = WAIT_FOR_WIFI_CONNECTION;
                    gAppState.mServerDiscoveryLastTime = ntimer::millis();
                    break;
                case WAIT_FOR_WIFI_CONNECTION:
                    if (nwifi::connected(state))
                    {
                        nserial::print("WiFi connected. IP Address: ");
                        IPAddress_t ip;
                        nwifi::get_IP(state, ip);
                        nserial::print(ip);
                        nserial::print("\n");
                        gAppState.mState = SERVER_DISCOVERY_PING_NETWORK;
                    }
                    break;
                case SERVER_DISCOVERY_PING_NETWORK:

                    // Send a UDP broadcast to discover the server
                    // const char* message = "DISCOVER_SERVER";
                    // nudp::send_to(state, 4210, (const byte*)message, nstr::length(message) + 1);

                    gAppState.mServerDiscoveryLastTime = ntimer::millis();
                    gAppState.mState                   = SERVER_DISCOVERY_WAIT_RESPONSE;
                    break;
                case SERVER_DISCOVERY_WAIT_RESPONSE:
                    // Check for UDP responses
                    {
                        byte        buffer[128];
                        IPAddress_t remote_ip;
                        u16         remote_port;
                        const s32   received = nudp::recv_from(state, 4210, buffer, sizeof(buffer), remote_ip, remote_port);
                        if (received > 0)
                        {
                            // Process the response
                            nserial::print("Received server response: ");
                            nserial::print((const char*)buffer);
                            nserial::print("\n");
                            // Transition to next state or perform further actions
                            gAppState.mState = DISCONNECT_WIFI;
                        }
                    }
                    // Check if it's time to send another discovery ping
                    if (ntimer::millis() - gAppState.mServerDiscoveryLastTime >= gAppState.mServerDiscoveryPeriod)
                    {
                        gAppState.mState = SERVER_DISCOVERY_PING_NETWORK;
                    }
                    break;
                case DISCONNECT_WIFI:
                    nwifi::disconnect(state);
                    gAppState.mState = CONNECT_ESPNOW;
                    break;
                case CONNECT_ESPNOW:
                    // Initialize ESPNOW
                    break;
            }
        }

    }  // namespace napp
}  // namespace ncore