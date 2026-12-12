/*-
 * SPDX-License-Identifier: MIT
 *-
 * @date      2021-2025
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     BSWInfra KQUserEvent Class
 * @details   KQueue based UserEvent implementation
 *-
 */

#include "KQUserEvent.h"

namespace bswi::event
{

KQUserEvent::KQUserEvent(const std::string &name,
                         const std::function<bool()> &callback,
                         Priority priority)
: IUserEvent(name, callback, priority)
{
  lateSetup();
}

KQUserEvent::KQUserEvent(const std::string &name, Priority priority)
: IUserEvent(name, priority)
{
  lateSetup();
}

void KQUserEvent::lateSetup()
{
  setDispatch([this]() -> bool {
    if (!m_keventDescriptor.consumeTrigger()) {
      return true; // already handled
    }
    if (m_callback != nullptr) {
      return m_callback();
    }
    return true;
  }); // This is our event source dispatch function

  setTrigger([this]() -> bool { return m_keventDescriptor.trigger(); });

  m_keventDescriptor.setup(
      reinterpret_cast<uintptr_t>(this), EVFILT_USER, EV_CLEAR, NOTE_FFNOP, true);
  m_descriptor = std::make_any<KEventDescriptor *>(&m_keventDescriptor);
}

} // namespace bswi::event
