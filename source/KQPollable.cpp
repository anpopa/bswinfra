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

#include "KQPollable.h"

#include <unistd.h>

#include <cstdlib>

using std::function;
using std::string;

namespace bswi::event {

auto pollableEventsToKqEvents(int events) -> int
{
    int keventEvents = 0;

    if ((events & IPollable::Events::Level) == IPollable::Events::Level) {
        keventEvents |= EVFILT_READ;
    }

    return keventEvents;
}

KQPollable::KQPollable(const string &name,
                       const function<bool()> &callback,
                       int fd,
                       int events,
                       Priority priority)
    : IPollable(name, callback, fd, events, priority)
{
    m_keventDescriptor.fd = m_fd;
    m_keventDescriptor.kq = -1;
    m_keventDescriptor.enable = true;

    EV_SET(&m_keventDescriptor.ev,
           m_keventDescriptor.fd,
           pollableEventsToKqEvents(m_events),
           0,
           0,
           0,
           nullptr);

    m_descriptor = &m_keventDescriptor;
}

void KQPollable::lateSetup(const std::function<bool()> &callback,
                            int fd,
                            int events,
                            Priority priority)
{
    m_fd = fd;
    m_events = events;
    m_priority = priority;
    m_dispatch = callback;

    m_keventDescriptor.fd = m_fd;
    m_keventDescriptor.kq = -1;
    m_keventDescriptor.enable = true;

    EV_SET(&m_keventDescriptor.ev,
           m_keventDescriptor.fd,
           pollableEventsToKqEvents(m_events),
           0,
           0,
           0,
           nullptr);

    m_descriptor = &m_keventDescriptor;
}

}  // namespace bswi::event
