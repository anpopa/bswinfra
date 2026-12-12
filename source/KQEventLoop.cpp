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

#include "KQEventLoop.h"
#include "Exceptions.h"
#include "KQTypes.h"

#include <cerrno>
#include <thread>
#include <unistd.h>
#include <utility>

namespace bswi::event
{

// The event used by stop() to wake the loop. The other user events have an address as ident.
static constexpr uintptr_t wakeupIdent = 0;

static auto getKEventDescriptor(const std::shared_ptr<IEventSource> &source) -> KEventDescriptor *
{
  return std::any_cast<KEventDescriptor *>(source->getDescriptor());
}

static auto getSourceKey(const std::shared_ptr<IEventSource> &source) -> std::pair<uintptr_t, int>
{
  const auto *descriptor = getKEventDescriptor(source);
  return {descriptor->ident(), descriptor->filter()};
}

KQEventLoop::KQEventLoop(const std::string &name, size_t poll_usec, bool own_thread)
: IEventLoop(name, poll_usec, own_thread)
{
  if ((m_kqFd = kqueue()) < 0) {
    throw bswi::except::CreateDescriptor();
  }

  struct kevent event = {};
  EV_SET(&event, wakeupIdent, EVFILT_USER, EV_ADD | EV_CLEAR, NOTE_FFNOP, 0, nullptr);
  if (kevent(m_kqFd, &event, 1, nullptr, 0, nullptr) == -1) {
    close(m_kqFd);
    throw bswi::except::CreateDescriptor();
  }
}

KQEventLoop::~KQEventLoop()
{
  stop();
  clear(); // the sources can outlive us and must not use our descriptor
  close(m_kqFd);
}

void KQEventLoop::run()
{
  std::vector<struct kevent> events(m_max_events);
  std::vector<std::pair<std::shared_ptr<IEventSource>, struct kevent>> polled;

  while (!m_stopRequested) {
    // No timeout, stop() will wake us
    const int eventCount =
        kevent(m_kqFd, nullptr, 0, events.data(), static_cast<int>(events.size()), nullptr);

    if (eventCount == -1) {
      if (errno == EINTR) {
        continue;
      }
      break;
    }

    {
      std::scoped_lock lk(m_sourcesMutex);
      for (size_t i = 0; i < static_cast<size_t>(eventCount); i++) {
        auto &event = events[i];
        const auto it = m_sources.find({event.ident, event.filter});
        if (it != m_sources.end()) {
          polled.emplace_back(it->second, event);
        } else if ((event.filter != EVFILT_USER) || (event.ident != wakeupIdent)) {
          event.flags = EV_DELETE; // Remove spurious event
          kevent(m_kqFd, &event, 1, nullptr, 0, nullptr);
        }
      }
    }

    for (const auto priority : {IEventSource::Priority::High, IEventSource::Priority::Normal}) {
      for (const auto &[source, event] : polled) {
        // A source can be removed or a timer stopped while we dispatch the other sources polled in
        // the same iteration
        if ((source->getPriority() != priority) || !isRegistered(source) ||
            !getKEventDescriptor(source)->isCurrent(event)) {
          continue;
        }
        if (source->prepare() && source->check(event.flags) && !source->dispatch()) {
          removeSource(source);
        }
      }
    }

    polled.clear(); // don't keep references while waiting
  }

  // Consume the stop request. If the wakeup is still pending the next run ignores it.
  m_stopRequested = false;
}

auto KQEventLoop::isRegistered(const std::shared_ptr<IEventSource> &source) -> bool
{
  std::scoped_lock lk(m_sourcesMutex);
  const auto it = m_sources.find(getSourceKey(source));
  return (it != m_sources.end()) && (it->second == source);
}

auto KQEventLoop::addSource(const std::shared_ptr<IEventSource> &source,
                            IEventSource::Priority priority) -> int
{
  const auto key = getSourceKey(source);
  std::shared_ptr<IEventSource> replaced = nullptr;
  int status = 0;

  if (priority != IEventSource::Priority::Normal) {
    source->setPriority(priority);
  }

  {
    std::scoped_lock lk(m_sourcesMutex);
    auto &registered = m_sources[key];

    if (registered == source) {
      return 0;
    }

    // If we have a different source for the same descriptor then it closed its descriptor without
    // being removed and the kernel reused the number
    replaced = std::exchange(registered, source);
    if (replaced != nullptr) {
      getKEventDescriptor(replaced)->detach();
    }
    status = getKEventDescriptor(source)->attach(m_kqFd);
    if (status == -1) {
      m_sources.erase(key);
    }
  }

  if (replaced != nullptr) {
    replaced->finalize();
  }

  return status;
}

auto KQEventLoop::removeSource(const std::shared_ptr<IEventSource> &source) -> int
{
  std::shared_ptr<IEventSource> removed = nullptr;
  int status = -1;

  {
    std::scoped_lock lk(m_sourcesMutex);
    const auto it = m_sources.find(getSourceKey(source));

    if ((it == m_sources.end()) || (it->second != source)) {
      return -1; // already removed
    }

    status = getKEventDescriptor(source)->detach();
    removed = std::move(it->second);
    m_sources.erase(it);
  }

  removed->finalize(); // let source finalize before we remove reference

  return status;
}

auto KQEventLoop::findSources(const std::string &sourceName)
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

auto KQEventLoop::removeSource(const std::string &sourceName) -> int
{
  int status = -1;

  for (const auto &source : findSources(sourceName)) {
    status = removeSource(source);
  }

  return status;
}

void KQEventLoop::triggerSource(const std::string &sourceName)
{
  for (const auto &source : findSources(sourceName)) {
    source->trigger();
  }
}

void KQEventLoop::clear()
{
  // The sources are destroyed outside the lock
  SourceMap sources;
  std::scoped_lock lk(m_sourcesMutex);

  for (const auto &entry : m_sources) {
    getKEventDescriptor(entry.second)->detach();
  }
  m_sources.swap(sources);
}

void KQEventLoop::start()
{
  if (m_running.exchange(true)) {
    return;
  }

  if (m_ownThread) {
    std::thread worker(&KQEventLoop::run, this);
    worker.join();
  } else {
    run();
  }

  m_running = false;
}

void KQEventLoop::stop()
{
  struct kevent event = {};
  const auto savedErrno = errno;

  m_stopRequested = true;
  EV_SET(&event, wakeupIdent, EVFILT_USER, 0, NOTE_TRIGGER, 0, nullptr);
  kevent(m_kqFd, &event, 1, nullptr, 0, nullptr);
  errno = savedErrno;
}

} // namespace bswi::event
