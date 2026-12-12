/*-
 * SPDX-License-Identifier: MIT
 *-
 * @date      2021-2025
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     BSWInfra KQEventLoop Class
 * @details   KQueue based EventLoop implementation class
 *-
 */

#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "IEventLoop.h"

namespace bswi::event
{

class KQEventLoop : public IEventLoop
{
public:
  explicit KQEventLoop(const std::string &name, std::size_t poll_usec, bool own_thread = true);
  KQEventLoop(KQEventLoop const &) = delete;
  auto operator=(KQEventLoop const &) -> KQEventLoop & = delete;
  KQEventLoop(KQEventLoop &&) = delete;
  auto operator=(KQEventLoop &&) -> KQEventLoop & = delete;
  virtual ~KQEventLoop();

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
  using SourceKey = std::pair<uintptr_t, int>; // ident and filter
  struct SourceKeyHash {
    auto operator()(const SourceKey &key) const -> std::size_t
    {
      return std::hash<uintptr_t>{}(key.first) ^ std::hash<int>{}(key.second);
    }
  };
  using SourceMap = std::unordered_map<SourceKey, std::shared_ptr<IEventSource>, SourceKeyHash>;

private:
  SourceMap m_sources;
  std::mutex m_sourcesMutex;
  std::atomic<bool> m_stopRequested = false;
  int m_kqFd = -1;
};

} // namespace bswi::event
