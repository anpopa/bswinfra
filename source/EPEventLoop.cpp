/*-
 * SPDX-License-Identifier: BSD-2-Clause
 *
 * Copyright (c) 2020 Alin Popa
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE AUTHOR AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE AUTHOR OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 */

/*
 * @author Alin Popa <alin.popa@fxdata.ro>
 */

#include "EPEventLoop.h"
#include "EPTypes.h"
#include "Exceptions.h"

#include <cstdlib>
#include <thread>
#include <unistd.h>

using std::any_cast;
using std::mutex;
using std::shared_ptr;
using std::string;
using std::thread;
using std::unique_lock;

namespace bswi::event {

static void event_worker(void *event_loop)
{
    auto *eventLoop = reinterpret_cast<EPEventLoop *>(event_loop);
    struct epoll_event events[eventLoop->m_max_events];
    int eventCount;

    if (eventLoop->isStarted()) {
        return;
    }

    eventLoop->setStarted(true);
    eventLoop->setRunning(true);

    do {
        for (auto &source : eventLoop->getHighPriorityQueue()) {
            source->setReady(source->prepare());
            source->setPolled(false);
        }

        for (auto &source : eventLoop->getNormalPriorityQueue()) {
            source->setReady(source->prepare());
            source->setPolled(false);
        }

        eventCount = epoll_wait(eventLoop->getEpollFD(),
                                events,
                                eventLoop->m_max_events,
                                eventLoop->m_pollInterval);

        if (eventCount == -1) {
            break;
        }

        if (eventCount == 0) {
            continue;
        }

        for (int i = 0; i < eventCount; i++) {
            bool found = false;

            for (auto &source : eventLoop->getHighPriorityQueue()) {
                if (any_cast<EPollDescriptor *>(source->getDescriptor())->fd == events[i].data.fd) {
                    source->setPolled(true);
                    found = true;
                }
            }

            if (found) {
                continue;
            }

            for (auto &source : eventLoop->getNormalPriorityQueue()) {
                if (any_cast<EPollDescriptor *>(source->getDescriptor())->fd == events[i].data.fd) {
                    source->setPolled(true);
                    found = true;
                }
            }

            if (found) {
                continue;
            }

            // Remove sporious event
            (void)epoll_ctl(eventLoop->getEpollFD(), EPOLL_CTL_DEL, events[i].data.fd, nullptr);
        }

        std::vector<std::shared_ptr<IEventSource>> eventsToRemove;

        for (auto &source : eventLoop->getHighPriorityQueue()) {
            if (source->isPolled()) {
                if (source->isReady()) {
                    source->setReady(source->check());
                }

                if (source->isReady()) {
                    if (!source->dispatch()) {
                        eventsToRemove.emplace_back(source);
                    }
                } else {
                    eventsToRemove.emplace_back(source);
                }
            }
        }

        for (auto &source : eventLoop->getNormalPriorityQueue()) {
            if (source->isPolled()) {
                if (source->isReady()) {
                    source->setReady(source->check());
                }

                if (source->isReady()) {
                    if (!source->dispatch()) {
                        eventsToRemove.emplace_back(source);
                    }
                } else {
                    eventsToRemove.emplace_back(source);
                }
            }
        }

        // Remove all events marked to be cleaned
        for (auto &victim : eventsToRemove) {
            eventLoop->removeSource(victim);
        }
        eventsToRemove.clear();
    } while (true);

    eventLoop->setRunning(false);

    if (eventLoop->ownThread()) {
        unique_lock<mutex> lk(eventLoop->runThreadMutex());
        eventLoop->runThreadCond().notify_one();
    }
}

EPEventLoop::EPEventLoop(const string &name, size_t poll_usec, bool own_thread)
    : IEventLoop(name, poll_usec, own_thread)
{
    if ((m_epollFd = epoll_create1(0 | EPOLL_CLOEXEC)) < 0) {
        throw bswi::except::CreateDescriptor();
    }
}

EPEventLoop::~EPEventLoop()
{
    stop();
}

auto EPEventLoop::addSource(shared_ptr<IEventSource> source, IEventSource::Priority priority) -> int
{
    int fd = any_cast<EPollDescriptor *>(source->getDescriptor())->fd;
    struct epoll_event *ev = &any_cast<EPollDescriptor *>(source->getDescriptor())->ev;

    if (priority != IEventSource::Priority::Normal) {
        source->setPriority(priority);
    }

    if (source->getPriority() == IEventSource::Priority::High) {
        std::scoped_lock lk(m_hpQueueMutex);

        m_highPriorityQueue.push_back(source);
        if (epoll_ctl(m_epollFd, EPOLL_CTL_ADD, fd, ev) == -1) {
            m_highPriorityQueue.pop_back();
            return -1;
        }
    } else {
        std::scoped_lock lk(m_npQueueMutex);

        m_normalPriorityQueue.push_back(source);
        if (epoll_ctl(m_epollFd, EPOLL_CTL_ADD, fd, ev) == -1) {
            m_normalPriorityQueue.pop_back();
            return -1;
        }
    }

    return 0;
}

auto EPEventLoop::removeSource(shared_ptr<IEventSource> source) -> int
{
    int status = 0;
    int idx = 0;

    int fd = any_cast<EPollDescriptor *>(source->getDescriptor())->fd;
    struct epoll_event *ev = &any_cast<EPollDescriptor *>(source->getDescriptor())->ev;

    status = epoll_ctl(m_epollFd, EPOLL_CTL_DEL, fd, ev);
    source->finalize();  // let source finalize before we remove reference

    if (source->getPriority() == IEventSource::Priority::High) {
        std::scoped_lock lk(m_hpQueueMutex);
        auto it = find(m_highPriorityQueue.begin(), m_highPriorityQueue.end(), source);

        if (it != m_highPriorityQueue.end()) {
            m_highPriorityQueue.erase(it);
        }
    } else {
        std::scoped_lock lk(m_npQueueMutex);
        auto it = find(m_normalPriorityQueue.begin(), m_normalPriorityQueue.end(), source);

        if (it != m_normalPriorityQueue.end()) {
            m_normalPriorityQueue.erase(it);
        }
    }

    return status;
}

auto EPEventLoop::removeSource(const string &sourceName) -> int
{
    for (auto &source : m_highPriorityQueue) {
        if (source->getName() == sourceName) {
            return removeSource(source);
        }
    }

    for (auto &source : m_normalPriorityQueue) {
        if (source->getName() == sourceName) {
            return removeSource(source);
        }
    }

    return -1;
}

void EPEventLoop::triggerSource(const string &sourceName)
{
    for (auto &source : m_highPriorityQueue) {
        if (source->getName() == sourceName) {
            source->trigger();
        }
    }

    for (auto &source : m_normalPriorityQueue) {
        if (source->getName() == sourceName) {
            source->trigger();
        }
    }
}

void EPEventLoop::start()
{
    if (isStarted()) {
        return;
    }

    if (m_ownThread) {
        thread worker(event_worker, this);
        worker.join();
    } else {
        event_worker(this);
    }
}

void EPEventLoop::stop()
{
    if (isStarted()) {
        if (m_epollFd > 0) {
            close(m_epollFd);
            m_epollFd = -1;
        }

        if (ownThread()) {
            unique_lock<mutex> lk(runThreadMutex());
            runThreadCond().wait(lk);
        }

        setStarted(false);
    }
}

}  // namespace bswi::event
