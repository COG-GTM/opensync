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
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <string.h>
#include <unistd.h>

#include "unit_test_utils.h"
#include "unity.h"

#include "revssh_dropbear.c"

#define MARKER_FILE "/tmp/test_revssh_injected"
#define FAKE_BIN_DIR "/tmp/test_revssh_bin"
#define FAKE_ARGS_FILE "/tmp/test_revssh_args"

const char *ut_name = "revssh_tests";

static revssh_t *g_revssh;

/*
 * A fake dbclient placed first in PATH records the arguments it was called
 * with, one per line, so the tests can check what the command received.
 */
static void fake_bin_install(void)
{
    FILE *f;

    mkdir(FAKE_BIN_DIR, 0755);
    f = fopen(FAKE_BIN_DIR "/dbclient", "w");
    TEST_ASSERT_NOT_NULL(f);
    fputs("#!/bin/sh\nprintf '%s\\n' \"$@\" > " FAKE_ARGS_FILE "\n", f);
    fclose(f);
    chmod(FAKE_BIN_DIR "/dbclient", 0755);

    setenv("PATH", FAKE_BIN_DIR ":/usr/sbin:/usr/bin:/sbin:/bin", 1);
}

static void fake_bin_remove(void)
{
    unlink(FAKE_BIN_DIR "/dbclient");
    rmdir(FAKE_BIN_DIR);
    unlink(FAKE_ARGS_FILE);
}

static bool fake_bin_got_arg(const char *arg)
{
    char line[256];
    bool found = false;
    FILE *f;

    f = fopen(FAKE_ARGS_FILE, "r");
    if (f == NULL) return false;

    while (!found && fgets(line, sizeof(line), f) != NULL)
    {
        line[strcspn(line, "\n")] = '\0';
        found = (strcmp(line, arg) == 0);
    }
    fclose(f);

    return found;
}

static void revssh_setUp(void)
{
    unlink(MARKER_FILE);
    unlink(FAKE_ARGS_FILE);
    g_revssh = revssh_new();
    TEST_ASSERT_NOT_NULL(g_revssh);
}

static void revssh_tearDown(void)
{
    if (g_revssh != NULL)
    {
        revssh_del(g_revssh);
        g_revssh = NULL;
    }
    unlink(MARKER_FILE);
    unlink(FAKE_ARGS_FILE);
}

static void loop_timeout_cb(struct ev_loop *loop, ev_timer *w, int revents)
{
    ev_break(loop, EVBREAK_ALL);
}

static void run_loop(double seconds)
{
    ev_timer timer;

    ev_timer_init(&timer, loop_timeout_cb, seconds, 0.0);
    ev_timer_start(EV_DEFAULT, &timer);
    ev_run(EV_DEFAULT, 0);
    ev_timer_stop(EV_DEFAULT, &timer);
}

void test_server_params_valid_accepted(void)
{
    TEST_ASSERT_TRUE(revssh_server_params_set(g_revssh, "revssh.example.com", 2222, "opensync_user"));
    TEST_ASSERT_TRUE(revssh_server_params_set(g_revssh, "192.0.2.10", 22, "root"));
    TEST_ASSERT_TRUE(revssh_server_params_set(g_revssh, "2001:db8::1", 22, "user.name-1"));
    TEST_ASSERT_TRUE(revssh_server_params_set(g_revssh, "fe80::1%br-home", 22, "root"));
    TEST_ASSERT_TRUE(revssh_server_params_set(g_revssh, "revssh.example.com.", 22, "root"));
}

void test_server_host_shell_metachars_rejected(void)
{
    TEST_ASSERT_FALSE(revssh_server_params_set(g_revssh, "x$(touch " MARKER_FILE ")", 22, "root"));
    TEST_ASSERT_FALSE(revssh_server_params_set(g_revssh, "example.com;reboot", 22, "root"));
    TEST_ASSERT_FALSE(revssh_server_params_set(g_revssh, "example.com other", 22, "root"));
}

void test_server_user_shell_metachars_rejected(void)
{
    TEST_ASSERT_FALSE(revssh_server_params_set(g_revssh, "example.com", 22, "`touch " MARKER_FILE "`"));
    TEST_ASSERT_FALSE(revssh_server_params_set(g_revssh, "example.com", 22, "root|reboot"));
    TEST_ASSERT_FALSE(revssh_server_params_set(g_revssh, "example.com", 22, "a b"));
}

void test_server_params_option_injection_rejected(void)
{
    TEST_ASSERT_FALSE(revssh_server_params_set(g_revssh, "-J/bin/sh", 22, "root"));
    TEST_ASSERT_FALSE(revssh_server_params_set(g_revssh, "example.com", 22, "-oProxyCommand=x"));
    TEST_ASSERT_FALSE(revssh_server_params_set(g_revssh, "", 22, "root"));
    TEST_ASSERT_FALSE(revssh_server_params_set(g_revssh, "example.com", 22, ""));
}

/* Even if a malicious value reaches the client start, it must not be run by the shell. */
void test_client_start_host_not_shell_expanded(void)
{
    FREE(g_revssh->rs_server_host);
    FREE(g_revssh->rs_server_user);
    g_revssh->rs_server_host = STRDUP("x$(touch " MARKER_FILE ")");
    g_revssh->rs_server_user = STRDUP("`touch " MARKER_FILE "`");

    revssh_dropbear_client_start(g_revssh, 0);
    run_loop(2.0);
    revssh_dropbear_client_stop(g_revssh);

    TEST_ASSERT_TRUE_MESSAGE(access(MARKER_FILE, F_OK) != 0, "Shell payload in server host/user was executed");
    TEST_ASSERT_TRUE_MESSAGE(fake_bin_got_arg("`touch " MARKER_FILE "`"), "dbclient did not get server user verbatim");
    TEST_ASSERT_TRUE_MESSAGE(fake_bin_got_arg("x$(touch " MARKER_FILE ")"), "dbclient did not get server host verbatim");
    TEST_ASSERT_TRUE(fake_bin_got_arg(g_revssh->rs_keyfile));
}

int main(int argc, char *argv[])
{
    (void)argc;
    (void)argv;

    ut_init(ut_name, fake_bin_install, fake_bin_remove);
    ut_setUp_tearDown(ut_name, revssh_setUp, revssh_tearDown);

    RUN_TEST(test_server_params_valid_accepted);
    RUN_TEST(test_server_host_shell_metachars_rejected);
    RUN_TEST(test_server_user_shell_metachars_rejected);
    RUN_TEST(test_server_params_option_injection_rejected);
    RUN_TEST(test_client_start_host_not_shell_expanded);

    return ut_fini();
}
