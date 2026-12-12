/*-
 * SPDX-License-Identifier: MIT
 *-
 * @date      2021-2025
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     BSWInfra KQTimer Class
 * @details   KQueue based Timer implementation
 *-
 */

#include "KQTimer.h"

namespace bswi::event
{

KQTimer::KQTimer(const std::string &name, const std::function<bool()> &callback, Priority priority)
: ITimer(name, callback, priority)
{
  setDispatch([this, callback]() -> bool {
    const auto status = callback();

    if (!status) {
      stop();
    }

    return status;
  }); // This is our event source dispatch function

  m_keventDescriptor.setup(reinterpret_cast<uintptr_t>(this), EVFILT_TIMER, EV_CLEAR, 0, false);
  m_descriptor = std::make_any<KEventDescriptor *>(&m_keventDescriptor);
}

KQTimer::~KQTimer()
{
  stop();
}

auto KQTimer::start(uint64_t usec, bool repeat) -> int
{
  // A repeating timer needs an interval, with zero we expire once as soon as possible
  const unsigned flags = (repeat && (usec > 0)) ? EV_CLEAR : (EV_CLEAR | EV_ONESHOT);

  // If the event loop doesn't have the timer yet, it will start when added
  if (m_keventDescriptor.arm(flags, NOTE_USECONDS, static_cast<int64_t>(usec)) == -1) {
    return -1;
  }

  m_armed = true;

  return 0;
}

auto KQTimer::stop() -> int
{
  if (!m_armed) {
    return 0;
  }

  if (m_keventDescriptor.disarm() == -1) {
    return -1;
  }

  m_armed = false;

  return 0;
}

} // namespace bswi::event
