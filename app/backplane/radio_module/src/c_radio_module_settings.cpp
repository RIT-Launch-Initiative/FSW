#include "c_radio_module_settings.h"
#include <zephyr/settings/settings.h>

#include <f_core/os/tenants/c_datalogger_tenant.h>

#include <map>
#include <string>

LOG_MODULE_REGISTER(Settings);

RadioModuleSettingsManager::RadioModuleSettingsManager() {
    if (!loaded) {
        init_settings();
    }
}

void RadioModuleSettingsManager::init_settings() {
    settings = defaultSettings;

    int rc1 = settings_subsys_init();
    int rc2 = settings_register(&settings_config);

    int rc3 = settings_load_subtree(settings_config.name);

    if (rc1 || rc2 || rc3) {
        LOG_ERR("could not initialize settings, rc1: %d, rc2: %d, rc3: %d", rc1, rc2, rc3);
    }

    settings_save_subtree(settings_config.name);

    loaded = true;
}

// Get settings value by name into buffer
int RadioModuleSettingsManager::settings_get(const char *name, char *val_buffer, int val_len_max) {
    auto settingInfoIt = info.find(name);
    if (settingInfoIt == info.end()) {
        return -ENOENT;
    }

    SettingInfo settingInfo = settingInfoIt->second;

    if (static_cast<size_t>(val_len_max) != settingInfo.size) {
        return -EINVAL;
    }

    memcpy(val_buffer, settingInfo.pointer, settingInfo.size);
    return settingInfo.size;
}

int RadioModuleSettingsManager::settings_set(const char *name, size_t len, settings_read_cb read_cb, void *cb_arg) {
    int rc;

    auto settingsInfoIt = info.find(name);
    if (settingsInfoIt == info.end()) {
        return -ENOENT;
    }

    SettingInfo settingInfo = settingsInfoIt->second;

    if (len != settingInfo.size) {
        return -EINVAL;
    }

    rc = read_cb(cb_arg, settingInfo.pointer, settingInfo.size);

    if (rc >= 0) {
        return 0;
    }

    return rc;
}

int RadioModuleSettingsManager::settings_commit() {
    LOG_INF("Settings loaded");
    return 0;
}

int RadioModuleSettingsManager::settings_export(int (*storage_func)(const char *, const void *, size_t)) {
    size_t size = 0;
    for (auto it = info.begin(); it != info.end(); ++it) {

        std::string key = std::string(settings_config.name) + "/" + it->first;

        size_t rc = storage_func(key.c_str(), it->second.pointer, it->second.size);
        if (rc < 0) {
            return rc;
        }
        size += rc;
    }

    return size;
}
