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

namespace bswi::event
{

class IEventSource
{
public:
    enum class Priority { Normal, High };

public:
    const std::string &getName() { return m_name; }
    void setName(const std::string &name) { m_name = name; }

    Priority getPriority() { return m_priority; }

    void setPriority(Priority priority) { m_priority = priority; }

    std::any getDescriptor() { return m_descriptor; }

    void setReady(bool state) { m_ready = state; }

    [[nodiscard]] bool isReady() const { return m_ready; }

    void setPolled(bool state) { m_polled = state; }

    [[nodiscard]] bool isPolled() const { return m_polled; }

    bool prepare()
    {
        if (m_prepare != nullptr) {
            return m_prepare();
        }
        return true;
    }

    bool check(int events)
    {
        if (m_check != nullptr) {
            return m_check(events);
        }
        return true;
    }

    bool dispatch()
    {
        if (m_dispatch != nullptr) {
            return m_dispatch();
        }
        return false;
    }

    void finalize()
    {
        if (m_finalize != nullptr) {
            m_finalize();
        }
    }

    bool trigger()
    {
        if (m_trigger != nullptr) {
            return m_trigger();
        }
        return false;
    }

protected:
    [[maybe_unused]] void setPrepare(const std::function<bool()> &callback)
    {
        m_prepare = callback;
    }

    [[maybe_unused]] void setCheck(const std::function<bool(int)> &callback) { m_check = callback; }

    [[maybe_unused]] void setDispatch(const std::function<bool()> &callback)
    {
        m_dispatch = callback;
    }

    [[maybe_unused]] void setFinalize(const std::function<void()> &callback)
    {
        m_finalize = callback;
    }

    [[maybe_unused]] void setTrigger(const std::function<bool()> &callback)
    {
        m_trigger = callback;
    }

protected:
    Priority m_priority = Priority::Normal;
    std::string m_name = "noname";
    std::any m_descriptor;
    bool m_ready = false;  // Will only be updated on event loop
    bool m_polled = false; // Will only be updated on event loop

private:
    std::function<bool()> m_prepare = nullptr;         // Called before event sources are polled
    std::function<bool(int events)> m_check = nullptr; // Called after events sources are polled
    std::function<bool()> m_dispatch = nullptr;        // Called to dispatch the event source
    std::function<void()> m_finalize = nullptr;        // Called after event source is destroyed
    std::function<bool()> m_trigger = nullptr;         // Use to trigger event source explicitly
};

} // namespace bswi::event
