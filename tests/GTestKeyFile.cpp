/*-
 * SPDX-License-Identifier: MIT
 -
 * @date      2021-2025
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     KeyFile Unit Tests
 * @details   Test cases for KeyFile class
 -
 */

#include "KeyFile.h"
#include "gtest/gtest.h"

#include <cstdio>
#include <fstream>

using namespace std;
using namespace bswi::kf;

class GTestKeyFile : public ::testing::Test
{

public:
  GTestKeyFile()
  : m_keyfile(std::make_unique<KeyFile>(TEST_ASSET_DIR "/key_file_example.conf"))
  {
  }
  ~GTestKeyFile() override = default;
  GTestKeyFile(const GTestKeyFile &) = delete;
  GTestKeyFile(GTestKeyFile &&) = delete;
  auto operator=(const GTestKeyFile &) = delete;
  auto operator=(GTestKeyFile &&) = delete;

protected:
  unique_ptr<KeyFile> m_keyfile;
};

TEST_F(GTestKeyFile, ParseFile)
{
  int status = m_keyfile->parseFile();
  EXPECT_EQ(status, 0);
}

TEST_F(GTestKeyFile, GetAllSections)
{
  m_keyfile->parseFile();
  const auto &sections = m_keyfile->getSections();
  EXPECT_EQ(sections.size(), 3);
}

TEST_F(GTestKeyFile, GetSectionsByName)
{
  m_keyfile->parseFile();
  auto commonSections = m_keyfile->getSections("common");
  EXPECT_EQ(commonSections.size(), 1);
  EXPECT_EQ(commonSections[0].name, "common");

  auto coredumperSections = m_keyfile->getSections("coredumper");
  EXPECT_EQ(coredumperSections.size(), 1);
  EXPECT_EQ(coredumperSections[0].name, "coredumper");

  auto coremanagerSections = m_keyfile->getSections("coremanager");
  EXPECT_EQ(coremanagerSections.size(), 1);
  EXPECT_EQ(coremanagerSections[0].name, "coremanager");
}

TEST_F(GTestKeyFile, GetSectionByNameAndId)
{
  m_keyfile->parseFile();
  auto section = m_keyfile->getSection("common", -1);
  ASSERT_TRUE(section.has_value());
  EXPECT_EQ((*section).name, "common");
}

TEST_F(GTestKeyFile, GetSectionInvalid)
{
  m_keyfile->parseFile();
  auto section = m_keyfile->getSection("nonexistent", 0);
  EXPECT_FALSE(section.has_value());
}

TEST_F(GTestKeyFile, GetPropertiesBySection)
{
  m_keyfile->parseFile();
  auto properties = m_keyfile->getProperties("common", -1);
  EXPECT_EQ(properties.size(), 13);
}

TEST_F(GTestKeyFile, GetPropertiesBySectionNegativeId)
{
  m_keyfile->parseFile();
  auto properties = m_keyfile->getProperties("common", -1);
  EXPECT_EQ(properties.size(), 13);
}

TEST_F(GTestKeyFile, GetPropertiesInvalidSection)
{
  m_keyfile->parseFile();
  auto properties = m_keyfile->getProperties("nonexistent", 0);
  EXPECT_TRUE(properties.empty());
}

TEST_F(GTestKeyFile, GetProperty)
{
  m_keyfile->parseFile();
  auto property = m_keyfile->getProperty("common", -1, "UserName");
  ASSERT_TRUE(property.has_value());
  EXPECT_EQ((*property).key, "UserName");
  EXPECT_EQ((*property).value, "root");
}

TEST_F(GTestKeyFile, GetPropertyNegativeId)
{
  m_keyfile->parseFile();
  auto property = m_keyfile->getProperty("common", -1, "UserName");
  ASSERT_TRUE(property.has_value());
  EXPECT_EQ((*property).value, "root");
}

TEST_F(GTestKeyFile, GetPropertyInvalidKey)
{
  m_keyfile->parseFile();
  auto property = m_keyfile->getProperty("common", 0, "InvalidKey");
  EXPECT_FALSE(property.has_value());
}

TEST_F(GTestKeyFile, GetPropertyInvalidSection)
{
  m_keyfile->parseFile();
  auto property = m_keyfile->getProperty("nonexistent", 0, "UserName");
  EXPECT_FALSE(property.has_value());
}

TEST_F(GTestKeyFile, GetPropertyValue)
{
  m_keyfile->parseFile();
  auto value = m_keyfile->getPropertyValue("common", -1, "UserName");
  ASSERT_TRUE(value.has_value());
  EXPECT_EQ(value.value(), "root");
}

TEST_F(GTestKeyFile, GetPropertyValueNegativeId)
{
  m_keyfile->parseFile();
  auto value = m_keyfile->getPropertyValue("common", -1, "UserName");
  ASSERT_TRUE(value.has_value());
  EXPECT_EQ(value.value(), "root");
}

TEST_F(GTestKeyFile, GetPropertyValueInvalidKey)
{
  m_keyfile->parseFile();
  auto value = m_keyfile->getPropertyValue("common", 0, "InvalidKey");
  EXPECT_FALSE(value.has_value());
}

TEST_F(GTestKeyFile, GetPropertyValueInvalidSection)
{
  m_keyfile->parseFile();
  auto value = m_keyfile->getPropertyValue("nonexistent", 0, "UserName");
  EXPECT_FALSE(value.has_value());
}

TEST_F(GTestKeyFile, SectionGetProperty)
{
  m_keyfile->parseFile();
  auto section = m_keyfile->getSection("common", -1);
  ASSERT_TRUE(section.has_value());

  auto property = (*section).getProperty("UserName");
  ASSERT_TRUE(property.has_value());
  EXPECT_EQ((*property).key, "UserName");
  EXPECT_EQ((*property).value, "root");
}

TEST_F(GTestKeyFile, SectionGetValue)
{
  m_keyfile->parseFile();
  auto section = m_keyfile->getSection("coredumper", -1);
  ASSERT_TRUE(section.has_value());

  auto value = (*section).getValue("FileSystemMinSize");
  ASSERT_TRUE(value.has_value());
  EXPECT_EQ(value.value(), "40");
}

TEST_F(GTestKeyFile, SectionGetValueInvalidKey)
{
  m_keyfile->parseFile();
  auto section = m_keyfile->getSection("common", -1);
  ASSERT_TRUE(section.has_value());

  auto value = (*section).getValue("InvalidKey");
  EXPECT_FALSE(value.has_value());
}

TEST_F(GTestKeyFile, PrintStdOutput)
{
  m_keyfile->parseFile();
  testing::internal::CaptureStdout();
  m_keyfile->printStdOutput();
  string output = testing::internal::GetCapturedStdout();

  EXPECT_NE(output.find("common"), string::npos);
  EXPECT_NE(output.find("UserName"), string::npos);
  EXPECT_NE(output.find("root"), string::npos);
}

TEST_F(GTestKeyFile, ParseInvalidFile)
{
  KeyFile kf("nonexistent.conf");
  int status = kf.parseFile();
  EXPECT_EQ(status, -1);
}

TEST(GTestKeyFileStandalone, ParseFileWithComments)
{
  const char *configContent = R"(
; This is a comment
[section1]
key1=value1
; Another comment
key2=value2
  )";

  ofstream testFile("test_comments.conf");
  testFile << configContent;
  testFile.close();

  KeyFile kf("test_comments.conf");
  int status = kf.parseFile();
  EXPECT_EQ(status, 0);

  auto properties = kf.getProperties("section1", -1);
  EXPECT_EQ(properties.size(), 2);

  remove("test_comments.conf");
}

TEST(GTestKeyFileStandalone, ParseFileWithQuotedValues)
{
  const char *configContent = R"(
[section1]
key1="quoted value"
key2='single quoted'
  )";

  ofstream testFile("test_quoted.conf");
  testFile << configContent;
  testFile.close();

  KeyFile kf("test_quoted.conf");
  int status = kf.parseFile();
  EXPECT_EQ(status, 0);

  auto value1 = kf.getPropertyValue("section1", -1, "key1");
  ASSERT_TRUE(value1.has_value());
  EXPECT_EQ(value1.value(), "quoted value");

  auto value2 = kf.getPropertyValue("section1", -1, "key2");
  ASSERT_TRUE(value2.has_value());
  EXPECT_EQ(value2.value(), "single quoted");

  remove("test_quoted.conf");
}

TEST(GTestKeyFileStandalone, ParseFileWithBlankLines)
{
  const char *configContent = R"(
[section1]


key1=value1


key2=value2
  )";

  ofstream testFile("test_blank.conf");
  testFile << configContent;
  testFile.close();

  KeyFile kf("test_blank.conf");
  int status = kf.parseFile();
  EXPECT_EQ(status, 0);

  auto properties = kf.getProperties("section1", -1);
  EXPECT_EQ(properties.size(), 2);

  remove("test_blank.conf");
}

TEST(GTestKeyFileStandalone, ParseFileDefaultSection)
{
  const char *configContent = R"(
key1=value1
key2=value2
  )";

  ofstream testFile("test_default.conf");
  testFile << configContent;
  testFile.close();

  KeyFile kf("test_default.conf");
  int status = kf.parseFile();
  EXPECT_EQ(status, 0);

  auto sections = kf.getSections("default");
  EXPECT_EQ(sections.size(), 1);
  EXPECT_EQ(sections[0].properties.size(), 2);

  remove("test_default.conf");
}

auto main(int argc, char **argv) -> int
{
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}