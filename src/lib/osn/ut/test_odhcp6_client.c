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

#include "unity.h"
#include "unit_test_utils.h"

#include "../src/linux/odhcp6_client.c"

static const char *test_name = "osn_odhcp6_client_tests";

void
test_odhcp6_client_tag_from_str_known(void)
{
    TEST_ASSERT_EQUAL_INT(5, odhcp6_client_tag_from_str("ADDRESSES"));
    TEST_ASSERT_EQUAL_INT(23, odhcp6_client_tag_from_str("RDNSS"));
    TEST_ASSERT_EQUAL_INT(0, odhcp6_client_tag_from_str("OPTION_0"));
    TEST_ASSERT_EQUAL_INT(OSN_DHCP_OPTIONS_MAX - 1, odhcp6_client_tag_from_str("OPTION_255"));
    TEST_ASSERT_EQUAL_INT(-1, odhcp6_client_tag_from_str("UNKNOWN"));
}

void
test_odhcp6_client_tag_from_str_out_of_range(void)
{
    /* Option codes that would index past d6c_recv_options[] */
    TEST_ASSERT_EQUAL_INT(-1, odhcp6_client_tag_from_str("OPTION_256"));
    TEST_ASSERT_EQUAL_INT(-1, odhcp6_client_tag_from_str("OPTION_4096"));
    TEST_ASSERT_EQUAL_INT(-1, odhcp6_client_tag_from_str("OPTION_65535"));
    TEST_ASSERT_EQUAL_INT(-1, odhcp6_client_tag_from_str("OPTION_0x1000"));
    TEST_ASSERT_EQUAL_INT(-1, odhcp6_client_tag_from_str("OPTION_99999999999"));
    TEST_ASSERT_EQUAL_INT(-1, odhcp6_client_tag_from_str("OPTION_-1"));
    TEST_ASSERT_EQUAL_INT(-1, odhcp6_client_tag_from_str("OPTION_abc"));
    TEST_ASSERT_EQUAL_INT(-1, odhcp6_client_tag_from_str("OPTION_"));
}

int
main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    ut_init(test_name, NULL, NULL);
    ut_setUp_tearDown(test_name, NULL, NULL);

    RUN_TEST(test_odhcp6_client_tag_from_str_known);
    RUN_TEST(test_odhcp6_client_tag_from_str_out_of_range);

    return ut_fini();
}
