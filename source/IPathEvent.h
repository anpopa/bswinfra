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

class IPathEvent : public IEventSource {
public:
    typedef struct _Events {
        static const unsigned Access = 0x00000001;
        static const unsigned Attrib = 0x00000002;
        static const unsigned Close = 0x00000004;
        static const unsigned CloseWrite = 0x00000008;
        static const unsigned CloseNoWrite = 0x00000010;
        static const unsigned Create = 0x00000020;
        static const unsigned Delete = 0x00000040;
        static const unsigned DeleteSelf = 0x00000080;
        static const unsigned DontFollow = 0x00000100;
        static const unsigned ExclUnlink = 0x00000200;
        static const unsigned MaskAdd = 0x00000400;
        static const unsigned Modify = 0x00000800;
        static const unsigned Move = 0x00001000;
        static const unsigned MoveSelf = 0x00002000;
        static const unsigned MovedFrom = 0x00004000;
        static const unsigned MovedTo = 0x00008000;
        static const unsigned OneShot = 0x00010000;
        static const unsigned OnlyDir = 0x00020000;
        static const unsigned Open = 0x00040000;
    } Events;

    typedef struct _Flags {
        static const unsigned NonBlock = 0x00000001;
        static const unsigned CloseExec = 0x00000002;
    } Flags;

    explicit IPathEvent(
        const std::string &name,
        const std::function<bool(const std::string &path, unsigned eventMask)> & /* callback */,
        unsigned /* flags */,
        Priority priority = Priority::Normal)
    {
        m_name = name;
        m_priority = priority;
        m_prepare = []() { return true; };
        m_check = []() { return true; };
    }

    virtual auto addWatch(const std::string &path, unsigned eventMask) -> int = 0;
    virtual auto remWatch(const std::string &path) -> int = 0;
};

}  // namespace bswi::event
