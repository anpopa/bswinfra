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

#include <condition_variable>
#include <mutex>

#include "IEventLoop.h"

namespace bswi::event {

class EPEventLoop : public IEventLoop {
public:
    explicit EPEventLoop(const std::string &name, std::size_t poll_usec, bool own_thread = true);
    ~EPEventLoop();

    int addSource(std::shared_ptr<IEventSource> source,
                  IEventSource::Priority priority = IEventSource::Priority::Normal) final;

    int removeSource(std::shared_ptr<IEventSource> source) final;
    int removeSource(const std::string &sourceName) final;
    void triggerSource(const std::string &sourceName);
    void start() final;
    void stop() final;

public:
    void setStarted(bool state)
    {
        m_started = state;
    }

    bool isStarted()
    {
        return m_started;
    }

    int getEpollFD()
    {
        return m_epollFd;
    }

    std::condition_variable &runThreadCond()
    {
        return m_runThreadCond;
    }

    std::mutex &runThreadMutex()
    {
        return m_runThreadMutex;
    }

private:
    std::condition_variable m_runThreadCond;
    std::mutex m_runThreadMutex;
    std::mutex m_hpQueueMutex;
    std::mutex m_npQueueMutex;
    std::atomic<bool> m_started = false;
    int m_epollFd = -1;
};

}  // namespace bswi::event
