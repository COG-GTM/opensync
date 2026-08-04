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

#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "unity.h"
#include "unit_test_utils.h"

#include "log.h"
#include "osp_dl.h"

#define TMP_CA "/tmp/test_osp_dl.ca"

static void ca_file_create(void)
{
    FILE *f = fopen(TMP_CA, "w");
    TEST_ASSERT_NOT_NULL(f);
    TEST_ASSERT_TRUE(fputs("-----BEGIN CERTIFICATE-----\n", f) >= 0);
    TEST_ASSERT_EQUAL_INT(0, fclose(f));
}

static void ca_file_remove(void)
{
    (void)unlink(TMP_CA);
}

/*
 * A present, readable CA file is the one that must be pinned.
 */
void test_osp_dl_ca_file_present(void)
{
    ca_file_create();
    TEST_ASSERT_EQUAL_STRING(TMP_CA, osp_dl_ca_file(TMP_CA));
    ca_file_remove();
}

/*
 * A missing CA file must not resolve: the caller has to fail the download
 * rather than fall back to the system trust store.
 */
void test_osp_dl_ca_file_missing(void)
{
    ca_file_remove();
    TEST_ASSERT_NULL(osp_dl_ca_file(TMP_CA));
}

/*
 * An unreadable CA file is as unusable as a missing one. Skipped when running
 * as root, where the mode bits do not deny access.
 */
void test_osp_dl_ca_file_unreadable(void)
{
    if (geteuid() == 0)
    {
        TEST_IGNORE_MESSAGE("running as root, file mode is not enforced");
        return;
    }

    ca_file_create();
    TEST_ASSERT_EQUAL_INT(0, chmod(TMP_CA, 0));
    TEST_ASSERT_NULL(osp_dl_ca_file(TMP_CA));
    ca_file_remove();
}

void test_osp_dl_ca_file_invalid(void)
{
    TEST_ASSERT_NULL(osp_dl_ca_file(NULL));
    TEST_ASSERT_NULL(osp_dl_ca_file(""));
}

int main(void)
{
    log_open("test_osp_dl", LOG_OPEN_STDOUT);
    log_severity_set(LOG_SEVERITY_ALERT);

    ut_init("test_osp_dl", NULL, NULL);

    RUN_TEST(test_osp_dl_ca_file_present);
    RUN_TEST(test_osp_dl_ca_file_missing);
    RUN_TEST(test_osp_dl_ca_file_unreadable);
    RUN_TEST(test_osp_dl_ca_file_invalid);

    ut_fini();
}
