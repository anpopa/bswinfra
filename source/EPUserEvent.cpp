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

#include "EPUserEvent.h"
#include "Exceptions.h"

#include <sys/eventfd.h>
#include <unistd.h>

#include <cstdlib>

using std::function;
using std::string;

namespace bswi::event
{

EPUserEvent::EPUserEvent(const string &name, const function<bool()> &callback, Priority priority)
: IUserEvent(name, callback, priority)
{
    lateSetup();
}

EPUserEvent::EPUserEvent(const string &name, Priority priority)
: IUserEvent(name, priority)
{
    lateSetup();
}

void EPUserEvent::lateSetup()
{
    setDispatch([this]() {
        uint64_t exp_cnt = 0;
        bool status = false;
        ssize_t sz;

        sz = read(m_epollDescriptor.fd, &exp_cnt, sizeof(exp_cnt));
        if (sz == sizeof(exp_cnt)) {
            int i = 1;

            do {
                if (m_callback != nullptr) {
                    status = m_callback();
                } else {
                    status = true;
                }
            } while ((i++ < exp_cnt) && status);
        }

        return status;
    }); // This is our event source dispatch function

    setFinalize([this]() {
        if (m_epollDescriptor.fd > 0) {
            close(m_epollDescriptor.fd);
            m_epollDescriptor.fd = -1;
        }
    });

    setTrigger([this]() {
        const uint64_t cnt = 1;
        ssize_t len;

        len = write(m_epollDescriptor.fd, &cnt, sizeof(cnt));
        if (len != static_cast<ssize_t>(sizeof(cnt))) {
            return false;
        }

        return true;
    });

    if ((m_epollDescriptor.fd = eventfd(0, 0)) < 0) {
        throw bswi::except::CreateDescriptor();
    }

    m_epollDescriptor.ev.data.fd = m_epollDescriptor.fd;
    m_epollDescriptor.ev.events = EPOLLIN;
    m_descriptor = std::make_any<EPollDescriptor *>(&m_epollDescriptor);
}

EPUserEvent::~EPUserEvent()
{
    if (m_epollDescriptor.fd > 0) {
        close(m_epollDescriptor.fd);
    }
}

} // namespace bswi::event
