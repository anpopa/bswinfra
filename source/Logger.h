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

#include <sstream>
#include <string>

namespace bswi::log {

class Logger {
public:
    static Logger *getInstance() noexcept
    {
        return (!instance) ? instance = new Logger : instance;
    }

    struct Message {
        enum class Type { Verbose, Debug, Info, Warn, Error, Fatal };

        explicit Message(Type type) : m_type(type){};

        ~Message()
        {
            print();
        }

        template<class T>
        Message &operator<<(const T &val)
        {
            m_stream << val;
            return *this;
        }

        Message &operator<<(const char *val)
        {
            m_stream << val;
            return *this;
        }

        Message &operator<<(char *val)
        {
            return operator<<(const_cast<const char *>(val));
        }

        void print(void);

    private:
        const Type m_type{Type::Info};
        std::stringstream m_stream;

        friend class Logger;
    };

    static Message verbose()
    {
        return Message{Message::Type::Verbose};
    }

    static Message debug()
    {
        return Message{Message::Type::Debug};
    }

    static Message info()
    {
        return Message{Message::Type::Info};
    }

    static Message warn()
    {
        return Message{Message::Type::Warn};
    }

    static Message error()
    {
        return Message{Message::Type::Error};
    }

    static Message fatal()
    {
        return Message{Message::Type::Fatal};
    }

    static void registerApplication(const std::string &appId, const std::string &description);

public:
    Logger(Logger const &) = delete;
    void operator=(Logger const &) = delete;

private:
    Logger() noexcept = default;
    ~Logger();

private:
    static Logger *instance;
    static std::string m_appId;
};

}  // namespace bswi::log

#define logVerbose() ::bswi::log::Logger::verbose()
#define logDebug() ::bswi::log::Logger::debug()
#define logInfo() ::bswi::log::Logger::info()
#define logWarn() ::bswi::log::Logger::warn()
#define logError() ::bswi::log::Logger::error()
#define logFatal() ::bswi::log::Logger::fatal()
