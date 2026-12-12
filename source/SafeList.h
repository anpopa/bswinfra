/*-
 * SPDX-License-Identifier: MIT
 *-
 * @date      2021-2025
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     BSWInfra SafeList Class
 * @details   Safe list implementation
 *-
 */

#pragma once

#include <algorithm>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

namespace bswi::util
{

template <class T>
class SafeList
{
public:
  explicit SafeList(std::string name)
  : m_name(std::move(name)) {};

public:
  void append(const T &entry, bool sync = false)
  {
    std::scoped_lock lk(m_mutex);
    eraseValue(m_rem, entry); // the last request for an entry wins
    addUnique(sync ? m_queue : m_add, entry);
  }
  void remove(const T &entry, bool sync = false)
  {
    std::scoped_lock lk(m_mutex);
    eraseValue(m_add, entry);
    if (sync) {
      eraseValue(m_rem, entry);
      eraseValue(m_queue, entry);
    } else {
      addUnique(m_rem, entry);
    }
  }
  void commit()
  {
    std::scoped_lock lk(m_mutex);
    for (const T &entry : m_add) {
      addUnique(m_queue, entry);
    }
    m_add.clear();
    if (!m_rem.empty()) {
      std::sort(m_rem.begin(), m_rem.end());
      m_queue.erase(std::remove_if(m_queue.begin(),
                                   m_queue.end(),
                                   [this](const T &entry) -> bool {
                                     return std::binary_search(m_rem.begin(), m_rem.end(), entry);
                                   }),
                    m_queue.end());
      m_rem.clear();
    }
  }
  void clear()
  {
    std::scoped_lock lk(m_mutex);
    m_add.clear();
    m_rem.clear();
    m_queue.clear();
  }
  template <class Callback>
  void foreach (Callback &&cb)
  {
    for (const T &entry : m_queue) {
      cb(entry);
    }
  }
  // Returns the first entry matching the predicate or nullptr. Valid until next list update.
  template <class Predicate>
  auto find(Predicate &&pred) -> const T *
  {
    const auto it = std::find_if(m_queue.begin(), m_queue.end(), pred);
    return it != m_queue.end() ? &*it : nullptr;
  }
  auto getName() -> const std::string & { return m_name; }
  auto getSize() -> size_t { return m_queue.size(); }

private:
  static void addUnique(std::vector<T> &list, const T &entry)
  {
    if (std::find(list.begin(), list.end(), entry) == list.end()) {
      list.push_back(entry);
    }
  }
  // By value, the entry can be a reference to an element of the list
  static void eraseValue(std::vector<T> &list, const T entry)
  {
    list.erase(std::remove(list.begin(), list.end(), entry), list.end());
  }

private:
  std::string m_name;
  std::vector<T> m_add;
  std::vector<T> m_rem;
  std::vector<T> m_queue;
  std::mutex m_mutex;
};

} // namespace bswi::util
