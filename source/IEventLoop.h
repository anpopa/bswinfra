/*-
 * SPDX-License-Identifier: MIT
 *-
 * @date      2021-2025
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     BSWInfra IEventLoop Class
 * @details   EventLoop interface class
 *-
 */

#pragma once

#include <atomic>
#include <memory>
#include <string>
#include <utility>

#include "IEventSource.h"

namespace bswi::event
{

class IEventLoop
{
public:
  explicit IEventLoop(std::string name, std::size_t poll_usec, bool ownThread = true)
  : m_pollInterval(poll_usec)
  , m_name(std::move(name))
  , m_ownThread(ownThread) {};
  IEventLoop(IEventLoop const &) = delete;
  auto operator=(IEventLoop const &) -> IEventLoop & = delete;
  IEventLoop(IEventLoop &&) = delete;
  auto operator=(IEventLoop &&) -> IEventLoop & = delete;
  virtual ~IEventLoop() = default;

  auto isRunning() -> bool { return m_running; }

  void setRunning(bool state) { m_running = state; }

  [[nodiscard]] auto ownThread() const -> bool { return m_ownThread; }

  virtual auto addSource(const std::shared_ptr<IEventSource> &source,
                         IEventSource::Priority priority) -> int = 0;

  virtual auto removeSource(const std::shared_ptr<IEventSource> &source) -> int = 0;
  virtual auto removeSource(const std::string &sourceName) -> int = 0;
  virtual void triggerSource(const std::string &sourceName) = 0;
  virtual void start() = 0;
  virtual void stop() = 0;

  // Drop all sources without calling finalize. The sources can own a reference to the loop, so the
  // owner of the loop has to call this to break the reference cycle.
  virtual void clear() = 0;

public:
  const std::size_t m_max_events = 1024;
  std::size_t m_pollInterval;

protected:
  std::atomic<bool> m_running = false;
  std::string m_name;
  bool m_ownThread;
};

} // namespace bswi::event
