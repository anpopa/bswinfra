/*-
 * SPDX-License-Identifier: MIT
 *-
 * @date      2021-2025
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     BSWInfra KQAsyncQueue Class
 * @details   KQueue based AsyncQueue implementation class
 *-
 */

#pragma once

#include <algorithm>
#include <mutex>
#include <vector>

#include "IAsyncQueue.h"
#include "KQTypes.h"

namespace bswi::event
{

template <class T>
class KQAsyncQueue : public IAsyncQueue<T>
{
public:
  explicit KQAsyncQueue(const std::string &name,
                        const std::function<bool(const T &data)> &callback,
                        IEventSource::Priority priority = IEventSource::Priority::Normal)
  : IAsyncQueue<T>(name, callback, priority)
  {
    IEventSource::setDispatch([this, callback]() -> bool {
      m_keventDescriptor.consumeTrigger();

      m_pending.clear();
      {
        std::scoped_lock lk(m_mutex);
        m_pending.swap(m_queue);
      }

      const auto status = std::all_of(m_pending.begin(), m_pending.end(), callback);
      m_pending.clear();

      return status;
    }); // This is our event source dispatch function

    IEventSource::setTrigger([this]() -> bool { return m_keventDescriptor.trigger(); });

    m_keventDescriptor.setup(
        reinterpret_cast<uintptr_t>(this), EVFILT_USER, EV_CLEAR, NOTE_FFNOP, true);
    IEventSource::m_descriptor = std::make_any<KEventDescriptor *>(&m_keventDescriptor);
  }

  KQAsyncQueue(KQAsyncQueue const &) = delete;
  auto operator=(KQAsyncQueue const &) -> KQAsyncQueue & = delete;
  KQAsyncQueue(KQAsyncQueue &&) = delete;
  auto operator=(KQAsyncQueue &&) -> KQAsyncQueue & = delete;
  virtual ~KQAsyncQueue() = default;

  auto push(const T &val) -> bool final
  {
    std::scoped_lock lk(m_mutex);

    if (m_keventDescriptor.isDetached()) {
      return false; // the event source was removed
    }

    // The dispatch function takes the complete queue, so only the first entry has to wake the loop
    m_queue.push_back(val);
    if ((m_queue.size() == 1) && !IEventSource::trigger()) {
      m_queue.pop_back();
      return false;
    }

    return true;
  }

private:
  std::vector<T> m_queue;   // entries waiting for dispatch, protected by m_mutex
  std::vector<T> m_pending; // entries in dispatch, only used on event loop
  std::mutex m_mutex;
  KEventDescriptor m_keventDescriptor;
};

} // namespace bswi::event
