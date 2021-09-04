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

#include "KQUserEvent.h"

using std::function;
using std::string;

namespace bswi::event
{

KQUserEvent::KQUserEvent(const string &name, const function<bool()> &callback, Priority priority)
: IUserEvent(name, callback, priority)
{
    lateSetup();
}

KQUserEvent::KQUserEvent(const string &name, Priority priority)
: IUserEvent(name, priority)
{
    lateSetup();
}

void KQUserEvent::lateSetup()
{
    setDispatch([this]() {
        if (m_callback != nullptr) {
            return m_callback();
        }
        return true;
    });

    setFinalize([this]() {
        if (m_keventDescriptor.kq != -1) {
            m_keventDescriptor.ev.flags = EV_DELETE;
            kevent(m_keventDescriptor.kq, &m_keventDescriptor.ev, 1, nullptr, 0, nullptr);
        }
    });

    setTrigger([this]() {
        int status = -1;

        if (m_keventDescriptor.kq != -1) {
            m_keventDescriptor.ev.flags = EV_ADD;
            m_keventDescriptor.ev.fflags = NOTE_TRIGGER;
            status = kevent(m_keventDescriptor.kq, &m_keventDescriptor.ev, 1, nullptr, 0, nullptr);
        }

        return (status >= 0);
    });

    m_keventDescriptor.kq = -1;
    m_keventDescriptor.fd = reinterpret_cast<uintptr_t>(this);
    m_keventDescriptor.enable = true;

    EV_SET(&m_keventDescriptor.ev, m_keventDescriptor.fd, EVFILT_USER, 0, NOTE_FFNOP, 0, nullptr);
    m_descriptor = std::make_any<KEventDescriptor *>(&m_keventDescriptor);
}

} // namespace bswi::event
