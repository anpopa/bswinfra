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

#include "KQTimer.h"

namespace bswi::event
{

using std::function;
using std::string;

KQTimer::KQTimer(const string &name, const function<bool()> &callback, Priority priority)
: ITimer(name, callback, priority)
{
    m_keventDescriptor.kq = -1;
    m_keventDescriptor.fd = reinterpret_cast<uintptr_t>(this);
    m_keventDescriptor.enable = false;

    EV_SET(&m_keventDescriptor.ev, m_keventDescriptor.fd, EVFILT_TIMER, 0, 0, 0, nullptr);
    m_descriptor = std::make_any<KEventDescriptor *>(&m_keventDescriptor);
}

KQTimer::~KQTimer()
{
    stop();
}

auto KQTimer::start(uint64_t usec, bool repeat) -> int
{
    int status = 0;

    m_keventDescriptor.ev.data = usec;
    m_keventDescriptor.ev.fflags = NOTE_USECONDS;

    if (!repeat) {
        m_keventDescriptor.ev.fflags |= EV_ONESHOT;
    }

    if (m_keventDescriptor.kq != -1) {
        m_keventDescriptor.ev.flags = EV_ADD | EV_CLEAR;
        status = kevent(m_keventDescriptor.kq, &m_keventDescriptor.ev, 1, nullptr, 0, nullptr);
    } else {
        // We let event loop to start the timer when added
        m_keventDescriptor.enable = true;
    }

    if (status >= 0) {
        m_armed = true;
    }

    return status;
}

auto KQTimer::stop() -> int
{
    int status = 0;

    if (!m_armed) {
        return 0;
    }

    if (m_keventDescriptor.kq != -1) {
        m_keventDescriptor.ev.flags = EV_DELETE;
        status = kevent(m_keventDescriptor.kq, &m_keventDescriptor.ev, 1, nullptr, 0, nullptr);
    }

    m_armed = false;

    return status;
}

} // namespace bswi::event
