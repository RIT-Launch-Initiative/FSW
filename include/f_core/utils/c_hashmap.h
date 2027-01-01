#pragma once

#include <array>
#include <initializer_list>
#include <optional>
#include <utility>
#include <zephyr/sys/printk.h>

/**
 * Fixed capacity map that never allocates. Lookups are a linear search, which suits the handful of keys we store.
 * Not thread safe. Remove() may move entries, so don't hold a pointer from GetPtr() across it
 *
 * @tparam KeyType Type for the key
 * @tparam ValueType Type for the value
 * @tparam Capacity Most entries the map can hold
 */
template <typename KeyType, typename ValueType, std::size_t Capacity = 8>
class CHashMap {
  public:
    using Entry = std::pair<KeyType, ValueType>;

    CHashMap() = default;

    CHashMap(std::initializer_list<std::pair<const KeyType, ValueType>> initList) {
        for (const auto& pair : initList) {
            Insert(pair.first, pair.second);
        }
    }

    /**
     * @return false if the key already exists or the map is full
     */
    bool Insert(const KeyType& key, const ValueType& value) { return Emplace(key, ValueType(value)); }

    bool Set(const KeyType& key, const ValueType& value) {
        ValueType* existing = GetPtr(key);
        if (existing == nullptr) {
            return false;
        }

        *existing = value;
        return true;
    }

    /**
     * @return false if the key already exists or the map is full
     */
    bool Emplace(const KeyType& key, ValueType&& value) {
        if (Contains(key)) {
            return false;
        }

        if (size == Capacity) {
            printk("CHashMap is full\n"); // LOG doesn't work well in templates
            return false;
        }

        entries[size++] = Entry(key, std::move(value));
        return true;
    }

    bool Remove(const KeyType& key) {
        const std::size_t index = indexOf(key);
        if (index == size) {
            return false;
        }

        // Fill the hole with the last entry
        --size;
        if (index != size) {
            entries[index] = std::move(entries[size]);
        }
        entries[size] = Entry{};
        return true;
    }

    std::optional<ValueType> Get(const KeyType& key) const {
        const std::size_t index = indexOf(key);
        if (index == size) {
            return std::nullopt;
        }

        return entries[index].second;
    }

    ValueType* GetPtr(const KeyType& key) {
        const std::size_t index = indexOf(key);
        return index == size ? nullptr : &entries[index].second;
    }

    bool Contains(const KeyType& key) const { return indexOf(key) != size; }

    [[nodiscard]] std::size_t Size() const { return size; }

    Entry* begin() { return entries.data(); }

    Entry* end() { return entries.data() + size; }

    // Please don't add a [] operator. It can be unintentionally abused
    // Can unintentionally assign new keys to the map, and handling a failing contains check
    // gets tricky when you can't return optional. Learn from my mistakes :)
    // - Aaron

  private:
    std::array<Entry, Capacity> entries{};
    std::size_t size = 0;

    // Returns size when the key isn't present
    std::size_t indexOf(const KeyType& key) const {
        std::size_t index = 0;
        while (index < size && !(entries[index].first == key)) {
            ++index;
        }
        return index;
    }
};
