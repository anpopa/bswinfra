/*-
 * SPDX-License-Identifier: MIT
 *-
 * @date      2026
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     GTestEventLoop Class
 * @details   Unit tests for EventLoop, AsyncQueue and Timer classes
 *-
 */

#include "AsyncQueue.h"
#include "EventLoop.h"
#include "PathEvent.h"
#include "Pollable.h"
#include "Timer.h"
#include "UserEvent.h"
#include "gtest/gtest.h"

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <sys/socket.h>
#include <thread>
#include <unistd.h>
#include <vector>

using namespace bswi::event;

class TestPollable : public Pollable
{
public:
  TestPollable(int fd, const std::function<bool()> &dispatch, int &finalizeCount)
  : Pollable("TestPollable")
  {
    lateSetup(dispatch, fd, IPollable::Events::Level, IEventSource::Priority::Normal);
    setFinalize([&finalizeCount]() { finalizeCount++; });
  }
};

class GTestEventLoop : public ::testing::Test
{
protected:
  void SetUp() override { ASSERT_EQ(socketpair(AF_UNIX, SOCK_STREAM, 0, m_sockets), 0); }
  void TearDown() override
  {
    close(m_sockets[0]);
    close(m_sockets[1]);
  }

protected:
  EventLoop m_loop{"TestLoop", 1000, false};
  int m_sockets[2]{};
};

TEST_F(GTestEventLoop, StopBeforeStart)
{
  m_loop.stop();
  m_loop.start(); // Must return
  EXPECT_FALSE(m_loop.isRunning());
}

TEST_F(GTestEventLoop, StopFromOtherThreadIsImmediate)
{
  std::thread worker([this]() { m_loop.start(); });
  std::this_thread::sleep_for(std::chrono::milliseconds(20));

  const auto begin = std::chrono::steady_clock::now();
  m_loop.stop();
  worker.join();
  EXPECT_LT(std::chrono::steady_clock::now() - begin, std::chrono::milliseconds(500));
}

TEST_F(GTestEventLoop, QueueKeepsOrderAndHandlesReentrantPush)
{
  std::vector<int> values;
  std::shared_ptr<AsyncQueue<int>> queue;
  queue = std::make_shared<AsyncQueue<int>>("Queue", [&](const int &val) {
    values.push_back(val);
    if (val == 2) {
      queue->push(4);
    }
    if (val == 4) {
      m_loop.stop();
    }
    return true;
  });

  queue->push(1); // Before the queue is registered
  m_loop.addSource(queue, IEventSource::Priority::Normal);
  queue->push(2);
  queue->push(3);
  m_loop.start();

  EXPECT_EQ(values, (std::vector<int>{1, 2, 3, 4}));
  m_loop.removeSource(queue);
  EXPECT_FALSE(queue->push(5));
  m_loop.clear();
}

TEST_F(GTestEventLoop, RemovedSourceIsFinalizedOnceAndNotDispatched)
{
  int finalized[2] = {0, 0};
  int dispatched = 0;
  std::shared_ptr<TestPollable> first, second;

  // Both are ready in the same iteration and the one dispatched first removes the other
  first = std::make_shared<TestPollable>(
      m_sockets[0],
      [&]() {
        dispatched++;
        m_loop.removeSource(second);
        m_loop.stop();
        return false;
      },
      finalized[0]);
  second = std::make_shared<TestPollable>(
      m_sockets[1],
      [&]() {
        dispatched++;
        m_loop.removeSource(first);
        m_loop.stop();
        return false;
      },
      finalized[1]);

  EXPECT_EQ(write(m_sockets[0], "x", 1), 1);
  EXPECT_EQ(write(m_sockets[1], "x", 1), 1);
  m_loop.addSource(first, IEventSource::Priority::Normal);
  m_loop.addSource(second, IEventSource::Priority::Normal);
  m_loop.start();

  EXPECT_EQ(dispatched, 1);
  EXPECT_EQ(finalized[0], 1);
  EXPECT_EQ(finalized[1], 1);
  EXPECT_EQ(m_loop.removeSource(first), -1);
  EXPECT_EQ(finalized[0], 1);
}

TEST_F(GTestEventLoop, ClearDropsReferences)
{
  auto queue = std::make_shared<AsyncQueue<int>>("Queue", [](const int &) { return true; });
  m_loop.addSource(queue, IEventSource::Priority::Normal);
  EXPECT_EQ(queue.use_count(), 2);
  m_loop.clear();
  EXPECT_EQ(queue.use_count(), 1);
}

TEST_F(GTestEventLoop, TimerWithSubsecondInterval)
{
  // With an absolute expiration time this failed depending on the current time
  for (int i = 0; i < 20; i++) {
    Timer timer("Timer", []() { return false; });
    EXPECT_EQ(timer.start(999999, false), 0);
    std::this_thread::sleep_for(std::chrono::milliseconds(5));
  }

  int count = 0;
  auto timer = std::make_shared<Timer>("Timer", [&]() {
    if (++count == 3) {
      m_loop.stop();
      return false;
    }
    return true;
  });
  EXPECT_EQ(timer->start(10000, true), 0);
  m_loop.addSource(timer, IEventSource::Priority::Normal);
  m_loop.start();
  EXPECT_EQ(count, 3);
}

TEST_F(GTestEventLoop, OneShotTimerExpiresOnce)
{
  int expired[2] = {0, 0};
  auto oneShot = std::make_shared<Timer>("OneShot", [&]() {
    expired[0]++;
    return true;
  });
  auto zero = std::make_shared<Timer>("Zero", [&]() {
    expired[1]++;
    return true;
  });
  auto end = std::make_shared<Timer>("End", [&]() {
    m_loop.stop();
    return false;
  });

  EXPECT_EQ(oneShot->start(5000, false), 0); // Before the timer is registered
  m_loop.addSource(oneShot, IEventSource::Priority::Normal);
  m_loop.addSource(zero, IEventSource::Priority::Normal);
  EXPECT_EQ(zero->start(0, true), 0);
  m_loop.addSource(end, IEventSource::Priority::Normal);
  EXPECT_EQ(end->start(100000, false), 0);
  m_loop.start();

  EXPECT_EQ(expired[0], 1);
  EXPECT_EQ(expired[1], 1);
  EXPECT_EQ(oneShot->stop(), 0);

  // Start again after it expired
  EXPECT_EQ(oneShot->start(5000, false), 0);
  m_loop.addSource(end = std::make_shared<Timer>("End",
                                                 [&]() {
                                                   m_loop.stop();
                                                   return false;
                                                 }),
                   IEventSource::Priority::Normal);
  EXPECT_EQ(end->start(50000, false), 0);
  m_loop.start();
  EXPECT_EQ(expired[0], 2);
  m_loop.clear();
}

TEST_F(GTestEventLoop, StoppedOrRestartedTimerIsNotDispatched)
{
  int stoppedCount = 0;
  int restartedCount = 0;
  auto stopped = std::make_shared<Timer>("Stopped", [&]() {
    stoppedCount++;
    return true;
  });
  auto restarted = std::make_shared<Timer>("Restarted", [&]() {
    restartedCount++;
    return true;
  });
  auto first = std::make_shared<Timer>("First", [&]() {
    stopped->stop();
    restarted->start(10000000, false);
    return false;
  });
  auto end = std::make_shared<Timer>("End", [&]() {
    m_loop.stop();
    return false;
  });

  m_loop.addSource(stopped, IEventSource::Priority::Normal);
  m_loop.addSource(restarted, IEventSource::Priority::Normal);
  m_loop.addSource(first, IEventSource::Priority::High);
  m_loop.addSource(end, IEventSource::Priority::Normal);
  stopped->start(1000, true);
  restarted->start(1000, true);
  first->start(1000, false);
  end->start(80000, false);
  std::this_thread::sleep_for(std::chrono::milliseconds(30)); // All are polled in first iteration
  m_loop.start();

  EXPECT_EQ(stoppedCount, 0);
  EXPECT_EQ(restartedCount, 0);
  m_loop.clear();
}

TEST_F(GTestEventLoop, UserEventTriggeredBeforeAdd)
{
  int count = 0;
  auto event = std::make_shared<UserEvent>("Event", [&]() {
    count++;
    m_loop.stop();
    return true;
  });

  EXPECT_TRUE(event->trigger());
  m_loop.addSource(event, IEventSource::Priority::Normal);
  m_loop.start();
  EXPECT_EQ(count, 1);

  m_loop.triggerSource("Event");
  m_loop.start();
  EXPECT_EQ(count, 2);

  EXPECT_EQ(m_loop.removeSource("Event"), 0);
  EXPECT_FALSE(event->trigger());
}

TEST_F(GTestEventLoop, QueueWithConcurrentPush)
{
  constexpr int threadCount = 4;
  constexpr int pushCount = 20000;
  int received = 0;
  std::atomic<int> failed = 0;
  auto queue = std::make_shared<AsyncQueue<int>>("Queue", [&](const int &) {
    if (++received == threadCount * pushCount) {
      m_loop.stop();
    }
    return true;
  });

  std::vector<std::thread> workers;
  for (int i = 0; i < threadCount; i++) {
    workers.emplace_back([&]() {
      for (int j = 0; j < pushCount; j++) {
        failed += queue->push(j) ? 0 : 1;
      }
    });
  }
  m_loop.addSource(queue, IEventSource::Priority::Normal); // While the workers are pushing
  m_loop.start();
  for (auto &worker : workers) {
    worker.join();
  }

  EXPECT_EQ(received, threadCount * pushCount);
  EXPECT_EQ(failed, 0);
  m_loop.clear();
}

TEST_F(GTestEventLoop, SourcesCanOutliveTheLoop)
{
  auto timer = std::make_shared<Timer>("Timer", []() { return true; });
  auto queue = std::make_shared<AsyncQueue<int>>("Queue", [](const int &) { return true; });
  {
    EventLoop loop("Temporary", 1000, false);
    loop.addSource(timer, IEventSource::Priority::Normal);
    loop.addSource(queue, IEventSource::Priority::Normal);
    EXPECT_EQ(timer->start(1000, true), 0);
  }
  EXPECT_EQ(timer.use_count(), 1);
  EXPECT_EQ(timer->stop(), 0);
  queue->push(1);
}

TEST_F(GTestEventLoop, PathEventCanChangeWatchesFromCallback)
{
  const auto path =
      std::filesystem::temp_directory_path() / ("bswinfra_" + std::to_string(getpid()));
  std::ofstream(path) << "1";

  int count = 0;
  std::shared_ptr<PathEvent> event;
  event = std::make_shared<PathEvent>(
      "Path",
      [&](const std::string &eventPath, unsigned) {
        count++;
        EXPECT_EQ(eventPath, path.string());
        EXPECT_EQ(event->remWatch(eventPath), 0);
        m_loop.stop();
        return true;
      },
      0U);

  EXPECT_GE(event->addWatch(path.string(), IPathEvent::Events::Modify), 0);
  EXPECT_EQ(event->addWatch(path.string() + "_missing", IPathEvent::Events::Modify), -1);
  m_loop.addSource(event, IEventSource::Priority::Normal);
  std::ofstream(path, std::ios::app) << "2";
  m_loop.start();

  EXPECT_EQ(count, 1);
  EXPECT_EQ(event->remWatch(path.string()), -1);
  m_loop.clear();
  std::filesystem::remove(path);
}

TEST_F(GTestEventLoop, PollableLevelAndEdge)
{
  int levelCount = 0;
  int edgeCount = 0;
  char val = 0;
  auto level = std::make_shared<Pollable>(
      "Level",
      [&]() {
        levelCount++;
        EXPECT_EQ(read(m_sockets[0], &val, 1), 1); // One byte at a time
        return true;
      },
      m_sockets[0],
      IPollable::Events::Level);
  auto edge = std::make_shared<Pollable>(
      "Edge",
      [&]() {
        edgeCount++; // The data is never read
        return true;
      },
      m_sockets[1],
      IPollable::Events::Level | IPollable::Events::Edge);
  auto end = std::make_shared<Timer>("End", [&]() {
    m_loop.stop();
    return false;
  });

  EXPECT_EQ(write(m_sockets[1], "abc", 3), 3);
  EXPECT_EQ(write(m_sockets[0], "abc", 3), 3);
  m_loop.addSource(level, IEventSource::Priority::Normal);
  m_loop.addSource(edge, IEventSource::Priority::Normal);
  m_loop.addSource(end, IEventSource::Priority::Normal);
  end->start(50000, false);
  m_loop.start();

  EXPECT_EQ(levelCount, 3);
  EXPECT_EQ(val, 'c');
  EXPECT_EQ(edgeCount, 1);
  m_loop.clear();
}

auto main(int argc, char **argv) -> int
{
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
