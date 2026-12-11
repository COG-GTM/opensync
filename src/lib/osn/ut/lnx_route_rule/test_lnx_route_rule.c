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
#include <unistd.h>
#include <sys/socket.h>

#include "util.h"
#include "osn_route_rule.h"
#include "lnx_route_rule.h"
#include "unit_test_utils.h"
#include "unity.h"

#define MARKER_FILE "/tmp/test_lnx_route_rule_injected"

const char *ut_name = "lnx_route_rule_tests";

static void lnx_route_rule_setUp(void)
{
    unlink(MARKER_FILE);
}

static void lnx_route_rule_tearDown(void)
{
    unlink(MARKER_FILE);
}

/*
 * Only rule deletion is exercised: it builds the very same command as rule
 * addition, but leaves the host routing policy untouched even if run as root.
 */
static void rule_cfg_init(osn_route_rule_cfg_t *cfg)
{
    memset(cfg, 0, sizeof(*cfg));
    cfg->rc_addr_family = AF_INET;
    cfg->rc_priority = 31337;
    cfg->rc_type = OSN_ROUTERULE_TYPE_UNICAST;
}

void test_iif_shell_injection_not_executed(void)
{
    lnx_route_rule_t rr;
    osn_route_rule_cfg_t cfg;

    rule_cfg_init(&cfg);
    STRSCPY(cfg.rc_selector.rs_input_if, "x$(touch " MARKER_FILE ")");

    lnx_route_rule_init(&rr);
    lnx_route_rule_remove(&rr, &cfg);
    lnx_route_rule_fini(&rr);

    TEST_ASSERT_TRUE_MESSAGE(access(MARKER_FILE, F_OK) != 0, "Shell payload in rs_input_if was executed");
}

void test_oif_shell_injection_not_executed(void)
{
    lnx_route_rule_t rr;
    osn_route_rule_cfg_t cfg;

    rule_cfg_init(&cfg);
    STRSCPY(cfg.rc_selector.rs_output_if, "lo$(touch " MARKER_FILE ")");

    lnx_route_rule_init(&rr);
    lnx_route_rule_remove(&rr, &cfg);
    lnx_route_rule_fini(&rr);

    TEST_ASSERT_TRUE_MESSAGE(access(MARKER_FILE, F_OK) != 0, "Shell payload in rs_output_if was executed");
}

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    ut_init(ut_name, NULL, NULL);
    ut_setUp_tearDown(ut_name, lnx_route_rule_setUp, lnx_route_rule_tearDown);

    RUN_TEST(test_iif_shell_injection_not_executed);
    RUN_TEST(test_oif_shell_injection_not_executed);

    return ut_fini();
}
