#pragma once

#include "f_core/device/c_rtc.h"

#include <f_core/messaging/c_message_port.h>
#include <f_core/os/c_runnable_tenant.h>
#include <f_core/utils/c_observer.h>
#include <f_core/utils/c_soft_timer.h>
#include <n_autocoder_types.h>
#include <zephyr/sys/atomic.h>

class CSensingTenant : public CRunnableTenant, public CObserver {
  public:
    explicit CSensingTenant(const char *name, CMessagePort<NTypes::SensorData> &dataToBroadcast,
                            CMessagePort<NTypes::TimestampedSensorData> &dataToLog,
                            CMessagePort<NTypes::LoRaBroadcastSensorData> &dataToDownlink)
        : CRunnableTenant(name), dataToBroadcast(dataToBroadcast), dataToLog(dataToLog),
          dataToDownlink(dataToDownlink) {}

    ~CSensingTenant() override = default;

    void Startup() override;

    void PostStartup() override;

    void Run() override;

    void Notify(void *ctx) override;

  private:
    enum LoggingRequest : atomic_val_t { NONE = 0, START_FLIGHT_LOGGING, STOP_LOGGING };

    CMessagePort<NTypes::SensorData> &dataToBroadcast;
    CMessagePort<NTypes::TimestampedSensorData> &dataToLog;
    CMessagePort<NTypes::LoRaBroadcastSensorData> &dataToDownlink;
    CSoftTimer timer{nullptr, nullptr};
    atomic_t loggingRequest = ATOMIC_INIT(NONE);
    CRtc rtc{*DEVICE_DT_GET(DT_ALIAS(rtc))};

    void sendDownlinkData(const NTypes::SensorData &data);

    void applyLoggingRequest();
};
