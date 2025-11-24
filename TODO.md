# rdno_gateway

## TODO

- State machine of the Gateway
  - WIP

- UDP broadcast discovery
  - First step is working, we have a Golang server that can receive the UDP broadcast packets from the Gateway.
  - Next step is to add a response from the server to the Gateway with the server's IP and Port.

- Validate the connection to the TCP server. Whenever the connection terminates we need to handle that gracefully
  and change state back to discovery.
  - WIP

- Validate the workings of the ESP-NOW library
  - WIP

- Validate or a Unittest for the filling and draining of the packet buffer
  - Not started yet