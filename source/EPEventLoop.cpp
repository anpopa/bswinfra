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

#include "EPEventLoop.h"
#include "EPTypes.h"
#include "Exceptions.h"

#include <cerrno>
#include <sys/eventfd.h>
#include <thread>
#include <unistd.h>
#include <utility>

namespace bswi::event
{

static auto getEPollDescriptor(const std::shared_ptr<IEventSource> &source) -> EPollDescriptor *
{
  return std::any_cast<EPollDescriptor *>(source->getDescriptor());
}

EPEventLoop::EPEventLoop(const std::string &name, size_t poll_usec, bool own_thread)
: IEventLoop(name, poll_usec, own_thread)
{
  if ((m_epollFd = epoll_create1(EPOLL_CLOEXEC)) < 0) {
    throw bswi::except::CreateDescriptor();
  }

  struct epoll_event ev = {};
  ev.events = EPOLLIN;
  if ((m_wakeupFd = eventfd(0, EFD_NONBLOCK | EFD_CLOEXEC)) >= 0) {
    ev.data.fd = m_wakeupFd;
  }
  if ((m_wakeupFd < 0) || (epoll_ctl(m_epollFd, EPOLL_CTL_ADD, m_wakeupFd, &ev) == -1)) {
    close(m_wakeupFd);
    close(m_epollFd);
    throw bswi::except::CreateDescriptor();
  }
}

EPEventLoop::~EPEventLoop()
{
  stop();
  close(m_wakeupFd);
  close(m_epollFd);
}

void EPEventLoop::run()
{
  std::vector<struct epoll_event> events(m_max_events);
  std::vector<std::pair<std::shared_ptr<IEventSource>, unsigned>> polled;

  while (!m_stopRequested) {
    // No timeout, stop() will wake us
    const int eventCount =
        epoll_wait(m_epollFd, events.data(), static_cast<int>(events.size()), -1);

    if (eventCount == -1) {
      if (errno == EINTR) {
        continue;
      }
      break;
    }

    {
      std::scoped_lock lk(m_sourcesMutex);
      for (size_t i = 0; i < static_cast<size_t>(eventCount); i++) {
        const int fd = events[i].data.fd;
        const unsigned fdEvents = events[i].events;
        const auto it = m_sources.find(fd);
        if (it != m_sources.end()) {
          polled.emplace_back(it->second, fdEvents);
        } else if (fd != m_wakeupFd) {
          epoll_ctl(m_epollFd, EPOLL_CTL_DEL, fd, nullptr); // Remove spurious event
        }
      }
    }

    for (const auto priority : {IEventSource::Priority::High, IEventSource::Priority::Normal}) {
      for (const auto &[source, sourceEvents] : polled) {
        // A source can be removed while we dispatch the other sources polled in the same iteration
        if ((source->getPriority() != priority) || !isRegistered(source)) {
          continue;
        }
        if (source->prepare() && source->check(sourceEvents) && !source->dispatch()) {
          removeSource(source);
        }
      }
    }

    polled.clear(); // don't keep references while waiting
  }

  // Consume the stop request
  uint64_t count = 0;
  static_cast<void>(!read(m_wakeupFd, &count, sizeof(count)));
  m_stopRequested = false;
}

auto EPEventLoop::isRegistered(const std::shared_ptr<IEventSource> &source) -> bool
{
  std::scoped_lock lk(m_sourcesMutex);
  const auto it = m_sources.find(getEPollDescriptor(source)->fd);
  return (it != m_sources.end()) && (it->second == source);
}

auto EPEventLoop::addSource(const std::shared_ptr<IEventSource> &source,
                            IEventSource::Priority priority) -> int
{
  auto *descriptor = getEPollDescriptor(source);
  std::shared_ptr<IEventSource> replaced = nullptr;
  int status = 0;

  if (priority != IEventSource::Priority::Normal) {
    source->setPriority(priority);
  }

  {
    std::scoped_lock lk(m_sourcesMutex);
    auto &registered = m_sources[descriptor->fd];

    if (registered == source) {
      return 0;
    }

    // If we have a different source for the same descriptor then it closed its descriptor without
    // being removed and the kernel reused the number
    replaced = std::exchange(registered, source);
    status = epoll_ctl(m_epollFd, EPOLL_CTL_ADD, descriptor->fd, &descriptor->ev);
    if (status == -1) {
      m_sources.erase(descriptor->fd);
    }
  }

  if (replaced != nullptr) {
    replaced->finalize();
  }

  return status;
}

auto EPEventLoop::removeSource(const std::shared_ptr<IEventSource> &source) -> int
{
  std::shared_ptr<IEventSource> removed = nullptr;
  int status = -1;

  {
    std::scoped_lock lk(m_sourcesMutex);
    const int fd = getEPollDescriptor(source)->fd;
    const auto it = m_sources.find(fd);

    if ((it == m_sources.end()) || (it->second != source)) {
      return -1; // already removed
    }

    status = epoll_ctl(m_epollFd, EPOLL_CTL_DEL, fd, nullptr);
    removed = std::move(it->second);
    m_sources.erase(it);
  }

  removed->finalize(); // let source finalize before we remove reference

  return status;
}

auto EPEventLoop::findSources(const std::string &sourceName)
    -> std::vector<std::shared_ptr<IEventSource>>
{
  std::vector<std::shared_ptr<IEventSource>> sources;
  std::scoped_lock lk(m_sourcesMutex);

  for (const auto &entry : m_sources) {
    if (entry.second->getName() == sourceName) {
      sources.push_back(entry.second);
    }
  }

  return sources;
}

auto EPEventLoop::removeSource(const std::string &sourceName) -> int
{
  int status = -1;

  for (const auto &source : findSources(sourceName)) {
    status = removeSource(source);
  }

  return status;
}

void EPEventLoop::triggerSource(const std::string &sourceName)
{
  for (const auto &source : findSources(sourceName)) {
    source->trigger();
  }
}

void EPEventLoop::clear()
{
  // The sources are destroyed outside the lock
  std::unordered_map<int, std::shared_ptr<IEventSource>> sources;
  std::scoped_lock lk(m_sourcesMutex);

  for (const auto &entry : m_sources) {
    epoll_ctl(m_epollFd, EPOLL_CTL_DEL, entry.first, nullptr);
  }
  m_sources.swap(sources);
}

void EPEventLoop::start()
{
  if (m_running.exchange(true)) {
    return;
  }

  if (m_ownThread) {
    std::thread worker(&EPEventLoop::run, this);
    worker.join();
  } else {
    run();
  }

  m_running = false;
}

void EPEventLoop::stop()
{
  const uint64_t count = 1;
  const auto savedErrno = errno;

  m_stopRequested = true;
  static_cast<void>(!write(m_wakeupFd, &count, sizeof(count)));
  errno = savedErrno;
}

} // namespace bswi::event
