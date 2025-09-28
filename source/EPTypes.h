/*-
 * SPDX-License-Identifier: MIT
 *-
 * @date      2021-2025
 * @author    Alin Popa <alin.popa@triboo-tech.ro>
 * @copyright MIT
 * @brief     BSWInfra EPTypes Declarations
 * @details   Common data types for EPoll based classes
 *-
 */

#pragma once

#include <sys/epoll.h>

namespace bswi::event
{

using EPollDescriptor = struct _epollDescriptor {
  struct epoll_event ev;
  int fd;
};

} // namespace bswi::event
