#include "c_downlink_scheduler_tenant.h"

#include <n_autocoder_network_defs.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(CDownlinkSchedulerTenant);

CDownlinkSchedulerTenant::CDownlinkSchedulerTenant(
    CMessagePort<LaunchLoraFrame>& loraDownlinkMessagePort,
    const CHashMap<uint16_t, CMessagePort<LaunchLoraFrame>*>& telemetryMessagePortMap,
    CHashMap<uint16_t, k_timeout_t>& telemetryDownlinkTimes)
    : CRunnableTenant("Downlink Scheduler"), loraDownlinkMessagePort(loraDownlinkMessagePort),
      telemetryMessagePortMap(telemetryMessagePortMap) {

    // Fun C++ fuckery
    for (const auto& [port, timeout] : telemetryDownlinkTimes) {
        telemetryDownlinkTimers.Emplace(port, std::make_unique<CSoftTimer>());
        telemetryDownlinkTimers.GetPtr(port)->get()->StartTimer(timeout);
    }

    gnssDownlinkAvailable =
        telemetryMessagePortMap.Get(NNetworkDefs::RADIO_MODULE_GNSS_DATA_PORT).has_value() && ([](auto* p) {
            return p && p->get();
        }(telemetryDownlinkTimers.GetPtr(NNetworkDefs::RADIO_MODULE_GNSS_DATA_PORT)));
}

void CDownlinkSchedulerTenant::SendFrame(LaunchLoraFrame& frame) {
    // Piggyback the flight phase onto GNSS frames. Reflects the radio's belief
    // of the phase, not independent confirmation of physical events.
    if (frame.Port == NNetworkDefs::RADIO_MODULE_GNSS_DATA_PORT && frame.Size < sizeof(frame.Payload)) {
        frame.Payload[frame.Size++] = static_cast<uint8_t>(state);
    }

    if (loraDownlinkMessagePort.Send(frame, K_NO_WAIT) < 0) {
        LOG_ERR("Failed to send telemetry frame on port %d", frame.Port);
    }
}

void CDownlinkSchedulerTenant::SendLatest(CMessagePort<LaunchLoraFrame>& port) {
    LaunchLoraFrame frame{};
    if (port.Receive(frame, K_NO_WAIT) < 0 || frame.Size == 0) {
        return;
    }

    SendFrame(frame);
}

void CDownlinkSchedulerTenant::HandleFrame(const ReceivedLaunchLoraFrame& rxFrame) {
    const LaunchLoraFrame& frame = rxFrame.Frame;
    if (this->state == State::PAD || this->state == State::LANDED) {
        for (size_t i = 0; i + 1 < frame.Size; i += 2) {
            uint16_t upper = frame.Payload[i] << 8;
            uint16_t lower = frame.Payload[i + 1];
            uint16_t port = upper | lower;

            auto portMsgPortOpt = telemetryMessagePortMap.Get(port);
            if (!portMsgPortOpt.has_value()) {
                continue;
            }

            SendLatest(*portMsgPortOpt.value());
        }
    }
}

void CDownlinkSchedulerTenant::Run() {
    SetBoostDetected(NStateMachineGlobals::boostDetected);
    SetLandingDetected(NStateMachineGlobals::landingDetected);
    this->Clock();
}

void CDownlinkSchedulerTenant::PadRun() {
    // HandleFrame handles this :)
    // Unless we want something like heartbeats or something
}

void CDownlinkSchedulerTenant::FlightRun() {
    for (auto const& [port, timer] : telemetryDownlinkTimers) {
        if (timer->IsExpired()) {
            auto portMsgPortOpt = telemetryMessagePortMap.Get(port);
            if (!portMsgPortOpt.has_value()) {
                continue;
            }

            SendLatest(*portMsgPortOpt.value());
        }
    }
}

void CDownlinkSchedulerTenant::LandedRun() {
    if (!gnssDownlinkAvailable) {
        return;
    }

    auto gnssMessagePort = telemetryMessagePortMap.Get(NNetworkDefs::RADIO_MODULE_GNSS_DATA_PORT).value();
    auto gnssTimer = telemetryDownlinkTimers.GetPtr(NNetworkDefs::RADIO_MODULE_GNSS_DATA_PORT)->get();

    if (gnssTimer->IsExpired()) {
        SendLatest(*gnssMessagePort);
    }
}

void CDownlinkSchedulerTenant::GroundRun() { return; }
