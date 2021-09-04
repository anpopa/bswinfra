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

#include <functional>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>

namespace bswi::util
{

template <class T>
class SafeList
{
public:
    explicit SafeList(const std::string &name)
    : m_name(name) {};

public:
    void append(const T &entry)
    {
        std::scoped_lock lk(m_mutex);
        m_add.insert(entry);
    }
    void remove(const T &entry)
    {
        std::scoped_lock lk(m_mutex);
        m_rem.insert(entry);
    }
    void commit()
    {
        std::scoped_lock lk(m_mutex);
        if (m_add.size() > 0) {
            for (const T &entry : m_add) {
                auto it = find(m_queue.begin(), m_queue.end(), entry);
                if (it == m_queue.end()) {
                    m_queue.emplace_back(entry);
                }
            }
            m_add.clear();
        }
        if (m_rem.size() > 0) {
            for (const T &entry : m_rem) {
                auto it = find(m_queue.begin(), m_queue.end(), entry);
                if (it != m_queue.end()) {
                    m_queue.erase(it);
                }
            }
            m_rem.clear();
        }
    }
    void foreach (const std::function<void(const T &)> &cb)
    {
        for (const T &entry : m_queue) {
            cb(entry);
        }
    }
    auto getName() -> const std::string & { return m_name; }

private:
    std::string m_name;
    std::set<T> m_add;
    std::set<T> m_rem;
    std::vector<T> m_queue;
    std::mutex m_mutex;
};

} // namespace bswi::util
