#include <f_core/radio/application/c_udp_listener_tenant.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(CUdpListenerTenant);

void CUdpListenerTenant::Startup() { LOG_INF("Listening on port %d", listenPort); }

void CUdpListenerTenant::PostStartup() { udp.SetRxTimeout(10); }

void CUdpListenerTenant::Run() {
    LaunchLoraFrame radioBroadcastData{0};

    // Note len argument is the size of the data buffer, not how much data to receive!
    // rcvResult will contain the actual amount of data received or -1 on error
    const int rcvResult = udp.ReceiveAsynchronous(&radioBroadcastData.Payload, sizeof(radioBroadcastData.Payload));
    if (rcvResult <= 0) {
        return;
    }

    radioBroadcastData.Port = listenPort;
    radioBroadcastData.Size = static_cast<uint8_t>(rcvResult);

    LOG_DBG("Forwarding data received on port %d to LoRa transmit queue", listenPort);
    if (loraTransmitPort.Send(radioBroadcastData) == -ENOMSG) {
        LOG_WRN("LoRa transmit queue full, dropping the oldest frame");
        LaunchLoraFrame oldest{};
        loraTransmitPort.Receive(oldest);

        if (int ret = loraTransmitPort.Send(radioBroadcastData); ret < 0) {
            LOG_ERR("Failed to queue frame from port %d (%d)", listenPort, ret);
        }
    }
}
