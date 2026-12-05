#include <cstdint>
#include <map>
#include <string>
#include <zephyr/drivers/lora.h>
#include <zephyr/settings/settings.h>

struct RadioModuleSettings {
    uint32_t frequency;
    enum lora_signal_bandwidth bandwidth;
    enum lora_coding_rate codingRate;
    enum lora_datarate spreadingFactor;
    char callsign[7];
};

static const RadioModuleSettings defaultSettings = {
    .frequency = 906'900'000,
    .bandwidth = BW_125_KHZ,
    .codingRate = CR_4_8,
    .spreadingFactor = SF_12,
    .callsign = "KD3EAX",
};

struct SettingInfo {
    size_t size;
    void *pointer;
};

class RadioModuleSettingsManager {
  public:
    explicit RadioModuleSettingsManager();

  private:
    static inline bool loaded = false;

    static inline RadioModuleSettings settings = defaultSettings;

    static inline std::map<std::string, SettingInfo> info = {
        {"frequency", {sizeof(settings.frequency), &settings.frequency}},
        {"bandwidth", {sizeof(settings.bandwidth), &settings.bandwidth}},
        {"codingRate", {sizeof(settings.codingRate), &settings.codingRate}},
        {"spreadingFactor", {sizeof(settings.spreadingFactor), &settings.spreadingFactor}},
        {"callsign", {sizeof(settings.callsign), &settings.callsign}},
    };

    static void init_settings();

    static int settings_get(const char *name, char *val_buffer, int val_len_max);
    static int settings_set(const char *name, size_t len, settings_read_cb read_cb, void *cb_arg);
    static int settings_commit();
    static int settings_export(int (*storage_func)(const char *name, const void *value, size_t val_len));

    static inline struct settings_handler settings_config = {
        .name = "radiomod_settings",
        .cprio = 0,
        .h_get = settings_get,
        .h_set = settings_set,
        .h_commit = settings_commit,
        .h_export = settings_export,
    };
};
