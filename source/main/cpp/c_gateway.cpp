#include "rgateway/c_gateway.h"

#include "rcore/c_malloc.h"
#include "rcore/c_gpio.h"
#include "rcore/c_timer.h"
#include "rcore/c_serial.h"
#include "rcore/c_packet.h"
#include "rcore/c_str.h"
#include "rcore/c_system.h"
#include "rcore/c_wire.h"

#include "rwifi/c_wifi.h"
#include "rwifi/c_udp.h"
#include "rwifi/c_tcp.h"

// Fail compilation when the target is different from LILYGO_T_ETH_LITE
// or not TARGET_ESP32S3.

// #if !defined(TARGET_LILYGO_T_ETH_LITE)
//     #error "This gateway application only supports LILYGO_T_ETH_LITE"
// #endif
// #if !defined(TARGET_ESP32S3)
//     #error "This gateway application only supports ESP32-S3 boards."
// #endif

namespace ncore
{
    enum EState
    {
        TIMEOUT_BEFORE_SETUP,
        CONNECT_WIFI,
        WAIT_FOR_WIFI_CONNECTION,
        SERVER_DISCOVERY_PING_NETWORK,
        SERVER_DISCOVERY_WAIT_RESPONSE,
        DISCONNECT_WIFI,
        CONNECT_ETHERNET,
    };
    static const char* to_string(EState state)
    {
        switch (state)
        {
            case TIMEOUT_BEFORE_SETUP: return "TIMEOUT_BEFORE_SETUP";
            case CONNECT_WIFI: return "CONNECT_WIFI";
            case WAIT_FOR_WIFI_CONNECTION: return "WAIT_FOR_WIFI_CONNECTION";
            case SERVER_DISCOVERY_PING_NETWORK: return "SERVER_DISCOVERY_PING_NETWORK";
            case SERVER_DISCOVERY_WAIT_RESPONSE: return "SERVER_DISCOVERY_WAIT_RESPONSE";
            case DISCONNECT_WIFI: return "DISCONNECT_WIFI";
            case CONNECT_ESPNOW: return "CONNECT_ESPNOW";
            default: return "UNKNOWN_STATE";
        }
    }

    static const u16 udp_broadcast_port = 4210;

    struct state_app_t
    {
        npacket::packet_t* mSensorPacketBuffer;            // PSRAM memory for buffering sensor packets
        s32                mSensorPacketBufferMaxIndex;    //
        s32                mSensorPacketBufferWriteIndex;  //
        s32                mSensorPacketBufferReadIndex;   //
        npacket::packet_t  mSensorPacket;                  //
        EState             mState;                         // State of the application
        u64                mTimeoutStartTime;              // Start time of the timeout before setup (unit = milliseconds)
        u64                mTimeoutDuration;               // Duration of the timeout before setup (unit =
        u64                mServerDiscoveryPeriod;         // Broadcast every N seconds (unit = milliseconds)
        u64                mServerDiscoveryLastTime;       // Last time we send a UDP broadcast (unit = milliseconds)

        void initialize(state_t* state)
        {
            if (state->has_psram())
            {
                mSensorPacketBufferMaxIndex = 1024 * 16;
                mSensorPacketBuffer         = (npacket::packet_t*)nsystem::malloc_psram(sizeof(npacket::packet_t) * mSensorPacketBufferMaxIndex);
            }
            else
            {
                mSensorPacketBufferMaxIndex = 256;
                mSensorPacketBuffer         = (npacket::packet_t*)nsystem::malloc(sizeof(npacket::packet_t) * mSensorPacketBufferMaxIndex);
            }
            mSensorPacketBufferWriteIndex = 0;
            mSensorPacketBufferReadIndex  = 0;
            mTimeoutStartTime             = ntimer::millis();
            mTimeoutDuration              = 60 * 1000;  // 60 seconds
            mServerDiscoveryPeriod        = 5 * 1000;   // 5 seconds
            mServerDiscoveryLastTime      = 0;
        }
    };
    state_app_t gAppState;

    void transition_to(EState newState)
    {
        nserial::print("Transitioning to state: ");
        nserial::print(to_string(newState));
        nserial::print("\n");
        gAppState.mState = newState;
    }

}  // namespace ncore

namespace ncore
{
    namespace napp
    {
        void presetup(state_t* state)
        {
            // Initialize before setup
            gAppState.initialize(state);
        }

        void setup(state_t* state)
        {
            // Initialize the WiFi, TCP and UDP state
            nwifi::init_state(state, true);
            ntcp::init_state(state);
            nudp::init_state(state);

            transition_to(CONNECT_WIFI);
        }

        void tick(state_t* state)
        {
            switch (gAppState.mState)
            {
                case TIMEOUT_BEFORE_SETUP:
                    if (ntimer::millis() - gAppState.mTimeoutStartTime >= gAppState.mTimeoutDuration)
                    {
                        transition_to(CONNECT_WIFI);
                    }
                    break;

                case CONNECT_WIFI:
                    nwifi::connect(state, true);
                    transition_to(WAIT_FOR_WIFI_CONNECTION);
                    gAppState.mServerDiscoveryLastTime = ntimer::millis();
                    break;

                case WAIT_FOR_WIFI_CONNECTION:
                    if (nwifi::connected(state))
                    {
                        IPAddress_t ip = nwifi::get_IP(state);
                        nserial::printf("WiFi connected. IP Address: %d.%d.%d.%d\n", va_t(ip[0]), va_t(ip[1]), va_t(ip[2]), va_t(ip[3]));

                        if (!nudp::open_broadcast(state, udp_broadcast_port))
                        {
                            nwifi::disconnect(state);
                            nserial::print("Failed to open UDP broadcast socket.\n");
                            transition_to(TIMEOUT_BEFORE_SETUP);
                        }
                        else
                        {
                            nserial::printf("UDP broadcast socket opened on port %d\n", va_t(udp_broadcast_port));
                            transition_to(SERVER_DISCOVERY_PING_NETWORK);
                        }
                    }
                    break;

                case SERVER_DISCOVERY_PING_NETWORK:
                    {
                        // Send a UDP broadcast to discover the server
                        // const char* message = "DISCOVER_SERVER";
                        IPAddress_t  local_ip  = nwifi::get_IP(state);
                        MACAddress_t local_mac = nwifi::get_MAC(state);

                        npacket::packet_t packet;
                        packet.begin(local_mac);
                        packet.write((const u8*)"DISCOVER", 8);
                        packet.write((const u8*)&local_ip.m_address, 4);
                        packet.finalize();

                        IPAddress_t remote_ip = local_ip;
                        remote_ip[3]          = 255;  // Set to broadcast address
                        nudp::send_to(state, udp_broadcast_port, packet.Data, packet.Size, remote_ip, udp_broadcast_port);
                        gAppState.mServerDiscoveryLastTime = ntimer::millis();
                        transition_to(SERVER_DISCOVERY_WAIT_RESPONSE);
                    }
                    break;

                case SERVER_DISCOVERY_WAIT_RESPONSE:
                    // Check for UDP responses
                    {
                        byte        buffer[128];
                        IPAddress_t remote_ip;
                        u16         remote_port;
                        const s32   received = nudp::recv_from(state, udp_broadcast_port, buffer, sizeof(buffer), remote_ip, remote_port);
                        if (received > 0)
                        {
                            // Process the response
                            nserial::print("Received server response: ");
                            nserial::print((const char*)buffer);
                            nserial::print("\n");
                            // Transition to next state or perform further actions
                            transition_to(DISCONNECT_WIFI);
                        }
                        else
                        {
                            // Check if it's time to send another discovery ping
                            if (ntimer::millis() - gAppState.mServerDiscoveryLastTime >= gAppState.mServerDiscoveryPeriod)
                            {
                                transition_to(SERVER_DISCOVERY_PING_NETWORK);
                            }
                        }
                    }
                    break;

                case DISCONNECT_WIFI:
                    nwifi::disconnect(state);
                    transition_to(CONNECT_ETHERNET);
                    break;

                case CONNECT_ETHERNET:
                    // Initialize ETHERNET adapter here
                    nserial::print("Connecting to ETHERNET/LAN...\n");
                    break;
            }
        }

    }  // namespace napp
}  // namespace ncore