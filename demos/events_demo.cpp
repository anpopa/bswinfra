/*-
 * SPDX-License-Identifier: MIT
 *-
 * @date      2021-2025
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     Events demo application
 * @details   Chain BSWI event classes in a small application
 *-
 */

#include "Application.h"

#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <getopt.h>
#include <iostream>
#include <memory>

using namespace bswi::app;

static void terminate(int signum)
{
  logInfo() << "Received signal " << signum;
  exit(EXIT_SUCCESS);
}

auto main(int argc, char **argv) -> int
{
  int c;
  bool help = false;
  const char *msg = nullptr;
  int long_index = 0;

  struct option longopts[] = {{"message", required_argument, nullptr, 'c'},
                              {"help", no_argument, nullptr, 'h'},
                              {nullptr, 0, nullptr, 0}};

  while ((c = getopt_long(argc, argv, "m:h", longopts, &long_index)) != -1) {
    switch (c) {
    case 'm':
      msg = optarg;
      break;
    case 'h':
      help = true;
      break;
    default:
      break;
    }
  }

  if (msg == nullptr) {
    help = true;
  }

  if (help) {
    std::cout << "events_demo: A simple event loop demo\n\n";
    std::cout << "Usage: events_demo [OPTIONS] \n\n";
    std::cout << "  General:\n";
    std::cout << "     --message, -m      <string> Message string\n";
    std::cout << "  Help:\n";
    std::cout << "     --help, -h                  Print this help\n\n";

    exit(EXIT_SUCCESS);
  }

  signal(SIGINT, terminate);
  signal(SIGTERM, terminate);

  auto asyncQueue =
      std::make_shared<AsyncQueue<std::string>>("AsyncQueue", [](const std::string &str) -> bool {
        logInfo() << "Processing async: " << str;
        return true;
      });

  const unsigned flags = IPathEvent::Flags::NonBlock;

  auto pathEvent = std::make_shared<PathEvent>(
      "NewInTMP",
      [](const std::string &path, int events) -> bool {
        logInfo() << "FS event for: " << path << " Events:" << events;
        return true;
      },
      flags);

  pathEvent->addWatch("/tmp/test.txt", IPathEvent::Events::Modify);

  auto event = std::make_shared<UserEvent>("UserEvent", [msg, asyncQueue]() -> bool {
    std::filesystem::path demoFile("/tmp/demo1.txt");

    logInfo() << "User event triggered " << msg;
    asyncQueue->push(msg);

    if (std::filesystem::exists(demoFile)) {
      std::filesystem::remove(demoFile);
    }

    return true;
  });

  auto timer = std::make_shared<Timer>("TimerExample", [msg, event]() -> auto {
    logInfo() << "Timer ticked " << msg;
    return event->trigger();
  });

  timer->start(3000000, true);

  App()->addEventSource(timer);
  App()->addEventSource(pathEvent);
  App()->addEventSource(asyncQueue);
  App()->addEventSource(event, IEventSource::Priority::High);

  App()->run();

  return EXIT_SUCCESS;
}
