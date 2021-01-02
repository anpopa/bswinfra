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

#include <fstream>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace bswi::kf {

struct Property
{
  std::string key;
  std::string value;

  Property(const Property& orig) = default;
  Property(std::string withKey, std::string withValue)
    : key(std::move(withKey))
    , value(std::move(withValue)){};
};

struct Section
{
  std::vector<Property> properties;
  std::string name;
  int id;

  Section(const Section& orig) = default;
  Section(std::string withName, int withId)
    : name(std::move(withName))
    , id(withId){};

  std::optional<Property> getProperty(const std::string& key);
  std::optional<std::string> getValue(const std::string& key);
};

class KeyFile
{
public:
  explicit KeyFile(std::string filePath)
    : m_inputFile(std::move(filePath)){};

  auto parseFile() -> int;
  void printStdOutput();
  std::vector<Section> getSections(const std::string& sectionName);
  const std::vector<Section>& getSections();
  std::optional<Section> getSection(const std::string& sectionName, int id);
  std::vector<Property> getProperties(const std::string& sectionName, int id);
  std::optional<Property> getProperty(const std::string& sectionName,
                                      int id,
                                      const std::string& key);
  std::optional<std::string> getPropertyValue(const std::string& sectionName,
                                              int id,
                                              const std::string& key);

protected:
  int parseLine(const std::string& line);

private:
  std::string m_inputFile;
  std::ifstream m_inputStream;
  std::vector<Section> m_sections;
};

} // namespace bswi::kf
