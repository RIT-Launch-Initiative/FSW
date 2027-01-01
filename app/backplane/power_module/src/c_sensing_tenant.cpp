#include "c_sensing_tenant.h"

#include "c_power_module.h"

#include <f_core/device/sensor/c_shunt.h>
#include <f_core/n_alerts.h>
#include <f_core/utils/n_saturate.h>
#include <zephyr/logging/log.h>

LOG_MODULE_REGISTER(CSensingTenant);

void CSensingTenant::Startup() {
    static constexpr uint32_t minuteInMillis = 1000 * 60;
    timer.StartTimer(minuteInMillis, 0); // Log every minute on the pad
}

void CSensingTenant::PostStartup() {}

void CSensingTenant::Run() {
    NTypes::TimestampedSensorData timestampedData{
        .timestamp = 0,
        .data = {.RailBattery = {.Voltage = 0.0f, .Current = 0.0f, .Power = 0.0f},
                 .Rail3v3 = {.Voltage = 0.0f, .Current = 0.0f, .Power = 0.0f},
                 .Rail5v0 = {.Voltage = 0.0f, .Current = 0.0f, .Power = 0.0f}}};

    NTypes::SensorData& data = timestampedData.data;

#ifndef CONFIG_ARCH_POSIX
    CShunt shuntBatt(*DEVICE_DT_GET(DT_ALIAS(shunt_batt)));
    CShunt shunt3v3(*DEVICE_DT_GET(DT_ALIAS(shunt_3v3)));
    CShunt shunt5v0(*DEVICE_DT_GET(DT_ALIAS(shunt_5v0)));
    CSensorDevice* sensors[] = {&shuntBatt, &shunt3v3, &shunt5v0};
#endif

#ifndef CONFIG_ARCH_POSIX
    int i = 0;
    for (auto sensor : sensors) {
        if (!sensor->UpdateSensorValue()) {
            LOG_ERR("Failed to update sensor value for %d", i);
        }
        i++;
    }

    // Note that compilers don't accept references to packed struct fields
    uint64_t tmpTimestamp = 0;
    if (int ret = rtc.GetMillisTime(tmpTimestamp); ret < 0) {
        LOG_ERR("Failed to get time from RTC (%d)", ret);
    } else {
        timestampedData.timestamp = static_cast<uint32_t>(tmpTimestamp);
    }

    // NOTE: The below calibration values were determined based on using a load tester
    // Zephyr does not support inputting floats into the LSB microamp offset, so we must do it manually
    static constexpr float extra3VCalibrationMultiplier = 0.885f;
    data.Rail3v3.Current = shunt3v3.GetSensorValueFloat(SENSOR_CHAN_CURRENT) * extra3VCalibrationMultiplier;
    data.Rail3v3.Voltage = shunt3v3.GetSensorValueFloat(SENSOR_CHAN_VOLTAGE);
    data.Rail3v3.Power = data.Rail3v3.Current * data.Rail3v3.Voltage;

    static constexpr float extra5VCalibrationMultiplier = 0.980f;
    data.Rail5v0.Current = shunt5v0.GetSensorValueFloat(SENSOR_CHAN_CURRENT) * extra5VCalibrationMultiplier;

    data.Rail5v0.Voltage = shunt5v0.GetSensorValueFloat(SENSOR_CHAN_VOLTAGE);
    data.Rail5v0.Power = data.Rail5v0.Current * data.Rail5v0.Voltage;

    static constexpr float extraBattCalibrationMultiplier = 0.962f;
    data.RailBattery.Current = shuntBatt.GetSensorValueFloat(SENSOR_CHAN_CURRENT) * extraBattCalibrationMultiplier;
    data.RailBattery.Voltage = shuntBatt.GetSensorValueFloat(SENSOR_CHAN_VOLTAGE);
    data.RailBattery.Power = data.RailBattery.Current * data.RailBattery.Voltage;
#endif

    dataToBroadcast.Send(data, K_MSEC(5));
    sendDownlinkData(data);

    applyLoggingRequest();
    if (timer.IsExpired()) {
        dataToLog.Send(timestampedData, K_MSEC(5));
        NRtos::ResumeTask("Data Logging Task");
    }
}

void CSensingTenant::Notify(void* ctx) {
    // Runs on alert tenant thread. Record the req and let Run act. Latest alert wins
    switch (*static_cast<NAlerts::AlertType*>(ctx)) {
        case NAlerts::BOOST:
            LOG_INF("Boost detected. Logging data.");
            atomic_set(&loggingRequest, START_FLIGHT_LOGGING);
            break;

        case NAlerts::LANDED:
            LOG_INF("Landing detected. Disabling logging.");
            atomic_set(&loggingRequest, STOP_LOGGING);
            break;

        default:
            return;
    }
}

void CSensingTenant::applyLoggingRequest() {
    switch (atomic_clear(&loggingRequest)) {
        case START_FLIGHT_LOGGING:
            timer.StartTimer(500); // Log every half a second during flight
            break;

        case STOP_LOGGING:
            timer.StopTimer();
            break;

        default:
            break;
    }
}

void CSensingTenant::sendDownlinkData(const NTypes::SensorData& data) {
    NTypes::LoRaBroadcastSensorData downlinkData{
        .RailBattery = {.Voltage = NSaturate::ToInt16(CSensorDevice::ToMilliUnits(data.RailBattery.Voltage)),
                        .Current = NSaturate::ToInt16(CSensorDevice::ToMilliUnits(data.RailBattery.Current)),
                        .Power = NSaturate::ToInt16(CSensorDevice::ToMilliUnits(data.RailBattery.Power))},
        .Rail3v3 = {.Voltage = NSaturate::ToInt16(CSensorDevice::ToMilliUnits(data.Rail3v3.Voltage)),
                    .Current = NSaturate::ToInt16(CSensorDevice::ToMilliUnits(data.Rail3v3.Current)),
                    .Power = NSaturate::ToInt16(CSensorDevice::ToMilliUnits(data.Rail3v3.Power))}};

    dataToDownlink.Send(downlinkData, K_MSEC(5));
}
