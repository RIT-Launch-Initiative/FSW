#pragma once

#include <type_traits>
#include <zephyr/kernel.h>

/**
 * Overwriteable mailbox for latest value of type T.
 * A mailbox with no data published to it yet will return a zeroed value.
 * Safe with any number of readers and writers, at any priority, including ISRs.
 *
 * @param T Type of the value to be stored in the mailbox
 */
template <typename T>
class CLatestMailbox {
    static_assert(std::is_trivially_copyable_v<T>, "LatestMailbox<T> requires T to be trivially copyable");

  public:
    CLatestMailbox() = default;

    ~CLatestMailbox() = default;

    /**
     * Write a value to the mailbox
     * @param val The value to publish to the mailbox
     */
    void publish(const T& val) {
        const k_spinlock_key_t key = k_spin_lock(&lock);
        value = val;
        hasValue = true;
        k_spin_unlock(&lock, key);
    }

    /**
     * Read the latest value stored in the mailbox
     * @return The latest value stored in the mailbox
     */
    T read() const {
        T out;
        read(out);
        return out;
    }

    /**
     * Read the latest value into a reference
     * @param out[out] Where to store the latest value
     * @return true if a value has been published, false if out is just the zeroed default
     */
    bool read(T& out) const {
        const k_spinlock_key_t key = k_spin_lock(&lock);
        out = value;
        const bool published = hasValue;
        k_spin_unlock(&lock, key);
        return published;
    }

  private:
    mutable k_spinlock lock{};
    T value{};
    bool hasValue = false;
};
