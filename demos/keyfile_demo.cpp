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

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <getopt.h>
#include <iostream>
#include <memory.h>

using namespace std;
using namespace bswi::kf;

static void terminate(int signum)
{
    cout << "Received signal " << signum << endl;
    exit(EXIT_SUCCESS);
}

auto main(int argc, char **argv) -> int
{
    int c;
    bool help = false;
    const char *confpath = nullptr;
    int long_index = 0;

    struct option longopts[] = {{"config", required_argument, nullptr, 'c'},
                                {"help", no_argument, nullptr, 'h'},
                                {nullptr, 0, nullptr, 0}};

    while ((c = getopt_long(argc, argv, "c:h", longopts, &long_index)) != -1) {
        switch (c) {
        case 'c':
            confpath = optarg;
            break;
        case 'h':
            help = true;
            break;
        default:
            break;
        }
    }

    if (confpath == nullptr) {
        help = true;
    }

    if (help) {
        cout << "keyfile_demo: A simple KeyFile demo\n\n";
        cout << "Usage: keyfile_demo [OPTIONS] \n\n";
        cout << "  General:\n";
        cout << "     --config, -c      <path>    Path to the configuration file\n";
        cout << "  Help:\n";
        cout << "     --help, -h                  Print this help\n\n";

        exit(EXIT_SUCCESS);
    }

    signal(SIGINT, terminate);
    signal(SIGTERM, terminate);

    unique_ptr<KeyFile> keyfile = make_unique<KeyFile>(KeyFile(string(confpath)));

    if (keyfile->parseFile() == 0) {
        keyfile->printStdOutput();
    } else {
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
