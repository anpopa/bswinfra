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

#include "UnixPath.h"
#include "Exceptions.h"

#include <dirent.h>
#include <grp.h>
#include <memory.h>
#include <pwd.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstdlib>

using std::string;

namespace bswi::path {

UnixPath::UnixPath(const string &path)
{
    m_stream << path;
}

UnixPath::UnixPath(const char *path)
{
    m_stream << string(path);
}

UnixPath::UnixPath()
{
    m_stream << string("/");
}

auto UnixPath::pathExist() -> int
{
    struct stat s{};

    if (stat(m_stream.str().c_str(), &s) < 0) {
        return -errno;
    }

    return 0;
}

auto UnixPath::pathExistIsDir() -> int
{
    struct stat s{};

    if (lstat(m_stream.str().c_str(), &s) < 0) {
        return -errno;
    }
    if (S_ISDIR(s.st_mode)) {
        return 0;
    }
    if (S_ISREG(s.st_mode)) {
        return 1;
    }
    if (S_ISLNK(s.st_mode)) {
        return 2;
    }

    return -1;
}

auto UnixPath::createDirectory(mode_t mode) -> int
{
    char tmp[PATH_MAX] = {0};
    char *p = nullptr;
    ssize_t len;

    snprintf(tmp, sizeof(tmp), "%s", m_stream.str().c_str());
    len = static_cast<ssize_t>(strlen(tmp));

    if (len > 0) {
        if (tmp[len - 1] == '/') {
            tmp[len - 1] = 0;
        }

        for (p = tmp + 1; *p != 0; p++) {
            if (*p == '/') {
                *p = 0;
                mkdir(tmp, mode);
                *p = '/';
            }
        }
    }

    if (mkdir(tmp, mode) != 0) {
        if (errno != EEXIST) {
            return -1;
        }
    }

    return 0;
}

auto UnixPath::getPath() -> string
{
    return m_stream.str();
}

auto UnixPath::removeRecursive() -> int
{
    return removeRecursive(m_stream.str().c_str());
}

auto UnixPath::removeRecursive(const char *path_name) -> int
{
    struct stat stats{};
    struct dirent *dent = nullptr;
    int status = 0;
    DIR *dir = nullptr;

    if (path_name == nullptr) {
        return -1;
    }

    if (lstat(path_name, &stats) == 0) {
        if (S_ISREG(stats.st_mode) || S_ISLNK(stats.st_mode)) {
            return unlink(path_name) == -1 ? -1 : 0;
        }
    } else {
        return -1;
    }

    if ((dir = opendir(path_name)) == nullptr) {
        return -1;
    }

    do {
        dent = readdir(dir);

        if (dent != nullptr) {
            char *new_path_name;
            ssize_t sz;
            size_t plen;

            if ((strstr(dent->d_name, "..") != nullptr) && (strlen(dent->d_name) == 2)) {
                continue;
            }

            if ((strstr(dent->d_name, ".") != nullptr) && (strlen(dent->d_name) == 1)) {
                continue;
            }

            plen = sizeof(char) * strlen(path_name) + strlen(dent->d_name) + 2;

            new_path_name = static_cast<char *>(calloc(1, plen));
            if (new_path_name == nullptr) {
                return -1;
            }

            sz = snprintf(new_path_name, plen, "%s/%s", path_name, dent->d_name);
            if (sz > static_cast<ssize_t>(plen)) {
                closedir(dir);
                free(new_path_name);
                return -1;
            }

            if (dent->d_type == DT_DIR) {
                status = removeRecursive(new_path_name);
            } else {
                if (lstat(new_path_name, &stats) == 0) {
                    if (S_ISREG(stats.st_mode) || S_ISLNK(stats.st_mode)) {
                        status = unlink(new_path_name) == -1 ? -1 : 0;
                    }
                }
            }

            free(new_path_name);
        }
    } while ((dent != nullptr) && (status == 0));

    closedir(dir);

    if (status == 0) {
        status = rmdir(path_name) == -1 ? -1 : 0;
    }

    return status;
}

auto UnixPath::calculateSize() -> uint64_t
{
    int error = 0;
    uint64_t ret;

    ret = calculateSize(m_stream.str().c_str(), &error);

    if (error != 0) {
        throw bswi::except::ComputationError();
    }

    return ret;
}

auto UnixPath::calculateSize(const char *path_name, int *error) -> uint64_t
{
    struct stat stats{};
    struct dirent *dent = nullptr;
    DIR *dir = nullptr;
    uint64_t total = 4096;

    if (path_name == nullptr) {
        *error = -1;
        return 0;
    }

    if (lstat(path_name, &stats) == 0) {
        if (S_ISREG(stats.st_mode)) {
            return static_cast<uint64_t>(stats.st_size);
        }
    } else {
        *error = -1;
        return 0;
    }

    dir = opendir(path_name);
    if (dir == nullptr) {
        *error = -1;
        return 0;
    }

    do {
        dent = readdir(dir);

        if (dent != nullptr) {
            char *new_path_name = nullptr;
            ssize_t sz;
            size_t plen;

            if ((strstr(dent->d_name, "..") != nullptr) && (strlen(dent->d_name) == 2)) {
                continue;
            }

            if ((strstr(dent->d_name, ".") != nullptr) && (strlen(dent->d_name) == 1)) {
                continue;
            }

            plen = sizeof(char) * strlen(path_name) + strlen(dent->d_name) + 2;

            new_path_name = static_cast<char *>(calloc(1, plen));
            if (new_path_name == nullptr) {
                *error = -1;
                break;
            }

            sz = snprintf(new_path_name, plen, "%s/%s", path_name, dent->d_name);
            if (sz > static_cast<ssize_t>(plen)) {
                free(new_path_name);
                closedir(dir);
                *error = -1;
                return 0;
            }

            if (dent->d_type == DT_DIR) {
                total += calculateSize(new_path_name, error);
            } else {
                if (lstat(new_path_name, &stats) == 0) {
                    if (S_ISREG(stats.st_mode)) {
                        total += static_cast<uint64_t>(stats.st_size);
                    }
                }
            }

            free(new_path_name);
        }
    } while (dent != nullptr);

    closedir(dir);

    return total;
}

auto UnixPath::chown(const string &userName, const string &groupName) -> int
{
    int status = 0;
    struct passwd *pwd = nullptr;
    struct group *grp = nullptr;

    pwd = getpwnam(userName.c_str());
    if (pwd == nullptr) {
        status = -1;
    } else {
        grp = getgrnam(groupName.c_str());
        if (grp == nullptr) {
            status = -1;
        } else {
            if (::chown(m_stream.str().c_str(), pwd->pw_uid, grp->gr_gid) == -1) {
                status = -1;
            }
        }
    }

    return status;
}

}  // namespace bswi::path
