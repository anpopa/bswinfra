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

#include "EPTimer.h"
#include "Exceptions.h"

#include <cstdlib>
#include <ctime>
#include <sys/timerfd.h>
#include <unistd.h>

using std::function;
using std::string;

namespace bswi::event {

EPTimer::EPTimer(const string &name, const function<bool()> &callback, Priority priority)
    : ITimer(name, callback, priority)
{
    auto timerCallback = [this, callback]() {
        uint64_t exp_cnt = 0;
        bool status = false;
        ssize_t sz;

        sz = read(m_epollDescriptor.fd, &exp_cnt, sizeof(exp_cnt));
        if (sz == sizeof(exp_cnt)) {
            status = callback();
        }

        if (!status) {
            stop();
        }

        return status;
    };  // This is our event source dispatch function

    auto finalizeCallback = [this]() {
        if (m_epollDescriptor.fd > 0) {
            close(m_epollDescriptor.fd);
            m_epollDescriptor.fd = -1;
        }
    };

    m_dispatch = timerCallback;
    m_finalize = finalizeCallback;

    if ((m_epollDescriptor.fd = timerfd_create(CLOCK_MONOTONIC, 0)) < 0) {
        throw bswi::except::CreateDescriptor();
    }

    m_epollDescriptor.ev.data.fd = m_epollDescriptor.fd;
    m_epollDescriptor.ev.events = EPOLLIN;
    m_descriptor = &m_epollDescriptor;
}

EPTimer::~EPTimer()
{
    if (m_epollDescriptor.fd > 0) {
        close(m_epollDescriptor.fd);
    }
}

auto EPTimer::start(uint64_t usec, bool repeat) -> int
{
    struct itimerspec period = {0};
    struct timespec now = {0};

    if (clock_gettime(CLOCK_MONOTONIC, &now) == -1) {
        return -1;
    }

    period.it_value.tv_sec = now.tv_sec + (usec / 1000000);
    period.it_value.tv_nsec = now.tv_nsec + (usec % 1000000 * 1000);

    if (repeat) {
        period.it_interval.tv_sec = static_cast<uint64_t>(usec / 1000000);
        period.it_interval.tv_nsec = static_cast<uint64_t>(usec % 1000000 * 1000);
    } else {
        period.it_interval.tv_sec = 0;
        period.it_interval.tv_nsec = 0;
    }

    if (timerfd_settime(m_epollDescriptor.fd, TFD_TIMER_ABSTIME, &period, nullptr) == -1) {
        return -1;
    }

    m_armed = true;

    return 0;
}

auto EPTimer::stop() -> int
{
    struct itimerspec period = {0};

    if (!m_armed) {
        return 0;
    }

    period.it_value.tv_sec = 0;
    period.it_value.tv_nsec = 0;
    period.it_interval.tv_sec = 0;
    period.it_interval.tv_nsec = 0;

    if (timerfd_settime(m_epollDescriptor.fd, TFD_TIMER_ABSTIME, &period, nullptr) == -1) {
        return -1;
    }

    m_armed = false;

    return 0;
}

}  // namespace bswi::event
