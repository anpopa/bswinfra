/*-
 * SPDX-License-Identifier: MIT
 *-
 * @date      2021-2025
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     BSWInfra KQTypes Declarations
 * @details   Common data types for KQueue based classes
 *-
 */

#pragma once

#include <cerrno>
#include <cstdint>
#include <mutex>
#include <sys/event.h>
#include <sys/types.h>

namespace bswi::event
{

// The registration of an event source in the kqueue of an event loop. The event loop and the event
// source can use it from different threads.
class KEventDescriptor
{
public:
  // Without EV_CLEAR in flags the event is level triggered. With enable false the event is
  // registered only after arm is called
  void setup(uintptr_t ident, int filter, unsigned flags, unsigned fflags, bool enable)
  {
    std::scoped_lock lk(m_mutex);
    EV_SET(&m_event, ident, filter, flags, fflags, 0, nullptr);
    m_enabled = enable;
  }

  // The ident and filter pair is unique in a kqueue
  [[nodiscard]] auto ident() const -> uintptr_t { return m_event.ident; }
  [[nodiscard]] auto filter() const -> int { return m_event.filter; }

  // Called by event loop to register the event in its kqueue
  auto attach(int kq) -> int
  {
    std::scoped_lock lk(m_mutex);

    // A trigger requested before we have a kqueue is delivered now
    if (m_enabled && (apply(kq, EV_ADD, m_triggered ? NOTE_TRIGGER : 0U) == -1)) {
      return -1;
    }
    m_kq = kq;
    m_detached = false;

    return 0;
  }

  // Called by event loop to remove the event from its kqueue
  auto detach() -> int
  {
    std::scoped_lock lk(m_mutex);
    const auto status = unregister();
    m_kq = -1;
    m_detached = true;
    return status;
  }

  // Register the event again with new parameters. If we are not attached the event loop will do it.
  auto arm(unsigned flags, unsigned fflags, int64_t data) -> int
  {
    std::scoped_lock lk(m_mutex);

    unregister();
    m_event.flags = static_cast<decltype(m_event.flags)>(flags);
    m_event.fflags = fflags;
    m_event.data = static_cast<decltype(m_event.data)>(data);
    m_enabled = (m_kq == -1) || (apply(m_kq, EV_ADD, 0) != -1);

    return m_enabled ? 0 : -1;
  }

  auto disarm() -> int
  {
    std::scoped_lock lk(m_mutex);
    const auto status = unregister();
    m_enabled = false;
    return status;
  }

  // Only for EVFILT_USER. Fails if the event was removed from event loop.
  auto trigger() -> bool
  {
    std::scoped_lock lk(m_mutex);

    if (m_detached || ((m_kq != -1) && (apply(m_kq, 0, NOTE_TRIGGER) == -1))) {
      return false;
    }
    m_triggered = true;

    return true;
  }

  // Returns false if there was no trigger since last call
  auto consumeTrigger() -> bool
  {
    std::scoped_lock lk(m_mutex);
    const auto triggered = m_triggered;
    m_triggered = false;
    return triggered;
  }

  auto isDetached() -> bool
  {
    std::scoped_lock lk(m_mutex);
    return m_detached;
  }

  // Returns false if the event was removed or armed again since it was polled
  auto isCurrent(const struct kevent &polled) -> bool
  {
    std::scoped_lock lk(m_mutex);
    return polled.udata == m_event.udata;
  }

private:
  auto apply(int kq, unsigned flags, unsigned fflags) -> int
  {
    struct kevent change = m_event;
    change.flags = static_cast<decltype(change.flags)>(change.flags | flags);
    change.fflags |= fflags;
    return kevent(kq, &change, 1, nullptr, 0, nullptr);
  }

  auto unregister() -> int
  {
    auto status = 0;

    if (m_enabled && (m_kq != -1)) {
      status = apply(m_kq, EV_DELETE, 0);
      if ((status == -1) && (errno == ENOENT)) {
        status = 0; // an expired one shot event is already removed
      }
    }
    m_event.udata = reinterpret_cast<decltype(m_event.udata)>(++m_generation);

    return status;
  }

private:
  std::mutex m_mutex;
  struct kevent m_event = {};
  uintptr_t m_generation = 0; // kept in event udata, identifies the events polled before a change
  bool m_enabled = false;
  bool m_triggered = false;
  bool m_detached = false;
  int m_kq = -1;
};

} // namespace bswi::event
