#pragma once

#include <f_core/messaging/c_message_port.h>
#include <type_traits>
#include <zephyr/kernel.h>
#include <zephyr/sys/__assert.h>

template <typename T>
class CMsgqMessagePort : public CMessagePort<T> {
    static_assert(std::is_trivially_copyable_v<T>, "CMsgqMessagePort<T> requires T to be trivially copyable");

  public:
    /**
     * Constructor
     * @param queue Message queue to use. Borrowed so it must outlive the port
     */
    explicit CMsgqMessagePort(k_msgq& queue) { this->queue = &queue; }

    ~CMsgqMessagePort() override = default;

    CMsgqMessagePort(const CMsgqMessagePort&) = delete;
    CMsgqMessagePort& operator=(const CMsgqMessagePort&) = delete;
    CMsgqMessagePort(CMsgqMessagePort&&) = delete;
    CMsgqMessagePort& operator=(CMsgqMessagePort&&) = delete;

    /**
     * See parent docs
     */
    int Send(const T& message, const k_timeout_t timeout) override {
        return sizeMatches() ? k_msgq_put(queue, &message, timeout) : -EINVAL;
    }

    /**
     * See parent docs
     */
    int Receive(T& message, const k_timeout_t timeout) override {
        return sizeMatches() ? k_msgq_get(queue, &message, timeout) : -EINVAL;
    }

    /**
     * See parent docs
     */
    void Clear() override { k_msgq_purge(queue); }

    /**
     * See parent docs
     */
    size_t AvailableSpace() override { return k_msgq_num_free_get(queue); }

  private:
    k_msgq* queue;

    // Checked per call because the queue may be initialized after the port is constructed
    bool sizeMatches() const {
        const bool matches = queue->msg_size == sizeof(T);
        __ASSERT(matches, "Message queue size does not match the port type");
        return matches;
    }
};
