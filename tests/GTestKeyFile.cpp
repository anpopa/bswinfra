/*-
 * SPDX-License-Identifier: MIT
 *-
 * @date      2021-2025
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     KeyFile Unit Tests
 * @details   Test cases for KeyFile class
 *-
 */

#include "KeyFile.h"
#include "gtest/gtest.h"

using namespace std;
using namespace bswi::kf;

class GTestKeyFile : public ::testing::Test
{

public:
  GTestKeyFile()
  : m_keyfile(std::make_unique<KeyFile>("assets/key_file_example.conf"))
  {
  }
  ~GTestKeyFile() override = default;
  GTestKeyFile(const GTestKeyFile &) = delete;
  GTestKeyFile(GTestKeyFile &&) = delete;
  auto operator=(const GTestKeyFile &) -> GTestKeyFile & = delete;
  auto operator=(GTestKeyFile &&) -> GTestKeyFile & = delete;

protected:
  unique_ptr<KeyFile> m_keyfile;
};

TEST_F(GTestKeyFile, Parse)
{
  int status;

  status = m_keyfile->parseFile();
  m_keyfile->printStdOutput();

  EXPECT_EQ(status, 0);
}

auto main(int argc, char **argv) -> int
{
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
