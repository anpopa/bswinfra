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

#include <atomic>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "IEventSource.h"
#include "SafeList.h"

namespace bswi::event
{

class IEventLoop
{
public:
    explicit IEventLoop(std::string name, std::size_t poll_usec, bool ownThread = true)
    : m_pollInterval(poll_usec)
    , m_name(std::move(name))
    , m_ownThread(ownThread) {};

    bool isRunning() { return m_running; }

    void setRunning(bool state) { m_running = state; }

    [[nodiscard]] bool ownThread() const { return m_ownThread; }

    virtual int addSource(const std::shared_ptr<IEventSource> &source,
                          IEventSource::Priority priority)
        = 0;

    virtual int removeSource(const std::shared_ptr<IEventSource> &source) = 0;
    virtual int removeSource(const std::string &sourceName) = 0;
    virtual void triggerSource(const std::string &sourceName) = 0;
    virtual void start() = 0;
    virtual void stop() = 0;

    bswi::util::SafeList<std::shared_ptr<IEventSource>> &getNormalPriorityQueue()
    {
        return m_normalPriority;
    }
    bswi::util::SafeList<std::shared_ptr<IEventSource>> &getHighPriorityQueue()
    {
        return m_highPriority;
    }

public:
    const std::size_t m_max_events = 1024;
    std::size_t m_pollInterval;

protected:
    std::atomic<bool> m_running = false;
    std::string m_name;
    bool m_ownThread;

private:
    bswi::util::SafeList<std::shared_ptr<IEventSource>> m_normalPriority {"normalPriorityQueue"};
    bswi::util::SafeList<std::shared_ptr<IEventSource>> m_highPriority {"highPriorityQueue"};
};

} // namespace bswi::event
