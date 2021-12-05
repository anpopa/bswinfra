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

#include "Logger.h"
#ifdef WITH_SYSLOG
#include <syslog.h>
#endif
#ifdef WITH_JOURNALD
#include <systemd/sd-journal.h>
#endif

#include <iostream>

using std::string;

namespace bswi::log
{

Logger *Logger::instance = nullptr;
string Logger::m_appId;

void printConsole(Logger::Message::Type type, const string &appId, const string &pld)
{
    string level;

    switch (type) {
    case Logger::Message::Type::Verbose:
        level = "Verbose";
        break;
    case Logger::Message::Type::Debug:
        level = "Debug  ";
        break;
    case Logger::Message::Type::Info:
        level = "Info   ";
        break;
    case Logger::Message::Type::Notice:
        level = "Notice ";
        break;
    case Logger::Message::Type::Warn:
        level = "Warning";
        break;
    case Logger::Message::Type::Error:
        level = "Error  ";
        break;
    case Logger::Message::Type::Fatal:
        level = "Fatal  ";
        break;
    }

    std::cout << appId << "|" << level << "\t| " << pld << '\n';
}

#ifdef WITH_SYSLOG
void printSyslog(Logger::Message::Type type, const string &, const string &pld)
{
    int level = LOG_INFO;

    switch (type) {
    case Logger::Message::Type::Verbose:
    case Logger::Message::Type::Debug:
        level = LOG_DEBUG;
        break;
    case Logger::Message::Type::Info:
        level = LOG_INFO;
        break;
    case Logger::Message::Type::Notice:
        level = LOG_NOTICE;
        break;
    case Logger::Message::Type::Warn:
        level = LOG_WARNING;
        break;
    case Logger::Message::Type::Error:
        level = LOG_ERR;
        break;
    case Logger::Message::Type::Fatal:
        level = LOG_ALERT;
        break;
    }

    syslog(level, "%s", pld.c_str());
}
#endif
#ifdef WITH_JOURNALD
void printJournald(Logger::Message::Type type, const string &, const string &pld)
{
    int level = LOG_INFO;

    switch (type) {
    case Logger::Message::Type::Verbose:
    case Logger::Message::Type::Debug:
        level = LOG_DEBUG;
        break;
    case Logger::Message::Type::Info:
        level = LOG_INFO;
        break;
    case Logger::Message::Type::Notice:
        level = LOG_NOTICE;
        break;
    case Logger::Message::Type::Warn:
        level = LOG_WARNING;
        break;
    case Logger::Message::Type::Error:
        level = LOG_ERR;
        break;
    case Logger::Message::Type::Fatal:
        level = LOG_ALERT;
        break;
    }

    sd_journal_print(level, "%s", pld.c_str());
}
#endif

void Logger::Message::print()
{
#ifdef WITH_SYSLOG
    printSyslog(m_type, m_appId, m_stream.str());
#elif WITH_JOURNALD
    printJournald(m_type, m_appId, m_stream.str());
#else
    printConsole(m_type, m_appId, m_stream.str());
#endif
}

void Logger::registerApplication(const string &appId, const string & /*description*/)
{
    m_appId = appId;
#ifdef WITH_SYSLOG
    openlog(appId.c_str(), LOG_PID, LOG_USER);
#else
    logInfo() << "Logging open for " + appId;
#endif
}

Logger::~Logger()
{
    logInfo() << "Logging closed for " + m_appId;
}

} // namespace bswi::log
