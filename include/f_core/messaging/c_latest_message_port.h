#pragma once

#include "f_core/messaging/c_message_port.h"
#include "f_core/os/c_latest_mailbox.h"

#include <zephyr/kernel.h>

/**
 * Message port holding only the newest message
 * Never drain this port with a loop that waits for Receive to fail
 */
template <typename T>
class CLatestMessagePort : public CMessagePort<T> {
  public:
    CLatestMessagePort() = default;

    /**
     * Destructor
     */
    ~CLatestMessagePort() override = default;

    /**
     * See parent docs
     */
    int Send(const T& message, const k_timeout_t timeout) override {
        mailbox.publish(message);
        return 0;
    }

    /**
     * See parent docs
     */
    int Receive(T& message, const k_timeout_t timeout) override { return mailbox.read(message) ? 0 : -ENOMSG; }

    /**
     * See parent docs
     */
    void Clear() override {
        // noop
    }

    /**
     * See parent docs
     */
    size_t AvailableSpace() override { return 1; }

  private:
    CLatestMailbox<T> mailbox;
};
