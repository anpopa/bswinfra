/*-
 * SPDX-License-Identifier: MIT
 *-
 * @date      2021-2025
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     BSWInfra Logger Class
 * @details   Logger class with build time backend selection
 *-
 */

#pragma once

#include <optional>
#include <sstream>
#include <string>

namespace bswi::log
{

class Logger
{
public:
  static auto getInstance() noexcept -> Logger *
  {
    return (!instance) ? instance = new Logger : instance;
  }

  struct Message {
    enum class Type { Verbose, Debug, Info, Notice, Warn, Error, Fatal };

    // The stream is created only if the message will be printed
    explicit Message(Type type)
    : m_type(type)
    {
      if (type >= Logger::getLogLevel()) {
        m_stream.emplace();
      }
    };

    Message(Message const &) = delete;
    auto operator=(Message const &) -> Message & = delete;
    Message(Message &&) = delete;
    auto operator=(Message &&) -> Message & = delete;
    ~Message() { print(); }

    template <class T>
    auto operator<<(const T &val) -> Message &
    {
      if (m_stream) {
        *m_stream << val;
      }
      return *this;
    }

    auto operator<<(const char *val) -> Message &
    {
      if (m_stream) {
        *m_stream << val;
      }
      return *this;
    }

    auto operator<<(char *val) -> Message & { return operator<<(const_cast<const char *>(val)); }

    void print();

  private:
    const Type m_type{Type::Info};
    std::optional<std::ostringstream> m_stream;
    friend class Logger;
  };

  static auto verbose() -> Message { return Message{Message::Type::Verbose}; }

  static auto debug() -> Message { return Message{Message::Type::Debug}; }

  static auto info() -> Message { return Message{Message::Type::Info}; }

  static auto notice() -> Message { return Message{Message::Type::Notice}; }

  static auto warn() -> Message { return Message{Message::Type::Warn}; }

  static auto error() -> Message { return Message{Message::Type::Error}; }

  static auto fatal() -> Message { return Message{Message::Type::Fatal}; }

  static void registerApplication(const std::string &appId, const std::string &description);
  static void setLogLevel(const Message::Type level) { m_level = level; };
  static inline auto getLogLevel() -> Message::Type { return m_level; };

public:
  Logger(Logger const &) = delete;
  auto operator=(Logger const &) -> Logger & = delete;
  Logger(Logger &&) = delete;
  auto operator=(Logger &&) -> Logger & = delete;

private:
  Logger() noexcept = default;
  ~Logger() = default;

private:
  static Logger *instance;
  static std::string m_appId;
  static Message::Type m_level;
};
} // namespace bswi::log

#define logVerbose() ::bswi::log::Logger::verbose()
#define logDebug() ::bswi::log::Logger::debug()
#define logInfo() ::bswi::log::Logger::info()
#define logNotice() ::bswi::log::Logger::notice()
#define logWarn() ::bswi::log::Logger::warn()
#define logError() ::bswi::log::Logger::error()
#define logFatal() ::bswi::log::Logger::fatal()
