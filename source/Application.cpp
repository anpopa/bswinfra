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

#include "Application.h"

#include "Exceptions.h"
#include <utility>

using std::shared_ptr;
using std::string;

namespace bswi::app {

Application *Application::instance = nullptr;

Application::Application(const string &name, const string &description)
{
    if (Application::instance != nullptr) {
        throw bswi::except::SingleInstance();
    }

    Logger::getInstance()->registerApplication(name, description);
    m_mainEventLoop = new EventLoop(name, 1000, false);

    instance = this;
}

void Application::addEventSource(shared_ptr<IEventSource> source, IEventSource::Priority priority)
{
    m_mainEventLoop->addSource(std::move(source), priority);
}

auto Application::remEventSource(const string &sourceName) -> int
{
    return m_mainEventLoop->removeSource(sourceName);
}

void Application::run()
{
    if (m_running) {
        return;
    }

    m_running = true;
    m_mainEventLoop->start();
    m_running = false;
}

}  // namespace bswi::app
