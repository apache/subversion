/*
 * redirect-test.c:  tests stdio redirection for command-line tools
 *
 * ====================================================================
 *    Licensed to the Apache Software Foundation (ASF) under one
 *    or more contributor license agreements.  See the NOTICE file
 *    distributed with this work for additional information
 *    regarding copyright ownership.  The ASF licenses this file
 *    to you under the Apache License, Version 2.0 (the
 *    "License"); you may not use this file except in compliance
 *    with the License.  You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 *    Unless required by applicable law or agreed to in writing,
 *    software distributed under the License is distributed on an
 *    "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
 *    KIND, either express or implied.  See the License for the
 *    specific language governing permissions and limitations
 *    under the License.
 * ====================================================================
 */

/* ====================================================================
   To add tests, look toward the bottom of this file.

*/



#include <stdio.h>
#include <string.h>

#include <apr_file_io.h>
#include <apr_getopt.h>
#include <apr_pools.h>

#include "svn_error.h"
#include "private/svn_cmdline_private.h"
#include "private/svn_opt_private.h"

#include "../svn_test.h"


/* Like SVN_ERR_W but for apr_status_t. */
#define APR_ERR_W(status, message)                             \
  do {                                                         \
    const apr_status_t s_t_a_t_u_s__ = (status);               \
    if (s_t_a_t_u_s__ != APR_SUCCESS)                          \
      return svn_error_create(s_t_a_t_u_s__, NULL, (message)); \
  } while(0)


/* Standard buffer size for all tests. */
#define BUFFER_SIZE (100)

/* Save the standard stream file handles so that we can restore them later. */
static svn_error_t *
save_standard_streams(apr_file_t **saved_stdin,
                      apr_file_t **saved_stdout,
                      apr_file_t **saved_stderr,
                      apr_pool_t *pool)
{
  apr_file_t *temp;

  if (saved_stdin)
    {
      APR_ERR_W(apr_file_open_stdin(&temp, pool), "apr open stdin");
      APR_ERR_W(apr_file_dup(saved_stdin, temp, pool), "apr dup stdin");
    }
  if (saved_stdout)
    {
      APR_ERR_W(apr_file_open_stdout(&temp, pool), "apr open stdout");
      APR_ERR_W(apr_file_dup(saved_stdout, temp, pool), "apr dup stdout");
    }
  if (saved_stderr)
    {
      APR_ERR_W(apr_file_open_stderr(&temp, pool), "apr open stderr");
      APR_ERR_W(apr_file_dup(saved_stderr, temp, pool), "apr dup stderr");
    }
  return SVN_NO_ERROR;
}

/* Restore the standard stream file handles so that stdio works again. */
static svn_error_t *
restore_standard_streams(apr_file_t *saved_stdin,
                         apr_file_t *saved_stdout,
                         apr_file_t *saved_stderr,
                         apr_pool_t *pool)
{
  apr_file_t *temp;

  if (saved_stdin)
    {
      APR_ERR_W(apr_file_open_stdin(&temp, pool), "apr open stdin");
      APR_ERR_W(apr_file_dup2(temp, saved_stdin, pool), "apr dup2 stdin");
    }
  if (saved_stdout)
    {
      APR_ERR_W(apr_file_open_stdout(&temp, pool), "apr open stdout");
      APR_ERR_W(apr_file_dup2(temp, saved_stdout, pool), "apr dup2 stdout");
    }
  if (saved_stderr)
    {
      APR_ERR_W(apr_file_open_stderr(&temp, pool), "apr open stderr");
      APR_ERR_W(apr_file_dup2(temp, saved_stderr, pool), "apr dup2 stderr");
    }

  return SVN_NO_ERROR;
}

/* Redirect standard streams as if parsing the command line. */
static svn_error_t *
redirect_standard_streams(int argc, const char *argv[], apr_pool_t *pool)
{
  static const apr_getopt_option_t redirect_options[] = {
    SVN_OPT__DECLARE_REDIRECT_ALL,
    {0}
  };

  return svn_error_trace(
      svn_cmdline__parse_redirect_options(
          argc, argv, redirect_options, FALSE, pool));
}

static svn_error_t *
read_file_contents(const char **contents, const char *path, apr_pool_t *pool)
{
  apr_file_t *file;
  apr_size_t nbytes;
  svn_boolean_t eof;
  char *buffer;

  SVN_ERR(svn_io_file_open(&file, path,
                           APR_READ | APR_BINARY | APR_BUFFERED,
                           APR_OS_DEFAULT, pool));

  buffer = apr_pcalloc(pool, BUFFER_SIZE + 1);
  SVN_ERR(svn_io_file_read_full2(file, buffer, BUFFER_SIZE, &nbytes, &eof, pool));
  SVN_TEST_ASSERT(eof);
  SVN_TEST_ASSERT(nbytes <= BUFFER_SIZE);
  buffer[nbytes] = '\0';
  SVN_ERR(svn_io_file_close(file, pool));
  *contents = buffer;
  return SVN_NO_ERROR;
}

static svn_error_t *
write_file_contents(const char *contents, apr_size_t size,
                    const char *path, apr_pool_t *pool)
{
  apr_file_t *file;
  apr_size_t nbytes;

  SVN_ERR(svn_io_file_open(&file, path,
                           APR_WRITE | APR_CREATE | APR_BINARY | APR_BUFFERED,
                           APR_OS_DEFAULT, pool));
  SVN_ERR(svn_io_file_write_full(file, contents, size, &nbytes, pool));
  SVN_TEST_INT_ASSERT(nbytes, size);
  SVN_ERR(svn_io_file_close(file, pool));
  return SVN_NO_ERROR;
}

static svn_error_t *
read_file_from_start(apr_size_t *bytes_read,
                     apr_file_t *file,
                     char *buffer, apr_size_t len,
                     apr_pool_t *pool)
{
  svn_boolean_t eof;
  apr_off_t pos = 0;

  SVN_ERR(svn_io_file_seek(file, APR_SET, &pos, 0));
  SVN_TEST_INT_ASSERT(pos, 0);
  SVN_ERR(svn_io_file_read_full2(file, buffer, len, bytes_read, &eof, pool));
  SVN_TEST_ASSERT(eof);
  SVN_TEST_ASSERT(len > *bytes_read);
  buffer[*bytes_read] = '\0';
  return SVN_NO_ERROR;
}

static svn_error_t *
write_file_at_start(apr_file_t *file,
                    const void *data, apr_size_t len,
                    apr_pool_t *pool)
{
  apr_size_t nbytes;
  apr_off_t pos = 0;

  SVN_ERR(svn_io_file_seek(file, APR_SET, &pos, 0));
  SVN_TEST_INT_ASSERT(pos, 0);
  SVN_ERR(svn_io_file_write_full(file, data, len, &nbytes, pool));
  SVN_TEST_UINT_ASSERT(nbytes, len);
  return SVN_NO_ERROR;
}


static svn_error_t *
common_redirect_in_test(const char *test_name, const char *option,
                        apr_pool_t *pool)
{
  const char *test_dir_path;
  const char *std_file_path;
  apr_file_t *file;

  const char *test_1 = apr_psprintf(pool, "%s test 1 data\n", test_name);
  const apr_size_t test_1_len = strlen(test_1);
  char *buffer = apr_palloc(pool, BUFFER_SIZE + 1);
  apr_size_t nbytes;
  int rv;

  SVN_ERR(svn_test_make_sandbox_dir(&test_dir_path, test_name, pool));
  std_file_path = svn_dirent_join(test_dir_path, "redirected", pool);
  SVN_ERR(write_file_contents(test_1, test_1_len, std_file_path, pool));
  {
    const char *argv[] = {test_name, option, std_file_path, NULL};
    SVN_ERR(redirect_standard_streams(3, argv, pool));
  }

  /* Read through the stdio stream. */
  rv = fseek(stdin, 0, SEEK_SET);
  SVN_TEST_INT_ASSERT(rv, 0);
  SVN_TEST_INT_ASSERT(ftell(stdin), 0);
  nbytes = fread(buffer, 1, BUFFER_SIZE, stdin);
  SVN_TEST_UINT_ASSERT(nbytes, test_1_len);
  buffer[nbytes] = '\0';
  SVN_TEST_STRING_ASSERT(buffer, test_1);

  /* Read throgh the APR standard stream handle, rewinding it first. */
  APR_ERR_W(apr_file_open_stdin(&file, pool), "apr open stdin");
  SVN_ERR(read_file_from_start(&nbytes, file, buffer, BUFFER_SIZE, pool));
  SVN_TEST_INT_ASSERT(nbytes, test_1_len);
  SVN_TEST_STRING_ASSERT(buffer, test_1);

  return SVN_NO_ERROR;
}


static svn_error_t *
common_redirect_out_test(
    const char *test_name, const char *option, FILE* stream,
    apr_status_t (APR_THREAD_FUNC *open_std_stream)(apr_file_t**, apr_pool_t*),
    apr_pool_t *pool)
{
  const char *test_dir_path;
  const char *std_file_path;
  apr_file_t *file;

  const char *test_1 = apr_psprintf(pool, "%s test 1 data\n", test_name);
  const apr_size_t test_1_len = strlen(test_1);
  const char *test_2 = apr_psprintf(pool, "%s test 2 more data\n", test_name);
  const apr_size_t test_2_len = strlen(test_2);
  const char *contents;
  int rv;

  SVN_ERR(svn_test_make_sandbox_dir(&test_dir_path, test_name, pool));
  std_file_path = svn_dirent_join(test_dir_path, "redirected", pool);
  {
    const char *argv[] = {test_name, option, std_file_path, NULL};
    SVN_ERR(redirect_standard_streams(3, argv, pool));
  }

  /* Write through the stdio stream. */
  rv = fprintf(stream, "%s", test_1);
  SVN_TEST_UINT_ASSERT(rv, test_1_len);
  rv = fflush(stream);
  SVN_TEST_INT_ASSERT(rv, 0);

  /* Check the file's contents. */
  SVN_ERR(read_file_contents(&contents, std_file_path, pool));
  SVN_TEST_STRING_ASSERT(contents, test_1);

  /* Write throgh the APR standard stream handle, rewinding it first. */
  APR_ERR_W(open_std_stream(&file, pool), "apr open std stream");
  SVN_ERR(write_file_at_start(file, test_2, test_2_len, pool));

  /* Check the file's contents again. */
  SVN_ERR(read_file_contents(&contents, std_file_path, pool));
  SVN_TEST_STRING_ASSERT(contents, test_2);

  return SVN_NO_ERROR;
}


static svn_error_t *
test_redirect_opt_input(const svn_test_opts_t *opts, apr_pool_t *pool)
{
  apr_file_t *saved_stdin;
  svn_error_t *err, *restorerr;

  SVN_ERR(save_standard_streams(&saved_stdin, NULL, NULL, pool));
  err = common_redirect_in_test("test_redirect_opt_input", "--input", pool);

  restorerr = restore_standard_streams(saved_stdin, NULL, NULL, pool);
  return svn_error_compose_create(err, restorerr);
}

static svn_error_t *
test_redirect_opt_stdin(const svn_test_opts_t *opts, apr_pool_t *pool)
{
  apr_file_t *saved_stdin;
  svn_error_t *err, *restorerr;

  SVN_ERR(save_standard_streams(&saved_stdin, NULL, NULL, pool));
  err = common_redirect_in_test("test_redirect_opt_stdin", "--stdin", pool);

  restorerr = restore_standard_streams(saved_stdin, NULL, NULL, pool);
  return svn_error_compose_create(err, restorerr);
}

static svn_error_t *
test_redirect_opt_o(const svn_test_opts_t *opts, apr_pool_t *pool)
{
  apr_file_t *saved_stdout;
  svn_error_t *err, *restorerr;

  SVN_ERR(save_standard_streams(NULL, &saved_stdout, NULL, pool));
  err = common_redirect_out_test(
      "test_redirect_opt_o", "-o", stdout,
      apr_file_open_stdout, pool);

  restorerr = restore_standard_streams(NULL, saved_stdout, NULL, pool);
  return svn_error_compose_create(err, restorerr);
}

static svn_error_t *
test_redirect_opt_output(const svn_test_opts_t *opts, apr_pool_t *pool)
{
  apr_file_t *saved_stdout;
  svn_error_t *err, *restorerr;

  SVN_ERR(save_standard_streams(NULL, &saved_stdout, NULL, pool));
  err = common_redirect_out_test(
      "test_redirect_opt_output", "--output", stdout,
      apr_file_open_stdout, pool);

  restorerr = restore_standard_streams(NULL, saved_stdout, NULL, pool);
  return svn_error_compose_create(err, restorerr);
}

static svn_error_t *
test_redirect_opt_stdout(const svn_test_opts_t *opts, apr_pool_t *pool)
{
  apr_file_t *saved_stdout;
  svn_error_t *err, *restorerr;

  SVN_ERR(save_standard_streams(NULL, &saved_stdout, NULL, pool));
  err = common_redirect_out_test(
      "test_redirect_opt_stdout", "--stdout", stdout,
      apr_file_open_stdout, pool);

  restorerr = restore_standard_streams(NULL, saved_stdout, NULL, pool);
  return svn_error_compose_create(err, restorerr);
}

static svn_error_t *
test_redirect_opt_errors(const svn_test_opts_t *opts, apr_pool_t *pool)
{
  apr_file_t *saved_stderr;
  svn_error_t *err, *restorerr;

  SVN_ERR(save_standard_streams(NULL, NULL, &saved_stderr, pool));
  err = common_redirect_out_test(
      "test_redirect_opt_errors", "--errors", stderr,
      apr_file_open_stderr, pool);

  restorerr = restore_standard_streams(NULL, NULL, saved_stderr, pool);
  return svn_error_compose_create(err, restorerr);
}

static svn_error_t *
test_redirect_opt_stderr(const svn_test_opts_t *opts, apr_pool_t *pool)
{
  apr_file_t *saved_stderr;
  svn_error_t *err, *restorerr;

  SVN_ERR(save_standard_streams(NULL, NULL, &saved_stderr, pool));
  err = common_redirect_out_test(
      "test_redirect_opt_stderr", "--stderr", stderr,
      apr_file_open_stderr, pool);

  restorerr = restore_standard_streams(NULL, NULL, saved_stderr, pool);
  return svn_error_compose_create(err, restorerr);
}


static svn_error_t *
redirect_stderr_to_stdout_test(apr_pool_t *pool)
{
  const char *test_name = "test_redirect_stderr_to_stdout";
  const char *test_dir_path;
  const char *std_file_path;
  apr_file_t *file;

  const char *test_1 = "stdout test data\n";
  const apr_size_t test_1_len = strlen(test_1);
  const char *test_2 = "stderr test data\n";
  const apr_size_t test_2_len = strlen(test_2);
  const char *combined = apr_pstrcat(pool, test_1, test_2, SVN_VA_NULL);
  const char *contents;
  apr_size_t nbytes;
  int rv;

  SVN_ERR(svn_test_make_sandbox_dir(&test_dir_path, test_name, pool));
  std_file_path = svn_dirent_join(test_dir_path, "redirected", pool);
  {
    const char *argv[] = {
      test_name,
      "--stdout", std_file_path,
      "--stderr", "-",
      NULL};
    SVN_ERR(redirect_standard_streams(5, argv, pool));
  }

  /* Write through the stdio streams. */
  /* stdout first */
  rv = fprintf(stdout, "%s", test_1);
  SVN_TEST_UINT_ASSERT(rv, test_1_len);
  rv = fflush(stdout);
  SVN_TEST_INT_ASSERT(rv, 0);

  /* stderr first */
  rv = fprintf(stderr, "%s", test_2);
  SVN_TEST_UINT_ASSERT(rv, test_2_len);
  rv = fflush(stderr);
  SVN_TEST_INT_ASSERT(rv, 0);

  /* Check the file's contents. */
  combined = apr_pstrcat(pool, test_1, test_2, SVN_VA_NULL);
  SVN_ERR(read_file_contents(&contents, std_file_path, pool));
  SVN_TEST_STRING_ASSERT(contents, combined);

  /* Write throgh the APR standard stream handles. */
  /* stderr first */
  APR_ERR_W(apr_file_open_stderr(&file, pool), "apr open stderr");
  SVN_ERR(write_file_at_start(file, test_2, test_2_len, pool));

  /* stdout second */
  APR_ERR_W(apr_file_open_stdout(&file, pool), "apr open stdout");
  SVN_ERR(svn_io_file_write_full(file, test_1, test_1_len, &nbytes, pool));
  SVN_TEST_UINT_ASSERT(nbytes, test_1_len);

  /* Check the file's contents again. */
  combined = apr_pstrcat(pool, test_2, test_1, SVN_VA_NULL);
  SVN_ERR(read_file_contents(&contents, std_file_path, pool));
  SVN_TEST_STRING_ASSERT(contents, combined);

  return SVN_NO_ERROR;
}

static svn_error_t *
test_redirect_stderr_to_stdout(const svn_test_opts_t *opts, apr_pool_t *pool)
{
  apr_file_t *saved_stdout, *saved_stderr;
  svn_error_t *err, *restorerr;

  SVN_ERR(save_standard_streams(NULL, &saved_stdout, &saved_stderr, pool));
  err = redirect_stderr_to_stdout_test(pool);

  restorerr = restore_standard_streams(NULL, saved_stdout, saved_stderr, pool);
  return svn_error_compose_create(err, restorerr);
}


/*
   ====================================================================
   If you add a new test to this file, update this array.

   (These globals are required by our included main())
*/

/* An array of all test functions */

static int max_threads = 1;

static struct svn_test_descriptor_t test_funcs[] =
  {
    SVN_TEST_NULL,
    SVN_TEST_OPTS_PASS(test_redirect_opt_input,
                       "test redirect option --input"),
    SVN_TEST_OPTS_PASS(test_redirect_opt_stdin,
                       "test redirect option --stdin"),
    SVN_TEST_OPTS_PASS(test_redirect_opt_o,
                       "test redirect option -o"),
    SVN_TEST_OPTS_PASS(test_redirect_opt_output,
                       "test redirect option --output"),
    SVN_TEST_OPTS_PASS(test_redirect_opt_stdout,
                       "test redirect option --stdout"),
    SVN_TEST_OPTS_PASS(test_redirect_opt_errors,
                       "test redirect option --errors"),
    SVN_TEST_OPTS_PASS(test_redirect_opt_stderr,
                       "test redirect option --stderr"),
    SVN_TEST_OPTS_PASS(test_redirect_stderr_to_stdout,
                       "test redirect stderr to stdout"),
    SVN_TEST_NULL
  };

SVN_TEST_MAIN
