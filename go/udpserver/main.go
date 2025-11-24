package main

import (
	"log"
	"net"
)

func main() {
	addr := net.UDPAddr{
		Port: 4210,
		IP:   net.IPv4zero, // Listen on all interfaces
	}

	conn, err := net.ListenUDP("udp", &addr)
	if err != nil {
		log.Fatalf("Failed to start UDP server: %v", err)
	}
	defer conn.Close()

	log.Printf("UDP server listening on port %d", addr.Port)

	buf := make([]byte, 1024)

	for {
		n, remoteAddr, err := conn.ReadFromUDP(buf)
		if err != nil {
			log.Printf("Error reading packet: %v", err)
			continue
		}

		if n < 2 {
			log.Printf("Invalid packet from %v: too short", remoteAddr)
			continue
		}

		halfLen := buf[0]
		version := buf[1]
		expectedLen := int(halfLen) * 2

		if n != expectedLen {
			log.Printf("Invalid packet length from %v: got %d, expected %d", remoteAddr, n, expectedLen)
			continue
		}

		if version != 1 {
			log.Printf("Unsupported version from %v: %d", remoteAddr, version)
			continue
		}

		if n < 2+6+8+4 {
			log.Printf("Invalid packet from %v: missing required fields", remoteAddr)
			continue
		}

		// Parse fields
		mac := buf[2:8]

		body := 8

		discoverLen := int(buf[body])
		body += 1
		discover := string(buf[body : body+discoverLen])
		body += discoverLen

		ipBytesLen := int(buf[body])
		body += 1
		ipBytes := buf[body : body+ipBytesLen]
		ip := net.IP(ipBytes)
		body += ipBytesLen

		if discover != "DISCOVER" {
			log.Printf("Invalid DISCOVER string from %v: %s", remoteAddr, discover)
			continue
		}

		log.Printf("Valid packet from %v:", remoteAddr)
		log.Printf("  halfLen=%d, version=%d", halfLen, version)
		log.Printf("  MAC=%02x:%02x:%02x:%02x:%02x:%02x", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5])
		log.Printf("  DISCOVER=%s", discover)
		log.Printf("  Sender IP=%s", ip)
	}
}
