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
#include "Pollable.h"
#include "Timer.h"
#include "gtest/gtest.h"

#include <chrono>
#include <memory>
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

auto main(int argc, char **argv) -> int
{
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
