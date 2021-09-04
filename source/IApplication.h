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

#include <any>
#include <functional>
#include <string>

#include "EventLoop.h"
#include "Logger.h"

using namespace bswi::event;
using namespace bswi::log;

namespace bswi::app
{

class IApplication
{
public:
    explicit IApplication(const std::string &name, const std::string &description)
    {
        Logger::getInstance()->registerApplication(name, description);
        m_mainEventLoop = std::make_unique<EventLoop>(name, 1000, false);
    }
    virtual ~IApplication() { m_mainEventLoop.reset(); }

    void addEventSource(const std::shared_ptr<IEventSource> &source,
                        IEventSource::Priority priority = IEventSource::Priority::Normal)
    {
        m_mainEventLoop->addSource(source, priority);
    }

    auto remEventSource(const std::string &sourceName) -> int
    {
        return m_mainEventLoop->removeSource(sourceName);
    }

    auto remEventSource(const std::shared_ptr<IEventSource> &source) -> int
    {
        return m_mainEventLoop->removeSource(source);
    }

    virtual void run()
    {
        if (m_running) {
            return;
        }

        m_running = true;
        m_mainEventLoop->start();
        m_running = false;
    }

    virtual void stop() = 0;

public:
    IApplication(IApplication const &) = delete;
    void operator=(IApplication const &) = delete;

protected:
    std::unique_ptr<EventLoop> m_mainEventLoop = nullptr;
    std::atomic<bool> m_running = false;
};

} // namespace bswi::app
