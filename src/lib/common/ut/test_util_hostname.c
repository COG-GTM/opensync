/*
Copyright (c) 2015, Plume Design Inc. All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:
   1. Redistributions of source code must retain the above copyright
      notice, this list of conditions and the following disclaimer.
   2. Redistributions in binary form must reproduce the above copyright
      notice, this list of conditions and the following disclaimer in the
      documentation and/or other materials provided with the distribution.
   3. Neither the name of the Plume Design Inc. nor the
      names of its contributors may be used to endorse or promote products
      derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL Plume Design Inc. BE LIABLE FOR ANY
DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

#include <stdbool.h>
#include <string.h>

#include "unity.h"
#include "util.h"

void
test_valid_hostname_or_ipaddr(void)
{
    const char *valid[] = {
        "10.0.0.1",
        "255.255.255.255",
        "speedtest.example.com",
        "st-1.example-domain.com",
        "localhost",
        "2001:db8::1",
        "::1",
        "fe80::1%eth0",
    };
    size_t i;

    for (i = 0; i < ARRAY_SIZE(valid); i++)
    {
        TEST_ASSERT_TRUE_MESSAGE(is_valid_hostname_or_ipaddr(valid[i]), valid[i]);
    }
}

void
test_invalid_hostname_or_ipaddr(void)
{
    char too_long[512];
    const char *invalid[] = {
        NULL,
        "",
        " ",
        /* Shell metacharacters and command substitution */
        "1.2.3.4; reboot",
        "1.2.3.4 && reboot",
        "$(reboot)",
        "`reboot`",
        "1.2.3.4|reboot",
        "$(cat /etc/passwd)",
        /* Quoting and word splitting */
        "1.2.3.4\" ; reboot ; \"",
        "1.2.3.4 -R --logfile /tmp/x",
        /* Newline: starts a new shell command line */
        "1.2.3.4\nreboot",
        /* Argument injection */
        "-c1.2.3.4",
        "--logfile=/tmp/x",
        /* Malformed hostnames */
        "host..example.com",
        ".example.com",
        "host_name.example.com",
        "host-.example.com",
        /* Scope-id is only valid for IPv6 addresses */
        "1.2.3.4%eth0",
        "example.com%eth0",
        "fe80::1%",
        "fe80::1%eth0;reboot",
    };
    size_t i;

    for (i = 0; i < ARRAY_SIZE(invalid); i++)
    {
        TEST_ASSERT_FALSE_MESSAGE(is_valid_hostname_or_ipaddr(invalid[i]), invalid[i] == NULL ? "NULL" : invalid[i]);
    }

    memset(too_long, 'a', sizeof(too_long) - 1);
    too_long[sizeof(too_long) - 1] = '\0';
    TEST_ASSERT_FALSE(is_valid_hostname_or_ipaddr(too_long));
}

void
run_test_util_hostname(void)
{
    RUN_TEST(test_valid_hostname_or_ipaddr);
    RUN_TEST(test_invalid_hostname_or_ipaddr);
}
