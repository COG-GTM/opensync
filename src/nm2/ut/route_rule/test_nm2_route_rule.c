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

#include "unit_test_utils.h"
#include "unity.h"

#include "nm2_route_rule.c"

const char *ut_name = "nm2_route_rule_tests";

static bool config_set_with_intf(const char *input_if, const char *output_if)
{
    struct schema_Policy_Routing_Rule conf;
    struct nm2_route_rule_cfg *nm2_rrule;
    bool rv;

    memset(&conf, 0, sizeof(conf));
    STRSCPY(conf.addr_family, "ipv4");

    if (input_if != NULL)
    {
        conf.selector_input_intf_exists = true;
        STRSCPY(conf.selector_input_intf, input_if);
    }
    if (output_if != NULL)
    {
        conf.selector_output_intf_exists = true;
        STRSCPY(conf.selector_output_intf, output_if);
    }

    nm2_rrule = nm2_route_rule_cfg_new("test_rule");
    rv = nm2_route_rule_config_set(nm2_rrule, &conf);
    nm2_route_rule_cfg_del(nm2_rrule);

    return rv;
}

void test_valid_intf_accepted(void)
{
    TEST_ASSERT_TRUE(config_set_with_intf(NULL, NULL));
    TEST_ASSERT_TRUE(config_set_with_intf("br-home", NULL));
    TEST_ASSERT_TRUE(config_set_with_intf(NULL, "eth0.100"));
    TEST_ASSERT_TRUE(config_set_with_intf("g-wl0_1", "wan-ppp0"));
}

void test_input_intf_shell_metachars_rejected(void)
{
    TEST_ASSERT_FALSE(config_set_with_intf("x$(reboot)", NULL));
    TEST_ASSERT_FALSE(config_set_with_intf("lo;telnetd -l/bin/sh", NULL));
    TEST_ASSERT_FALSE(config_set_with_intf("eth0`id`", NULL));
    TEST_ASSERT_FALSE(config_set_with_intf("eth0 lookup 1", NULL));
}

void test_output_intf_shell_metachars_rejected(void)
{
    TEST_ASSERT_FALSE(config_set_with_intf(NULL, "x$(reboot)"));
    TEST_ASSERT_FALSE(config_set_with_intf(NULL, "lo|reboot"));
    TEST_ASSERT_FALSE(config_set_with_intf(NULL, "eth0\"x"));
}

void test_intf_too_long_rejected(void)
{
    TEST_ASSERT_FALSE(config_set_with_intf("abcdefghijklmnop", NULL));
    TEST_ASSERT_FALSE(config_set_with_intf(NULL, "abcdefghijklmnop"));
}

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    ut_init(ut_name, NULL, NULL);
    ut_setUp_tearDown(ut_name, NULL, NULL);

    RUN_TEST(test_valid_intf_accepted);
    RUN_TEST(test_input_intf_shell_metachars_rejected);
    RUN_TEST(test_output_intf_shell_metachars_rejected);
    RUN_TEST(test_intf_too_long_rejected);

    return ut_fini();
}
