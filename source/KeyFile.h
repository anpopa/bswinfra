/*-
 * SPDX-License-Identifier: MIT
 *-
 * @date      2021-2025
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     BSWInfra KeyFile Class
 * @details   INI style key/value parser class
 *-
 */

#pragma once

#include <fstream>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace bswi::kf
{

struct Property {
  std::string key;
  std::string value;

  Property(const Property &orig) = default;
  Property(std::string withKey, std::string withValue)
  : key(std::move(withKey))
  , value(std::move(withValue)) {};
  ~Property() = default;
};

struct Section {
  std::vector<Property> properties;
  std::string name;
  int id;

  Section(const Section &orig) = default;
  Section(std::string withName, int withId)
  : name(std::move(withName))
  , id(withId) {};
  ~Section() = default;

  auto getProperty(const std::string &key) -> std::optional<Property>;
  auto getValue(const std::string &key) -> std::optional<std::string>;
};

class KeyFile
{
public:
  explicit KeyFile(std::string filePath)
  : m_inputFile(std::move(filePath)) {};
  KeyFile(KeyFile const &) = delete;
  auto operator=(KeyFile const &) -> KeyFile & = delete;
  KeyFile(KeyFile &&) = delete;
  auto operator=(KeyFile &&) -> KeyFile & = delete;
  ~KeyFile() = default;

  auto parseFile() -> int;
  void printStdOutput();
  auto getSections(const std::string &sectionName) -> std::vector<Section>;
  auto getSections() -> const std::vector<Section> &;
  auto getSection(const std::string &sectionName, int id) -> std::optional<Section>;
  auto getProperties(const std::string &sectionName, int id) -> std::vector<Property>;
  auto getProperty(const std::string &sectionName, int id, const std::string &key)
      -> std::optional<Property>;
  auto getPropertyValue(const std::string &sectionName, int id, const std::string &key)
      -> std::optional<std::string>;

protected:
  auto parseLine(const std::string &line) -> int;

private:
  std::string m_inputFile;
  std::ifstream m_inputStream;
  std::vector<Section> m_sections;
};

} // namespace bswi::kf
