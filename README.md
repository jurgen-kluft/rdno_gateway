# rdno_gateway

This is the firmware for a Gateway device that acts as a Bridge for ESP-NOW and the LAN network. 
It can send and receive data using ESP-NOW and forwards it to a TCP server over LAN.

Requirement: An ESP32-S3 board that has a Ethernet connection, e.g. LilyGo T-ETH-Lite.

## Functional Design

### Boot Procedure

- `connect`: connect to predefined WiFi network
  - If connection fails, insert a delay of N seconds and retry
- `discovery`; start UDP broadcast to find server 
  - Every N seconds send a broadcast packet to a predefined UDP port
  - Upon receiving a response, stop the `discovery` and decode server IP and Port from the response
- `connect`; establish a TCP connection using the discovered server IP and Port
  - If connection fails, insert a delay of N seconds and return to `discovery`
- `start`; 
  - Initialize ESP-NOW and be able to receive messages from ESP nodes and forward them over
    TCP to the server
  - Whenever the server connection drops:
    - Wait N seconds
    - Try to reconnect to the server
    - If N reconnections fail, return to `discovery`
    - Buffer any incoming ESP-NOW messages (SPRAM?) until the server connection is re-established
      - Ring buffer full, overwrite oldest messages
  - When connected to the server:
    - Forward any buffered ESP-NOW messages to the server
    - Forward any incoming ESP-NOW messages to the server
    - Forward any incoming server messages to the appropriate ESP node using ESP-NOW

### Update

- Send list of known ESP nodes to the server
- For every ESP node (`Mac address`), also send their active node list `(Mac address, last-seen, RSSI)[]` .

### 2 Buttons

Two buttons, `next` and `previous`, for paging through information on the Oled display.

### Oled Display (128x128)

- Show Gateway IP address and Mac address
- Show time since boot
- Show Server connection status, IP address and Port
- Show connected ESP nodes with their `Mac address`, `last-seen` and `RSSI` information.

