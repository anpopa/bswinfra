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

#pragma once

#include "IPollable.h"
#include "KQTypes.h"

namespace bswi::event
{

class KQPollable : public IPollable
{
public:
  explicit KQPollable(const std::string &name,
                      const std::function<bool()> &callback,
                      int fd,
                      unsigned events,
                      Priority priority = Priority::Normal);

  explicit KQPollable(const std::string &name)
  : IPollable(name)
  {
  }
  explicit KQPollable(const std::string &name, int fd)
  : IPollable(name, fd)
  {
  }
  KQPollable(KQPollable const &) = delete;
  auto operator=(KQPollable const &) -> KQPollable & = delete;
  KQPollable(KQPollable &&) = delete;
  auto operator=(KQPollable &&) -> KQPollable & = delete;
  KQPollable() = delete;

  virtual ~KQPollable() = default;

  void lateSetup(const std::function<bool()> &callback,
                 int fd,
                 unsigned events,
                 Priority priority) final;

private:
  KEventDescriptor m_keventDescriptor = {};
};

} // namespace bswi::event
