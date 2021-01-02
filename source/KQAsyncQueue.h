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

#pragma once

#include <mutex>
#include <queue>

#include "IAsyncQueue.h"
#include "KQTypes.h"

namespace bswi::event {

template<class T>
class KQAsyncQueue : public IAsyncQueue<T> {
public:
    explicit KQAsyncQueue(const std::string &name,
                          const std::function<bool(const T &data)> &callback,
                          IEventSource::Priority priority = IEventSource::Priority::Normal)
        : IAsyncQueue<T>(name, callback, priority)
    {
        auto eventCallback = [this, callback]() {
            bool status = true;

            while (status && !m_queue.empty()) {
                status = callback(m_queue.front());
                std::scoped_lock lk(m_mutex);
                m_queue.pop();
            }

            return status;
        };  // This is our event source dispatch function

        auto finalizeCallback = [this]() {
            if (m_keventDescriptor.kq != -1) {
                m_keventDescriptor.ev.flags = EV_DELETE;
                kevent(m_keventDescriptor.kq, &m_keventDescriptor.ev, 1, nullptr, 0, nullptr);
            }
        };

        auto eventTrigger = [this]() {
            int status = -1;

          if (m_keventDescriptor.kq != -1) {
              m_keventDescriptor.ev.flags = EV_ADD;
              m_keventDescriptor.ev.fflags = NOTE_TRIGGER;
              status = kevent(m_keventDescriptor.kq, &m_keventDescriptor.ev, 1, nullptr, 0, nullptr);
          }
          return (status >= 0);
        };

        IEventSource::m_dispatch = eventCallback;
        IEventSource::m_finalize = finalizeCallback;
        IEventSource::m_trigger = eventTrigger;

        m_keventDescriptor.kq = -1;
        m_keventDescriptor.fd = reinterpret_cast<uintptr_t>(this);
        m_keventDescriptor.enable = true;

        EV_SET(
            &m_keventDescriptor.ev, m_keventDescriptor.fd, EVFILT_USER, 0, NOTE_FFNOP, 0, nullptr);

        IEventSource::m_descriptor = &m_keventDescriptor;
    }

    auto push(const T &val) -> bool final
    {
        std::scoped_lock lk(m_mutex);
        m_queue.push(val);
        return IEventSource::trigger();
    }

private:
    int eventTrigger()
    {
        if (m_keventDescriptor.kq != -1) {
            m_keventDescriptor.ev.flags = EV_ADD;
            m_keventDescriptor.ev.fflags = NOTE_TRIGGER;
            return kevent(m_keventDescriptor.kq, &m_keventDescriptor.ev, 1, nullptr, 0, nullptr);
        }
        return -1;
    }

private:
    std::queue<T> m_queue;
    std::mutex m_mutex;
    KEventDescriptor m_keventDescriptor = {};
};

}  // namespace bswi::event
