/*-
 * SPDX-License-Identifier: MIT
 *-
 * @date      2021-2025
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     BSWInfra EPAsyncQueue Class
 * @details   EPoll based AsyncQueue implementation class
 *-
 */

#pragma once

#include "EPTypes.h"
#include "Exceptions.h"
#include "IAsyncQueue.h"

#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <cstdlib>
#include <mutex>
#include <sys/eventfd.h>
#include <unistd.h>
#include <vector>

namespace bswi::event
{

template <class T>
class EPAsyncQueue : public IAsyncQueue<T>
{
public:
  explicit EPAsyncQueue(const std::string &name,
                        const std::function<bool(const T &data)> &callback,
                        IEventSource::Priority priority = IEventSource::Priority::Normal)
  : IAsyncQueue<T>(name, callback, priority)
  {
    IEventSource::setDispatch([this, callback]() {
      uint64_t exp_cnt = 0;

      if ((read(m_epollDescriptor.fd, &exp_cnt, sizeof(exp_cnt)) < 0) && (errno != EAGAIN)) {
        return false;
      }

      m_pending.clear();
      {
        std::scoped_lock lk(m_mutex);
        m_pending.swap(m_queue);
      }

      const auto status = std::all_of(m_pending.begin(), m_pending.end(), callback);
      m_pending.clear();

      return status;
    }); // This is our event source dispatch function

    IEventSource::setFinalize([this]() {
      if (m_epollDescriptor.fd > 0) {
        close(m_epollDescriptor.fd);
        m_epollDescriptor.fd = -1;
      }
    });

    IEventSource::setTrigger([this]() {
      const uint64_t cnt = 1;
      ssize_t len;

      len = write(m_epollDescriptor.fd, &cnt, sizeof(cnt));
      if (len != static_cast<ssize_t>(sizeof(cnt))) {
        return false;
      }

      return true;
    });

    if ((m_epollDescriptor.fd = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC)) < 0) {
      throw bswi::except::CreateDescriptor();
    }

    m_epollDescriptor.ev.data.fd = m_epollDescriptor.fd;
    m_epollDescriptor.ev.events = EPOLLIN;
    IEventSource::m_descriptor = std::make_any<EPollDescriptor *>(&m_epollDescriptor);
  }

  EPAsyncQueue(EPAsyncQueue const &) = delete;
  auto operator=(EPAsyncQueue const &) -> EPAsyncQueue & = delete;
  EPAsyncQueue(EPAsyncQueue &&) = delete;
  auto operator=(EPAsyncQueue &&) -> EPAsyncQueue & = delete;

  virtual ~EPAsyncQueue()
  {
    if (m_epollDescriptor.fd > 0) {
      close(m_epollDescriptor.fd);
    }
  }

  auto push(const T &val) -> bool final
  {
    std::scoped_lock lk(m_mutex);

    if (m_epollDescriptor.fd < 0) {
      return false; // the event source was finalized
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
  EPollDescriptor m_epollDescriptor = {};
};

} // namespace bswi::event
