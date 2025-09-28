/*-
 * SPDX-License-Identifier: MIT
 *-
 * @date      2021-2025
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     BSWInfra EPPollable Class
 * @details   EPoll based Pollable implementation
 *-
 */

#include "EPPollable.h"

using std::function;
using std::string;

namespace bswi::event
{

auto pollableEventsToEpollEvents(unsigned events) -> uint32_t
{
  uint32_t epollEvents = 0;

  if ((events & IPollable::Events::Level) == IPollable::Events::Level) {
    epollEvents |= EPOLLIN;
  }
  if ((events & IPollable::Events::Edge) == IPollable::Events::Edge) {
    epollEvents |= EPOLLET;
  }
  if ((events & IPollable::Events::OneShot) == IPollable::Events::OneShot) {
    epollEvents |= EPOLLONESHOT;
  }
  if ((events & IPollable::Events::Wakeup) == IPollable::Events::Wakeup) {
    epollEvents |= EPOLLWAKEUP;
  }

  return epollEvents;
}

EPPollable::EPPollable(const string &name,
                       const function<bool()> &callback,
                       int fd,
                       unsigned events,
                       Priority priority)
: IPollable(name, callback, fd, events, priority)
{
  m_epollDescriptor.fd = m_fd;
  m_epollDescriptor.ev.data.fd = m_epollDescriptor.fd;
  m_epollDescriptor.ev.events = pollableEventsToEpollEvents(m_events);
  m_descriptor = &m_epollDescriptor;
}

void EPPollable::lateSetup(const std::function<bool()> &callback,
                           int fd,
                           unsigned events,
                           Priority priority)
{
  IPollable::lateSetup(callback, fd, events, priority);

  m_epollDescriptor.fd = m_fd;
  m_epollDescriptor.ev.data.fd = m_epollDescriptor.fd;
  m_epollDescriptor.ev.events = pollableEventsToEpollEvents(m_events);
  m_descriptor = std::make_any<EPollDescriptor *>(&m_epollDescriptor);
}

} // namespace bswi::event
