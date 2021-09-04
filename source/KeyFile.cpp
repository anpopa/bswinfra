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

#include "KeyFile.h"

#include <iostream>
#include <sstream>

using std::cout;
using std::nullopt;
using std::optional;
using std::reference_wrapper;
using std::string;
using std::stringstream;
using std::vector;

namespace bswi::kf
{

static int unique_id = 0;

auto Section::getProperty(const string &key) -> optional<Property>
{
    for (auto property : properties) {
        if (property.key == key) {
            return optional<reference_wrapper<Property>> {property};
        }
    }

    return nullopt;
}

auto Section::getValue(const string &key) -> optional<string>
{
    for (auto property : properties) {
        if (property.key == key) {
            return optional<reference_wrapper<string>> {property.value};
        }
    }

    return nullopt;
}

auto KeyFile::parseLine(const string &line) -> int
{
    size_t lineLenght = line.length();
    size_t lpos = 0;
    int status = 0;

    enum class LineType { Blank, Comment, Section, Property } type = LineType::Blank;

    for (const char &c : line) {
        if (c == ' ' || c == '\t' || c == '\n') {
            lpos++;
        } else if (c == ';') {
            type = LineType::Comment;
            break;
        } else if (c == '[') {
            type = LineType::Section;
            break;
        } else {
            type = LineType::Property;
            break;
        }
    }

    switch (type) {
    case LineType::Blank:
    case LineType::Comment:
        break;
    case LineType::Section: {
        bool end = false;
        stringstream name;

        while (lpos < lineLenght && !end) {
            auto c = line.at(lpos);

            if (c == ']') {
                end = true;
            } else if ((c != ' ') && (c != '\t') && (c != '[')) {
                name << c;
            }

            lpos++;
        }

        if (end) {
            auto section = Section(name.str(), unique_id++);
            m_sections.push_back(section);
        } else {
            status = -1;
        }

        break;
    }
    case LineType::Property: {
        bool end = false;
        stringstream key;
        stringstream value;

        while (lpos < lineLenght && !end) {
            auto c = line.at(lpos);

            if (c == '=') {
                end = true;
            } else if ((c != ' ') && (c != '\t')) {
                key << c;
            }

            lpos++;
        }

        if (end) {
            bool firstnonws = false;
            bool hasquotes = false;

            end = false;

            while (lpos < lineLenght && !end) {
                auto c = line.at(lpos);

                if (!firstnonws) {
                    if (c != '\n') {
                        if ((c != '\"') && (c != '\'')) {
                            value << c;
                        } else {
                            hasquotes = true;
                        }
                        firstnonws = true;
                    }
                } else {
                    if (hasquotes && ((c == '\"') || (c == '\''))) {
                        end = true;
                    } else {
                        if (c != '\n') {
                            value << c;
                        }
                    }
                }

                lpos++;
            }

            auto property = Property(key.str(), value.str());

            // If there is no section we add a default
            if (m_sections.empty()) {
                auto section = Section("default", unique_id++);
                m_sections.push_back(section);
            }

            Section &currentSection = m_sections.back();
            currentSection.properties.push_back(property);
        } else {
            status = -1;
        }

        break;
    }
    default:
        status = -1;
        break;
    }

    return status;
}

auto KeyFile::parseFile() -> int
{
    int lineStatus = 0;

    m_inputStream.open(m_inputFile);

    if (!m_inputStream.is_open()) {
        return -1;
    }

    m_sections.clear();

    string line;

    while (getline(m_inputStream, line)) {
        lineStatus += parseLine(line);
    }

    return lineStatus;
}

void KeyFile::printStdOutput()
{
    for (auto &section : getSections()) {
        for (auto &property : section.properties) {
            std::cout << section.name << "[" << section.id << "]"
                      << "." << property.key << " = " << property.value << std::endl;
        }
    }
}

auto KeyFile::getSections() -> const vector<Section> &
{
    return m_sections;
}

auto KeyFile::getSections(const string &sectionName) -> vector<Section>
{
    vector<Section> sections;

    for (auto &section : m_sections) {
        if (section.name == sectionName) {
            sections.push_back(section);
        }
    }

    return sections;
}

auto KeyFile::getSection(const string &sectionName, int id) -> optional<Section>
{
    for (auto section : m_sections) {
        if ((section.name == sectionName) && (id < 0 ? true : (section.id == id))) {
            return optional<reference_wrapper<Section>> {section};
        }
    }

    return nullopt;
}

auto KeyFile::getProperties(const string &sectionName, int id) -> vector<Property>
{
    vector<Property> properties;
    for (auto section : m_sections) {
        if ((section.name == sectionName) && (id < 0 ? true : (section.id == id))) {
            properties.insert(end(properties), begin(section.properties), end(section.properties));
        }
    }

    return properties;
}

auto KeyFile::getProperty(const string &sectionName, int id, const string &key)
    -> optional<Property>
{
    for (auto section : m_sections) {
        if ((section.name == sectionName) && (id < 0 ? true : (section.id == id))) {
            return section.getProperty(key);
        }
    }

    return nullopt;
}

auto KeyFile::getPropertyValue(const string &sectionName, int id, const string &key)
    -> optional<string>
{
    for (auto section : m_sections) {
        if ((section.name == sectionName) && (id < 0 ? true : (section.id == id))) {
            return section.getValue(key);
        }
    }

    return nullopt;
}

} // namespace bswi::kf
