#pragma once

#include "f_core/radio/c_lora_link.h"

#include <f_core/messaging/c_message_port.h>
#include <f_core/net/network/c_ipv4.h>
#include <f_core/net/transport/c_udp_socket.h>
#include <f_core/os/c_runnable_tenant.h>

/**
 * Forwards UDP datagrams received on a port into a LoRa transmit message port.
 * If the message port is full, the oldest frame is dropped to make room
 */
class CUdpListenerTenant : public CRunnableTenant {
  public:
    explicit CUdpListenerTenant(const char* name, const char* ipStr, const uint16_t listenPort,
                                CMessagePort<LaunchLoraFrame>* loraTransmitPort)
        : CRunnableTenant(name), ip(CIPv4{ipStr}), udp(CUdpSocket{ip, listenPort, listenPort}),
          loraTransmitPort(*loraTransmitPort), listenPort(listenPort) {}

    ~CUdpListenerTenant() override = default;

    void Startup() override;

    void PostStartup() override;

    void Run() override;

  private:
    CIPv4 ip;
    CUdpSocket udp;
    CMessagePort<LaunchLoraFrame>& loraTransmitPort;
    const uint16_t listenPort;
};
