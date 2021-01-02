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

#include "EPTypes.h"
#include "Exceptions.h"
#include "IAsyncQueue.h"

#include <cstdlib>
#include <mutex>
#include <queue>
#include <sys/eventfd.h>
#include <unistd.h>

namespace bswi::event {

template<class T>
class EPAsyncQueue : public IAsyncQueue<T> {
public:
    explicit EPAsyncQueue(const std::string &name,
                          const std::function<bool(const T &data)> &callback,
                          IEventSource::Priority priority = IEventSource::Priority::Normal)
        : IAsyncQueue<T>(name, callback, priority)
    {
        auto eventCallback = [this, callback]() {
            uint64_t exp_cnt = 0;
            bool status = false;
            ssize_t sz;

            sz = read(m_epollDescriptor.fd, &exp_cnt, sizeof(exp_cnt));
            if (sz == sizeof(exp_cnt)) {
                int i = 1;

                do {
                    status = callback(m_queue.front());
                    std::scoped_lock lk(m_mutex);
                    m_queue.pop();
                } while ((i++ < exp_cnt) && status);
            }

            return status;
        };  // This is our event source dispatch function

        auto finalizeCallback = [this]() {
            if (m_epollDescriptor.fd > 0) {
                close(m_epollDescriptor.fd);
                m_epollDescriptor.fd = -1;
            }
        };

        auto eventTrigger = [this]() {
          const uint64_t cnt = 1;
          ssize_t len;

          len = write(m_epollDescriptor.fd, &cnt, sizeof(cnt));
          if (len != static_cast<ssize_t>(sizeof(cnt))) {
              return false;
          }

          return true;
        };

        IEventSource::m_dispatch = eventCallback;
        IEventSource::m_finalize = finalizeCallback;
        IEventSource::m_trigger = eventTrigger;

        if ((m_epollDescriptor.fd = eventfd(0, 0)) < 0) {
            throw bswi::except::CreateDescriptor();
        }

        m_epollDescriptor.ev.data.fd = m_epollDescriptor.fd;
        m_epollDescriptor.ev.events = EPOLLIN;
        IEventSource::m_descriptor = &m_epollDescriptor;
    }

    ~EPAsyncQueue()
    {
        if (m_epollDescriptor.fd > 0) {
            close(m_epollDescriptor.fd);
        }
    }

    auto push(const T &val) -> bool final
    {
        std::scoped_lock lk(m_mutex);
        m_queue.push(val);
        return IEventSource::trigger();
    }

private:
    std::queue<T> m_queue;
    std::mutex m_mutex;
    EPollDescriptor m_epollDescriptor = {};
};

}  // namespace bswi::event
