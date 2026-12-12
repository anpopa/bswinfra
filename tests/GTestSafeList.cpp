/*-
 * SPDX-License-Identifier: MIT
 -
 * @date      2021-2025
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     SafeList Unit Tests
 * @details   Test cases for SafeList class
 -
 */

#include "SafeList.h"
#include "gtest/gtest.h"

#include <string>
#include <vector>

using namespace std;
using namespace bswi::util;

class GTestSafeList : public ::testing::Test
{
public:
  GTestSafeList() : m_safelst("testlist") {}
  ~GTestSafeList() override = default;
  GTestSafeList(const GTestSafeList &) = delete;
  GTestSafeList(GTestSafeList &&) = delete;
  auto operator=(const GTestSafeList &) = delete;
  auto operator=(GTestSafeList &&) = delete;

protected:
  SafeList<string> m_safelst;
};

TEST_F(GTestSafeList, GetName)
{
  EXPECT_EQ(m_safelst.getName(), "testlist");
}

TEST_F(GTestSafeList, GetSizeEmpty)
{
  EXPECT_EQ(m_safelst.getSize(), 0);
}

TEST_F(GTestSafeList, AppendNonSync)
{
  m_safelst.append("item1");
  EXPECT_EQ(m_safelst.getSize(), 0);
}

TEST_F(GTestSafeList, AppendSync)
{
  m_safelst.append("item1", true);
  EXPECT_EQ(m_safelst.getSize(), 1);
}

TEST_F(GTestSafeList, AppendDuplicateNonSync)
{
  m_safelst.append("item1");
  m_safelst.commit();
  EXPECT_EQ(m_safelst.getSize(), 1);

  m_safelst.append("item1");
  m_safelst.commit();
  EXPECT_EQ(m_safelst.getSize(), 1);
}

TEST_F(GTestSafeList, AppendDuplicateSync)
{
  m_safelst.append("item1", true);
  EXPECT_EQ(m_safelst.getSize(), 1);

  m_safelst.append("item1", true);
  EXPECT_EQ(m_safelst.getSize(), 1);
}

TEST_F(GTestSafeList, RemoveNonSync)
{
  m_safelst.append("item1", true);
  EXPECT_EQ(m_safelst.getSize(), 1);

  m_safelst.remove("item1");
  EXPECT_EQ(m_safelst.getSize(), 1);

  m_safelst.commit();
  EXPECT_EQ(m_safelst.getSize(), 0);
}

TEST_F(GTestSafeList, RemoveSync)
{
  m_safelst.append("item1", true);
  EXPECT_EQ(m_safelst.getSize(), 1);

  m_safelst.remove("item1", true);
  EXPECT_EQ(m_safelst.getSize(), 0);
}

TEST_F(GTestSafeList, RemoveNonExisting)
{
  m_safelst.append("item1", true);
  m_safelst.remove("nonexistent", true);
  EXPECT_EQ(m_safelst.getSize(), 1);
}

TEST_F(GTestSafeList, CommitWithNoPending)
{
  m_safelst.append("item1", true);
  m_safelst.commit();
  EXPECT_EQ(m_safelst.getSize(), 1);
}

TEST_F(GTestSafeList, CommitMultipleAdds)
{
  m_safelst.append("item1");
  m_safelst.append("item2");
  m_safelst.append("item3");
  m_safelst.commit();
  EXPECT_EQ(m_safelst.getSize(), 3);
}

TEST_F(GTestSafeList, CommitMultipleRemoves)
{
  m_safelst.append("item1", true);
  m_safelst.append("item2", true);
  m_safelst.append("item3", true);
  EXPECT_EQ(m_safelst.getSize(), 3);

  m_safelst.remove("item1");
  m_safelst.remove("item2");
  m_safelst.commit();
  EXPECT_EQ(m_safelst.getSize(), 1);
}

TEST_F(GTestSafeList, CommitAddThenRemove)
{
  m_safelst.append("item1");
  m_safelst.commit();
  EXPECT_EQ(m_safelst.getSize(), 1);

  m_safelst.remove("item1");
  m_safelst.commit();
  EXPECT_EQ(m_safelst.getSize(), 0);
}

TEST_F(GTestSafeList, CommitRemoveThenAdd)
{
  m_safelst.append("item1", true);
  EXPECT_EQ(m_safelst.getSize(), 1);

  m_safelst.remove("item1");
  m_safelst.append("item2");
  m_safelst.commit();
  EXPECT_EQ(m_safelst.getSize(), 1);
}

TEST_F(GTestSafeList, CommitRemoveThenAddSameEntry)
{
  m_safelst.append("item1", true);
  m_safelst.remove("item1");
  m_safelst.append("item1");
  m_safelst.commit();
  EXPECT_EQ(m_safelst.getSize(), 1);
}

TEST_F(GTestSafeList, CommitKeepsInsertionOrder)
{
  vector<string> results;
  m_safelst.append("c");
  m_safelst.append("a");
  m_safelst.append("b");
  m_safelst.commit();
  m_safelst.foreach([&results](const string &item) { results.push_back(item); });
  EXPECT_EQ(results, (vector<string>{"c", "a", "b"}));
}

TEST_F(GTestSafeList, FindAndRemoveByReference)
{
  m_safelst.append("item1", true);
  m_safelst.append("item2", true);
  m_safelst.append("item3", true);

  EXPECT_EQ(m_safelst.find([](const string &item) { return item == "none"; }), nullptr);
  const auto *entry = m_safelst.find([](const string &item) { return item == "item1"; });
  ASSERT_NE(entry, nullptr);
  m_safelst.remove(*entry, true);
  EXPECT_EQ(m_safelst.getSize(), 2);
  EXPECT_NE(m_safelst.find([](const string &item) { return item == "item2"; }), nullptr);
}

TEST_F(GTestSafeList, ForeachEmpty)
{
  vector<string> results;
  m_safelst.foreach([&results](const string &item) { results.push_back(item); });
  EXPECT_TRUE(results.empty());
}

TEST_F(GTestSafeList, ForeachSingleItem)
{
  m_safelst.append("item1", true);

  vector<string> results;
  m_safelst.foreach([&results](const string &item) { results.push_back(item); });

  EXPECT_EQ(results.size(), 1);
  EXPECT_EQ(results[0], "item1");
}

TEST_F(GTestSafeList, ForeachMultipleItems)
{
  m_safelst.append("item1", true);
  m_safelst.append("item2", true);
  m_safelst.append("item3", true);

  vector<string> results;
  m_safelst.foreach([&results](const string &item) { results.push_back(item); });

  EXPECT_EQ(results.size(), 3);
}

TEST_F(GTestSafeList, ForeachAfterCommit)
{
  m_safelst.append("item1");
  m_safelst.append("item2");
  m_safelst.commit();

  vector<string> results;
  m_safelst.foreach([&results](const string &item) { results.push_back(item); });

  EXPECT_EQ(results.size(), 2);
}

TEST_F(GTestSafeList, MixedOperations)
{
  m_safelst.append("item1", true);
  m_safelst.append("item2");
  m_safelst.append("item3");

  EXPECT_EQ(m_safelst.getSize(), 1);

  m_safelst.commit();
  EXPECT_EQ(m_safelst.getSize(), 3);

  m_safelst.remove("item2");
  m_safelst.append("item4");
  m_safelst.commit();
  EXPECT_EQ(m_safelst.getSize(), 3);
}

TEST(GTestSafeListStandalone, DifferentTypes)
{
  SafeList<int> intList("intlist");
  intList.append(1, true);
  intList.append(2, true);
  EXPECT_EQ(intList.getSize(), 2);
}

TEST(GTestSafeListStandalone, RemoveDoesNotAffectPendingAdd)
{
  SafeList<string> list("test");
  list.append("item1");
  list.remove("item1");
  list.commit();
  EXPECT_EQ(list.getSize(), 0);
}

auto main(int argc, char **argv) -> int
{
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}