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

#pragma once

#include "EPTypes.h"
#include "IPollable.h"

namespace bswi::event
{

class EPPollable : public IPollable
{
public:
  explicit EPPollable(const std::string &name,
                      const std::function<bool()> &callback,
                      int fd,
                      unsigned events,
                      Priority priority = Priority::Normal);
  explicit EPPollable(const std::string &name)
  : IPollable(name)
  {
  }
  explicit EPPollable(const std::string &name, int fd)
  : IPollable(name, fd)
  {
  }
  EPPollable(EPPollable const &) = delete;
  auto operator=(EPPollable const &) -> EPPollable & = delete;
  EPPollable(EPPollable &&) = delete;
  auto operator=(EPPollable &&) -> EPPollable & = delete;
  EPPollable() = delete;

  virtual ~EPPollable() = default;

  void lateSetup(const std::function<bool()> &callback,
                 int fd,
                 unsigned events,
                 Priority priority) final;

private:
  EPollDescriptor m_epollDescriptor = {};
};

} // namespace bswi::event
