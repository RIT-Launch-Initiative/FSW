#include "c_gnss_tenant.h"

#include "c_radio_module.h"

#include <f_core/os/c_latest_mailbox.h>
#include <f_core/utils/n_gnss_utils.h>
#include <zephyr/drivers/gnss.h>
#include <zephyr/drivers/rtc.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/atomic.h>

LOG_MODULE_REGISTER(CGnssTenant);

static CLatestMailbox<NTypes::GnssData> latestFix;
static atomic_t gnssUpdated = ATOMIC_INIT(0);

static void gnssCallback(const device *, const gnss_data *data) {
    static const device *rtc = DEVICE_DT_GET(DT_ALIAS(rtc));
    NTypes::GnssData gnssData{0};
    gnssData.Coordinates.Latitude = NGnssUtils::NanodegreesToDegreesFloat(data->nav_data.latitude);
    gnssData.Coordinates.Longitude = NGnssUtils::NanodegreesToDegreesFloat(data->nav_data.longitude);
    gnssData.Coordinates.Altitude = NGnssUtils::MillimetersToMetersFloat(data->nav_data.altitude);

    gnssData.Info.FixQuality = data->info.fix_quality;
    gnssData.Info.FixStatus = data->info.fix_status;
    gnssData.Info.HorizontalDilution = data->info.hdop;
    gnssData.Info.SatelliteCount = data->info.satellites_cnt;

    gnssData.Time.Hour = data->utc.hour;
    gnssData.Time.Minute = data->utc.minute;
    gnssData.Time.Millisecond = data->utc.millisecond;
    gnssData.Time.DayOfMonth = data->utc.month_day;
    gnssData.Time.Month = data->utc.month;
    gnssData.Time.YearOfCentury = data->utc.century_year;

    latestFix.publish(gnssData);
    atomic_set(&gnssUpdated, 1);

    LOG_DBG("Latitude: %f, Longitude: %f, Altitude: %f", static_cast<double>(gnssData.Coordinates.Latitude),
            static_cast<double>(gnssData.Coordinates.Longitude), static_cast<double>(gnssData.Coordinates.Altitude));

    // Set the rtc time
    rtc_time lastUpdated = {
        .tm_sec = data->utc.millisecond / 1000,
        .tm_min = data->utc.minute,
        .tm_hour = data->utc.hour,
        .tm_mday = data->utc.month_day,
        .tm_mon = data->utc.month,
        .tm_year = data->utc.century_year - 1900,
        .tm_wday = -1,
        .tm_yday = -1,
        .tm_isdst = -1,
        .tm_nsec = (data->utc.millisecond % 1000) * 1000000,
    };

    CSntpServerTenant::SetLastUpdatedTime(lastUpdated);
    rtc_set_time(rtc, &lastUpdated);
}

GNSS_DATA_CALLBACK_DEFINE(DEVICE_DT_GET(DT_ALIAS(gnss)), gnssCallback);

void CGnssTenant::Startup() { transmitTimer.StartTimer(5000); }

void CGnssTenant::PostStartup() { sendGnssToLora(); }

void CGnssTenant::Run() {
    if (atomic_clear(&gnssUpdated)) {
        const NTypes::GnssData fix = latestFix.read();
        dataLoggingPort.Send(fix);

        if (transmitTimer.IsExpired()) {
            sendGnssToLora();
        }
    }
}

void CGnssTenant::sendGnssToLora() const {
    const NTypes::GnssData gnssData = latestFix.read();
    LaunchLoraFrame broadcastData{0};
    NTypes::GnssBroadcastPacket broadcastPacket{.Coordinates = gnssData.Coordinates,
                                                .SatelliteCount = gnssData.Info.SatelliteCount,
                                                .FixStatus = gnssData.Info.FixStatus,
                                                .FixQuality = gnssData.Info.FixQuality};

    broadcastData.Port = NNetworkDefs::RADIO_MODULE_GNSS_DATA_PORT;
    broadcastData.Size = sizeof(NTypes::GnssBroadcastPacket);
    memcpy(broadcastData.Payload, &broadcastPacket, sizeof(NTypes::GnssBroadcastPacket));

    loraTransmitPort.Send(broadcastData);
}
