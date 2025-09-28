/*-
 * SPDX-License-Identifier: MIT
 *-
 * @date      2021-2025
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     BSWInfra EPTimer Class
 * @details   EPoll based Timer implementation
 *-
 */

#pragma once

#include "EPTypes.h"
#include "ITimer.h"

namespace bswi::event
{

class EPTimer : public ITimer
{
public:
  explicit EPTimer(const std::string &name,
                   const std::function<bool()> &callback,
                   Priority priority = Priority::Normal);
  EPTimer(EPTimer const &) = delete;
  auto operator=(EPTimer const &) -> EPTimer & = delete;
  EPTimer(EPTimer &&) = delete;
  auto operator=(EPTimer &&) -> EPTimer & = delete;
  virtual ~EPTimer();

  auto start(uint64_t usec, bool repeat) -> int final;
  auto stop() -> int final;

private:
  EPollDescriptor m_epollDescriptor = {};
};

} // namespace bswi::event
