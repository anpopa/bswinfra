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

#include "IEventSource.h"

namespace bswi::event {

class IPollable : public IEventSource {
public:
    typedef enum Events {
        Level = 0x00000001,
        Edge = 0x00000002,
        OneShot = 0x00000004,
        Wakeup = 0x00000008
    } Events;

    explicit IPollable(const std::string &name)
    {
        m_name = name;
    }

    IPollable(const std::string &name,
              const std::function<bool()> &callback,
              int fd,
              int events,
              Priority priority = Priority::Normal)
    {
        m_name = name;
        m_fd = fd;
        m_events = events;
        m_priority = priority;
        m_dispatch = callback;
        m_prepare = []() { return true; };
        m_check = [](int) { return true; };
    }

    virtual void lateSetup(const std::function<bool()> &callback,
                            int fd,
                            int events,
                            Priority priority)
    {
        m_fd = fd;
        m_events = events;
        m_priority = priority;
        m_dispatch = callback;
        m_prepare = []() { return true; };
        m_check = [](int) { return true; };
    }

    [[maybe_unused]] void setPrepare(std::function<bool()> &callback)
    {
        m_prepare = callback;
    }

    [[maybe_unused]] void setCheck(std::function<bool(int)> &callback)
    {
        m_check = callback;
    }

    [[maybe_unused]] void setFinalize(std::function<void()> &callback)
    {
        m_finalize = callback;
    }

public:
    IPollable() = delete;

protected:
    int m_fd{};
    int m_events{};
};

}  // namespace bswi::event
