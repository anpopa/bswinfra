/*-
 * SPDX-License-Identifier: MIT
 *-
 * @date      2021-2025
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     BSWInfra EPEventLoop Class
 * @details   EPoll based EventLoop implementation class
 *-
 */

#pragma once

#include <atomic>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "IEventLoop.h"

namespace bswi::event
{

class EPEventLoop : public IEventLoop
{
public:
  explicit EPEventLoop(const std::string &name, std::size_t poll_usec, bool own_thread = true);
  EPEventLoop(EPEventLoop const &) = delete;
  auto operator=(EPEventLoop const &) -> EPEventLoop & = delete;
  EPEventLoop(EPEventLoop &&) = delete;
  auto operator=(EPEventLoop &&) -> EPEventLoop & = delete;
  virtual ~EPEventLoop();

  auto addSource(const std::shared_ptr<IEventSource> &source, IEventSource::Priority priority)
      -> int final;

  auto removeSource(const std::shared_ptr<IEventSource> &source) -> int final;
  auto removeSource(const std::string &sourceName) -> int final;
  void triggerSource(const std::string &sourceName) final;
  void start() final;
  // Can be called from any thread and from signal handlers. If the loop is not running the next
  // start returns immediately.
  void stop() final;
  void clear() final;

private:
  void run();
  auto isRegistered(const std::shared_ptr<IEventSource> &source) -> bool;
  auto findSources(const std::string &sourceName) -> std::vector<std::shared_ptr<IEventSource>>;

private:
  std::unordered_map<int, std::shared_ptr<IEventSource>> m_sources; // key is the descriptor
  std::mutex m_sourcesMutex;
  std::atomic<bool> m_stopRequested = false;
  int m_epollFd = -1;
  int m_wakeupFd = -1;
};

} // namespace bswi::event
