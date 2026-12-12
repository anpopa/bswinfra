/*-
 * SPDX-License-Identifier: MIT
 *-
 * @date      2021-2025
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     BSWInfra KQPathEvent Class
 * @details   KQueue based PathEvent implementation
 *-
 */

#include "KQPathEvent.h"
#include "Exceptions.h"

#include <cerrno>
#include <fcntl.h>
#include <unistd.h>

namespace bswi::event
{

using Event = IPathEvent::Events;
using Flag = IPathEvent::Flags;

auto PE2KE(unsigned events) -> unsigned
{
  unsigned kqEvents = 0;

  if ((events & Event::Attrib) == Event::Attrib) {
    kqEvents |= NOTE_ATTRIB;
  }
#ifndef __APPLE__
  if ((events & Event::Close) == Event::Close) {
    kqEvents |= NOTE_CLOSE;
    kqEvents |= NOTE_CLOSE_WRITE;
  }
  if ((events & Event::CloseWrite) == Event::CloseWrite) {
    kqEvents |= NOTE_CLOSE_WRITE;
  }
  if ((events & Event::CloseNoWrite) == Event::CloseNoWrite) {
    kqEvents |= NOTE_CLOSE;
  }
#endif
  if ((events & Event::Create) == Event::Create) {
    kqEvents |= NOTE_LINK;
    kqEvents |= NOTE_WRITE;
  }
  if ((events & Event::Delete) == Event::Delete) {
    kqEvents |= NOTE_EXTEND;
  }
  if ((events & Event::DeleteSelf) == Event::DeleteSelf) {
    kqEvents |= NOTE_DELETE;
  }
  if ((events & Event::Modify) == Event::Modify) {
    kqEvents |= NOTE_WRITE;
  }
  if ((events & Event::Move) == Event::Move) {
    kqEvents |= NOTE_EXTEND;
  }
  if ((events & Event::MoveSelf) == Event::MoveSelf) {
    kqEvents |= NOTE_RENAME;
  }

  return kqEvents;
}

auto KE2PE(unsigned events) -> unsigned
{
  unsigned pathEvents = 0;

  if ((events & NOTE_ATTRIB) == NOTE_ATTRIB) {
    pathEvents |= Event::Attrib;
  }
  if (((events & NOTE_LINK) == NOTE_LINK) || ((events & NOTE_WRITE) == NOTE_WRITE)) {
    pathEvents |= Event::Create;
  }
  if ((events & NOTE_EXTEND) == NOTE_EXTEND) {
    pathEvents |= Event::Delete;
    pathEvents |= Event::Move;
  }
  if ((events & NOTE_DELETE) == NOTE_DELETE) {
    pathEvents |= Event::DeleteSelf;
  }
  if ((events & NOTE_WRITE) == NOTE_WRITE) {
    pathEvents |= Event::Modify;
  }
  if ((events & NOTE_RENAME) == NOTE_RENAME) {
    pathEvents |= Event::MoveSelf;
  }
#ifndef __APPLE__
  if ((events & NOTE_CLOSE) == NOTE_CLOSE) {
    pathEvents |= Event::CloseNoWrite;
  }
  if ((events & NOTE_CLOSE_WRITE) == NOTE_CLOSE_WRITE) {
    pathEvents |= Event::CloseWrite;
  }
#endif

  return pathEvents;
}

auto PF2KF(unsigned flags) -> unsigned
{
  unsigned kqFlags = 0;

  if ((flags & Flag::NonBlock) == Flag::NonBlock) {
    kqFlags |= O_NONBLOCK;
  }
  if ((flags & Flag::CloseExec) == Flag::CloseExec) {
    kqFlags |= 0U;
  }

  return kqFlags;
}

[[maybe_unused]] auto KF2PF(unsigned flags) -> unsigned
{
  unsigned pathFlags = O_RDONLY;

  if ((flags & O_NONBLOCK) == O_NONBLOCK) {
    pathFlags |= Flag::NonBlock;
  }

  return pathFlags;
}

KQPathEvent::KQPathEvent(
    const std::string &name,
    const std::function<bool(const std::string &path, unsigned /*eventmask*/)> &callback,
    unsigned flags,
    Priority priority)
: IPathEvent(name, callback, flags, priority)
{
  setDispatch([this, callback]() -> bool {
    const struct timespec noWait = {};
    bool status = true;

    do {
      const int eventCount = kevent(m_kqFd, nullptr, 0, m_events, m_max_events, &noWait);
      if ((eventCount < 0) && (errno != EINTR)) {
        status = false;
      } else if (eventCount == 0) {
        break; // no more events
      }
      for (int i = 0; i < eventCount; i++) {
        const auto path = getWatchPath(static_cast<int>(m_events[i].ident));
        if (path.has_value()) {
          status = callback(*path, KE2PE(m_events[i].fflags)) && status;
        }
      }
    } while (status);

    return status;
  }); // This is our event source dispatch function

  m_flags = flags;

  if ((m_kqFd = kqueue()) < 0) {
    throw bswi::except::CreateDescriptor();
  }

  m_keventDescriptor.setup(static_cast<uintptr_t>(m_kqFd), EVFILT_READ, EV_CLEAR, 0, true);
  m_descriptor = std::make_any<KEventDescriptor *>(&m_keventDescriptor);
}

KQPathEvent::~KQPathEvent()
{
  for (auto &watch : m_watches) {
    if (watch.second > 0) {
      close(watch.second);
      watch.second = -1;
    }
  }

  if (m_kqFd > 0) {
    close(m_kqFd);
  }
}

auto KQPathEvent::addWatch(const std::string &path, unsigned eventMask) -> int
{
  struct kevent event = {0};

  std::scoped_lock lk(m_watchesMutex);

  auto search = m_watches.find(path);
  int fd;

  if (search != m_watches.end()) {
    fd = search->second;
  } else {
    fd = open(path.c_str(), static_cast<int>(PF2KF(m_flags)));
  }

  if (fd < 0) {
    return -1;
  }

  EV_SET(&event, fd, EVFILT_VNODE, EV_ADD | EV_CLEAR, PE2KE(eventMask), 0, nullptr);

  if (kevent(m_kqFd, &event, 1, nullptr, 0, nullptr) < 0) {
    close(fd);
    m_watches.erase(path);
    return -1;
  }

  m_watches.insert_or_assign(path, fd);

  return fd;
}

auto KQPathEvent::getWatchPath(int fd) -> std::optional<std::string>
{
  std::scoped_lock lk(m_watchesMutex);

  for (const auto &watch : m_watches) {
    if (watch.second == fd) {
      return watch.first;
    }
  }

  return std::nullopt;
}

auto KQPathEvent::remWatch(const std::string &path) -> int
{
  struct kevent event = {0};
  int status = -1;

  std::scoped_lock lk(m_watchesMutex);

  auto search = m_watches.find(path);

  if (search != m_watches.end()) {
    EV_SET(&event, search->second, EVFILT_VNODE, EV_DELETE, 0, 0, nullptr);
    status = kevent(m_kqFd, &event, 1, nullptr, 0, nullptr);
    close(search->second);
    m_watches.erase(search);
  }

  return status;
}

} // namespace bswi::event
