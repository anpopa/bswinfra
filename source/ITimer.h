/*-
 * SPDX-License-Identifier: MIT
 *-
 * @date      2021-2025
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     BSWInfra ITimer Class
 * @details   Timer interface class
 *-
 */

#pragma once

#include <atomic>

#include "IEventSource.h"

namespace bswi::event
{

class ITimer : public IEventSource
{
public:
  explicit ITimer(const std::string &name,
                  const std::function<bool()> &callback,
                  Priority priority = Priority::Normal)
  {
    m_name = name;
    m_priority = priority;
    setDispatch(callback);
    setPrepare([]() -> bool { return true; });
    setCheck([](int) -> bool { return true; });
  }
  ITimer(ITimer const &) = delete;
  auto operator=(ITimer const &) -> ITimer & = delete;
  ITimer(ITimer &&) = delete;
  auto operator=(ITimer &&) -> ITimer & = delete;
  ~ITimer() = default;

  virtual auto start(uint64_t usec, bool repeat) -> int = 0;
  virtual auto stop() -> int = 0;

  [[maybe_unused]] auto isArmed() -> bool { return m_armed; }

protected:
  std::atomic<bool> m_armed = false;
};

} // namespace bswi::event
