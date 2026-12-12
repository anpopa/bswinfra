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

#include <condition_variable>
#include <mutex>

#include "IEventLoop.h"
#include "SafeList.h"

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
  void stop() final;
  void clear() final
  {
    m_highPriority.clear();
    m_normalPriority.clear();
  }

public:
  auto getNormalPriorityQueue() -> bswi::util::SafeList<std::shared_ptr<IEventSource>> &
  {
    return m_normalPriority;
  }
  auto getHighPriorityQueue() -> bswi::util::SafeList<std::shared_ptr<IEventSource>> &
  {
    return m_highPriority;
  }
  void setStarted(bool state) { m_started = state; }
  auto isStarted() -> bool { return m_started; }
  auto getKqueue() -> int const { return m_kqFd; }
  auto runThreadCond() -> std::condition_variable & { return m_runThreadCond; }
  auto runThreadMutex() -> std::mutex & { return m_runThreadMutex; }

private:
  bswi::util::SafeList<std::shared_ptr<IEventSource>> m_normalPriority{"normalPriorityQueue"};
  bswi::util::SafeList<std::shared_ptr<IEventSource>> m_highPriority{"highPriorityQueue"};
  std::condition_variable m_runThreadCond{};
  std::mutex m_runThreadMutex{};
  std::atomic<bool> m_started = false;
  int m_kqFd = -1;
};

} // namespace bswi::event
