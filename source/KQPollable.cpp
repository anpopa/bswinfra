/*-
 * SPDX-License-Identifier: MIT
 *-
 * @date      2021-2025
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     BSWInfra KQPollable Class
 * @details   KQueue based Pollable implementation
 *-
 */

#include "KQPollable.h"
#include <any>

namespace bswi::event
{

auto pollableEventsToKqEvents(unsigned events) -> int
{
  unsigned keventEvents = 0;

  if ((events & IPollable::Events::Level) == IPollable::Events::Level) {
    keventEvents |= EVFILT_READ;
  }

  return keventEvents;
}

auto pollableEventsToKqFlags(unsigned events) -> unsigned
{
  return (events & IPollable::Events::Edge) == IPollable::Events::Edge ? EV_CLEAR : 0U;
}

KQPollable::KQPollable(const std::string &name,
                       const std::function<bool()> &callback,
                       int fd,
                       unsigned events,
                       Priority priority)
: IPollable(name, callback, fd, events, priority)
{
  m_keventDescriptor.setup(static_cast<uintptr_t>(m_fd),
                           pollableEventsToKqEvents(m_events),
                           pollableEventsToKqFlags(m_events),
                           0,
                           true);

  m_descriptor = std::make_any<KEventDescriptor *>(&m_keventDescriptor);
}

void KQPollable::lateSetup(const std::function<bool()> &callback,
                           int fd,
                           unsigned events,
                           Priority priority)
{
  IPollable::lateSetup(callback, fd, events, priority);

  m_keventDescriptor.setup(static_cast<uintptr_t>(m_fd),
                           pollableEventsToKqEvents(m_events),
                           pollableEventsToKqFlags(m_events),
                           0,
                           true);

  m_descriptor = &m_keventDescriptor;
}

} // namespace bswi::event
