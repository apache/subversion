/*
 * deprecated.c:  holding file for all deprecated APIs.
 *                "we can't lose 'em, but we can shun 'em!"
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

/* We define this here to remove any further warnings about the usage of
   deprecated functions in this file. */
#define SVN_DEPRECATED

#include "svn_hash.h"
#include "svn_ra.h"
#include "svn_path.h"
#include "svn_compat.h"
#include "svn_props.h"
#include "svn_pools.h"

#include "private/svn_fspath.h"
#include "private/svn_mergeinfo_private.h"
#include "private/svn_subr_private.h"

#include "ra_loader.h"

/* Declarations of the init functions for the available RA libraries. */
#include "../libsvn_ra_local/ra_init.h"
#include "../libsvn_ra_svn/ra_init.h"
#include "../libsvn_ra_serf/ra_init.h"

#include "svn_private_config.h"




/*** From ra_loader.c ***/
/*** Compatibility Wrappers ***/

/* Wrap @c svn_ra_reporter3_t in an interface that looks like
   @c svn_ra_reporter2_t, for compatibility with functions that take
   the latter.  This shields the ra-specific implementations from
   worrying about what kind of reporter they're dealing with.

   This code does not live in wrapper_template.h because that file is
   about the big changeover from a vtable-style to function-style
   interface, and does not contain the post-changeover interfaces
   that we are compatiblizing here.

   This code looks like it duplicates code in libsvn_wc/adm_crawler.c,
   but in fact it does not.  That code makes old things look like new
   things; this code makes a new thing look like an old thing. */

/* Baton for abovementioned wrapping. */
struct reporter_3in2_baton {
  const svn_ra_reporter3_t *reporter3;
  void *reporter3_baton;
};

/* Wrap the corresponding svn_ra_reporter3_t field in an
   svn_ra_reporter2_t interface.  @a report_baton is a
   @c reporter_3in2_baton_t *. */
static svn_error_t *
set_path(void *report_baton,
         const char *path,
         svn_revnum_t revision,
         svn_boolean_t start_empty,
         const char *lock_token,
         apr_pool_t *pool)
{
  struct reporter_3in2_baton *b = report_baton;
  return b->reporter3->set_path(b->reporter3_baton,
                                path, revision, svn_depth_infinity,
                                start_empty, lock_token, pool);
}

/* Wrap the corresponding svn_ra_reporter3_t field in an
   svn_ra_reporter2_t interface.  @a report_baton is a
   @c reporter_3in2_baton_t *. */
static svn_error_t *
delete_path(void *report_baton,
            const char *path,
            apr_pool_t *pool)
{
  struct reporter_3in2_baton *b = report_baton;
  return b->reporter3->delete_path(b->reporter3_baton, path, pool);
}

/* Wrap the corresponding svn_ra_reporter3_t field in an
   svn_ra_reporter2_t interface.  @a report_baton is a
   @c reporter_3in2_baton_t *. */
static svn_error_t *
link_path(void *report_baton,
          const char *path,
          const char *url,
          svn_revnum_t revision,
          svn_boolean_t start_empty,
          const char *lock_token,
          apr_pool_t *pool)
{
  struct reporter_3in2_baton *b = report_baton;
  return b->reporter3->link_path(b->reporter3_baton,
                                 path, url, revision, svn_depth_infinity,
                                 start_empty, lock_token, pool);

}

/* Wrap the corresponding svn_ra_reporter3_t field in an
   svn_ra_reporter2_t interface.  @a report_baton is a
   @c reporter_3in2_baton_t *. */
static svn_error_t *
finish_report(void *report_baton,
              apr_pool_t *pool)
{
  struct reporter_3in2_baton *b = report_baton;
  return b->reporter3->finish_report(b->reporter3_baton, pool);
}

/* Wrap the corresponding svn_ra_reporter3_t field in an
   svn_ra_reporter2_t interface.  @a report_baton is a
   @c reporter_3in2_baton_t *. */
static svn_error_t *
abort_report(void *report_baton,
             apr_pool_t *pool)
{
  struct reporter_3in2_baton *b = report_baton;
  return b->reporter3->abort_report(b->reporter3_baton, pool);
}

/* Wrap svn_ra_reporter3_t calls in an svn_ra_reporter2_t interface.

   Note: For calls where the prototypes are exactly the same, we could
   avoid the pass-through overhead by using the function in the
   reporter returned from session->vtable->do_foo.  But the code would
   get a lot less readable, and the only benefit would be to shave a
   few instructions in a network-bound operation anyway.  So in
   delete_path(), finish_report(), and abort_report(), we cheerfully
   pass through to identical functions. */
static svn_ra_reporter2_t reporter_3in2_wrapper = {
  set_path,
  delete_path,
  link_path,
  finish_report,
  abort_report
};

svn_error_t *svn_ra_open4(svn_ra_session_t **session_p,
                          const char **corrected_url_p,
                          const char *repos_URL,
                          const char *uuid,
                          const svn_ra_callbacks2_t *callbacks,
                          void *callback_baton,
                          apr_hash_t *config,
                          apr_pool_t *pool)
{
  return svn_ra_open5(session_p, corrected_url_p, NULL, repos_URL, uuid,
                      callbacks, callback_baton, config, pool);
}

svn_error_t *svn_ra_open3(svn_ra_session_t **session_p,
                          const char *repos_URL,
                          const char *uuid,
                          const svn_ra_callbacks2_t *callbacks,
                          void *callback_baton,
                          apr_hash_t *config,
                          apr_pool_t *pool)
{
  return svn_ra_open4(session_p, NULL, repos_URL, uuid,
                      callbacks, callback_baton, config, pool);
}

svn_error_t *svn_ra_open2(svn_ra_session_t **session_p,
                          const char *repos_URL,
                          const svn_ra_callbacks2_t *callbacks,
                          void *callback_baton,
                          apr_hash_t *config,
                          apr_pool_t *pool)
{
  return svn_ra_open3(session_p, repos_URL, NULL,
                      callbacks, callback_baton, config, pool);
}

svn_error_t *svn_ra_open(svn_ra_session_t **session_p,
                         const char *repos_URL,
                         const svn_ra_callbacks_t *callbacks,
                         void *callback_baton,
                         apr_hash_t *config,
                         apr_pool_t *pool)
{
  /* Deprecated function. Copy the contents of the svn_ra_callbacks_t
     to a new svn_ra_callbacks2_t and call svn_ra_open2(). */
  svn_ra_callbacks2_t *callbacks2;
  SVN_ERR(svn_ra_create_callbacks(&callbacks2, pool));
  callbacks2->open_tmp_file = callbacks->open_tmp_file;
  callbacks2->auth_baton = callbacks->auth_baton;
  callbacks2->get_wc_prop = callbacks->get_wc_prop;
  callbacks2->set_wc_prop = callbacks->set_wc_prop;
  callbacks2->push_wc_prop = callbacks->push_wc_prop;
  callbacks2->invalidate_wc_props = callbacks->invalidate_wc_props;
  callbacks2->progress_func = NULL;
  callbacks2->progress_baton = NULL;
  return svn_ra_open2(session_p, repos_URL,
                      callbacks2, callback_baton,
                      config, pool);
}

/* Read session path - session URL relative to the repository root. */
static svn_error_t *
get_session_path(svn_ra_session_t *session,
                 const char **path_p,
                 apr_pool_t *pool)
{
  const char *session_url, *repos_root;

  SVN_ERR(svn_ra_get_session_url(session, &session_url, pool));
  SVN_ERR(svn_ra_get_repos_root2(session, &repos_root, pool));

  *path_p = svn_uri_skip_ancestor(repos_root, session_url, pool);
  return SVN_NO_ERROR;
}

svn_error_t *svn_ra_change_rev_prop(svn_ra_session_t *session,
                                    svn_revnum_t rev,
                                    const char *name,
                                    const svn_string_t *value,
                                    apr_pool_t *pool)
{
  return svn_ra_change_rev_prop2(session, rev, name, NULL, value, pool);
}

svn_error_t *svn_ra_get_commit_editor3(svn_ra_session_t *session,
                                       const svn_delta_editor_t **editor,
                                       void **edit_baton,
                                       apr_hash_t *revprop_table,
                                       svn_commit_callback2_t commit_callback,
                                       void *commit_baton,
                                       apr_hash_t *lock_tokens,
                                       svn_boolean_t keep_locks,
                                       apr_pool_t *pool)
{
  const char *session_path;
  SVN_ERR(get_session_path(session, &session_path, pool));

  return svn_error_trace(
      svn_ra_get_commit_editor4(session, editor, edit_baton,
                                session_path, revprop_table,
                                commit_callback, commit_baton,
                                lock_tokens, keep_locks, pool)
      );
}

svn_error_t *svn_ra_get_commit_editor2(svn_ra_session_t *session,
                                       const svn_delta_editor_t **editor,
                                       void **edit_baton,
                                       const char *log_msg,
                                       svn_commit_callback2_t commit_callback,
                                       void *commit_baton,
                                       apr_hash_t *lock_tokens,
                                       svn_boolean_t keep_locks,
                                       apr_pool_t *pool)
{
  apr_hash_t *revprop_table = apr_hash_make(pool);
  if (log_msg)
    svn_hash_sets(revprop_table, SVN_PROP_REVISION_LOG,
                  svn_string_create(log_msg, pool));
  return svn_ra_get_commit_editor3(session, editor, edit_baton, revprop_table,
                                   commit_callback, commit_baton,
                                   lock_tokens, keep_locks, pool);
}

svn_error_t *svn_ra_get_commit_editor(svn_ra_session_t *session,
                                      const svn_delta_editor_t **editor,
                                      void **edit_baton,
                                      const char *log_msg,
                                      svn_commit_callback_t callback,
                                      void *callback_baton,
                                      apr_hash_t *lock_tokens,
                                      svn_boolean_t keep_locks,
                                      apr_pool_t *pool)
{
  svn_commit_callback2_t callback2;
  void *callback2_baton;

  svn_compat_wrap_commit_callback(&callback2, &callback2_baton,
                                  callback, callback_baton,
                                  pool);

  return svn_ra_get_commit_editor2(session, editor, edit_baton,
                                   log_msg, callback2,
                                   callback2_baton, lock_tokens,
                                   keep_locks, pool);
}

svn_error_t *
svn_ra_do_diff3(svn_ra_session_t *session,
                const svn_ra_reporter3_t **reporter,
                void **report_baton,
                svn_revnum_t revision,
                const char *diff_target,
                svn_depth_t depth,
                svn_boolean_t ignore_ancestry,
                svn_boolean_t text_deltas,
                const char *versus_url,
                const svn_delta_editor_t *diff_editor,
                void *diff_baton,
                apr_pool_t *pool)
{
  const char *session_path;
  SVN_ERR_ASSERT(svn_path_is_empty(diff_target)
                 || svn_path_is_single_path_component(diff_target));
  SVN_ERR(get_session_path(session, &session_path, pool));

  return session->vtable->do_diff(session, reporter, report_baton,
                                  session_path, revision, diff_target,
                                  depth, ignore_ancestry, text_deltas,
                                  versus_url, diff_editor, diff_baton, pool);
}

svn_error_t *svn_ra_do_diff2(svn_ra_session_t *session,
                             const svn_ra_reporter2_t **reporter,
                             void **report_baton,
                             svn_revnum_t revision,
                             const char *diff_target,
                             svn_boolean_t recurse,
                             svn_boolean_t ignore_ancestry,
                             svn_boolean_t text_deltas,
                             const char *versus_url,
                             const svn_delta_editor_t *diff_editor,
                             void *diff_baton,
                             apr_pool_t *pool)
{
  struct reporter_3in2_baton *b = apr_palloc(pool, sizeof(*b));
  SVN_ERR_ASSERT(svn_path_is_empty(diff_target)
                 || svn_path_is_single_path_component(diff_target));
  *reporter = &reporter_3in2_wrapper;
  *report_baton = b;
  return svn_ra_do_diff3(session,
                         &(b->reporter3), &(b->reporter3_baton),
                         revision, diff_target,
                         SVN_DEPTH_INFINITY_OR_FILES(recurse),
                         ignore_ancestry, text_deltas, versus_url,
                         diff_editor, diff_baton, pool);
}

svn_error_t *svn_ra_do_diff(svn_ra_session_t *session,
                            const svn_ra_reporter2_t **reporter,
                            void **report_baton,
                            svn_revnum_t revision,
                            const char *diff_target,
                            svn_boolean_t recurse,
                            svn_boolean_t ignore_ancestry,
                            const char *versus_url,
                            const svn_delta_editor_t *diff_editor,
                            void *diff_baton,
                            apr_pool_t *pool)
{
  SVN_ERR_ASSERT(svn_path_is_empty(diff_target)
                 || svn_path_is_single_path_component(diff_target));
  return svn_ra_do_diff2(session, reporter, report_baton, revision,
                         diff_target, recurse, ignore_ancestry, TRUE,
                         versus_url, diff_editor, diff_baton, pool);
}

svn_error_t *svn_ra_get_log(svn_ra_session_t *session,
                            const apr_array_header_t *paths,
                            svn_revnum_t start,
                            svn_revnum_t end,
                            int limit,
                            svn_boolean_t discover_changed_paths,
                            svn_boolean_t strict_node_history,
                            svn_log_message_receiver_t receiver,
                            void *receiver_baton,
                            apr_pool_t *pool)
{
  svn_log_entry_receiver_t receiver2;
  void *receiver2_baton;

  if (paths)
    {
      int i;
      for (i = 0; i < paths->nelts; i++)
        {
          const char *path = APR_ARRAY_IDX(paths, i, const char *);
          SVN_ERR_ASSERT(*path != '/');
        }
    }

  svn_compat_wrap_log_receiver(&receiver2, &receiver2_baton,
                               receiver, receiver_baton,
                               pool);

  return svn_ra_get_log2(session, paths, start, end, limit,
                         discover_changed_paths, strict_node_history,
                         FALSE, svn_compat_log_revprops_in(pool),
                         receiver2, receiver2_baton, pool);
}

svn_error_t *svn_ra_get_file_revs(svn_ra_session_t *session,
                                  const char *path,
                                  svn_revnum_t start,
                                  svn_revnum_t end,
                                  svn_ra_file_rev_handler_t handler,
                                  void *handler_baton,
                                  apr_pool_t *pool)
{
  svn_file_rev_handler_t handler2;
  void *handler2_baton;

  SVN_ERR_ASSERT(*path != '/');

  svn_compat_wrap_file_rev_handler(&handler2, &handler2_baton,
                                   handler, handler_baton,
                                   pool);

  return svn_ra_get_file_revs2(session, path, start, end, FALSE, handler2,
                               handler2_baton, pool);
}

svn_error_t *
svn_ra_get_file_revs2(svn_ra_session_t *session,
                      const char *path,
                      svn_revnum_t start,
                      svn_revnum_t end,
                      svn_boolean_t include_merged_revisions,
                      svn_file_rev_handler_t handler,
                      void *handler_baton,
                      apr_pool_t *pool)
{
  const char *session_path;
  SVN_ERR_ASSERT(svn_relpath_is_canonical(path));

  SVN_ERR(get_session_path(session, &session_path, pool));
  SVN_ERR(svn_ra_get_file_revs3(session,
                                svn_relpath_join(session_path, path, pool),
                                start, end, include_merged_revisions, handler,
                                handler_baton, pool));

  return SVN_NO_ERROR;
}

svn_error_t *
svn_ra_get_lock(svn_ra_session_t *session,
                svn_lock_t **lock,
                const char *path,
                apr_pool_t *pool)
{
  const char *session_path;
  SVN_ERR_ASSERT(svn_relpath_is_canonical(path));

  SVN_ERR(get_session_path(session, &session_path, pool));
  SVN_ERR(svn_ra_get_lock2(session, lock,
                           svn_relpath_join(session_path, path, pool),
                           pool));

  return SVN_NO_ERROR;
}


svn_error_t *svn_ra_get_locks(svn_ra_session_t *session,
                              apr_hash_t **locks,
                              const char *path,
                              apr_pool_t *pool)
{
  return svn_ra_get_locks2(session, locks, path, svn_depth_infinity, pool);
}

svn_error_t *
svn_ra_get_locks2(svn_ra_session_t *session,
                  apr_hash_t **locks,
                  const char *path,
                  svn_depth_t depth,
                  apr_pool_t *pool)
{
  const char *session_path;
  SVN_ERR_ASSERT(svn_relpath_is_canonical(path));

  SVN_ERR(get_session_path(session, &session_path, pool));
  SVN_ERR(svn_ra_get_locks3(session, locks,
                            svn_relpath_join(session_path, path, pool),
                            depth, pool));

  return SVN_NO_ERROR;
}

struct compat_lock_func_baton_t {
  const char *session_path;
  svn_ra_lock_callback_t inner_func;
  void *inner_baton;
};

/* This implements svn_ra_lock_callback_t */
static svn_error_t *
compat_lock_func(void *baton,
                 const char *repos_relpath,
                 svn_boolean_t do_lock,
                 const svn_lock_t *lock,
                 svn_error_t *ra_err,
                 apr_pool_t *pool)
{
  struct compat_lock_func_baton_t *lfb = baton;
  const char *path = svn_relpath_skip_ancestor(lfb->session_path,
                                               repos_relpath);

  return svn_error_trace(lfb->inner_func(lfb->inner_baton, path, do_lock,
                                         lock, ra_err, pool));
}

svn_error_t *
svn_ra_lock(svn_ra_session_t *session,
            apr_hash_t *path_revs,
            const char *comment,
            svn_boolean_t steal_lock,
            svn_ra_lock_callback_t lock_func,
            void *lock_baton,
            apr_pool_t *pool)
{
  apr_hash_t *abs_path_revs = apr_hash_make(pool);
  apr_hash_index_t *hi;
  const char *session_path;
  struct compat_lock_func_baton_t lfb = { 0 };

  SVN_ERR(get_session_path(session, &session_path, pool));

  lfb.session_path = session_path;
  lfb.inner_func = lock_func;
  lfb.inner_baton = lock_baton;

  for (hi = apr_hash_first(pool, path_revs);
       hi;
       hi = apr_hash_next(hi))
    {
      const char *path = apr_hash_this_key(hi);
      const char *value = apr_hash_this_val(hi);

      svn_hash_sets(abs_path_revs,
                    svn_relpath_join(session_path, path, pool),
                    value);
    }

  SVN_ERR(svn_ra_lock2(session, abs_path_revs, comment, steal_lock,
                       compat_lock_func, &lfb, pool));

  return SVN_NO_ERROR;
}

svn_error_t *
svn_ra_unlock(svn_ra_session_t *session,
              apr_hash_t *path_tokens,
              svn_boolean_t break_lock,
              svn_ra_lock_callback_t lock_func,
              void *lock_baton,
              apr_pool_t *pool)
{
  apr_hash_t *abs_path_tokens = apr_hash_make(pool);
  apr_hash_index_t *hi;
  const char *session_path;
  struct compat_lock_func_baton_t lfb = { 0 };

  SVN_ERR(get_session_path(session, &session_path, pool));

  lfb.session_path = session_path;
  lfb.inner_func = lock_func;
  lfb.inner_baton = lock_baton;

  for (hi = apr_hash_first(pool, path_tokens);
       hi;
       hi = apr_hash_next(hi))
    {
      const char *path = apr_hash_this_key(hi);
      const char *value = apr_hash_this_val(hi);

      svn_hash_sets(abs_path_tokens,
                    svn_relpath_join(session_path, path, pool),
                    value);
    }

  SVN_ERR(svn_ra_unlock2(session, abs_path_tokens, break_lock,
                         compat_lock_func, &lfb, pool));

  return SVN_NO_ERROR;
}

svn_error_t *
svn_ra_do_update3(svn_ra_session_t *session,
                  const svn_ra_reporter3_t **reporter,
                  void **report_baton,
                  svn_revnum_t revision_to_update_to,
                  const char *update_target,
                  svn_depth_t depth,
                  svn_boolean_t send_copyfrom_args,
                  svn_boolean_t ignore_ancestry,
                  const svn_delta_editor_t *update_editor,
                  void *update_baton,
                  apr_pool_t *result_pool,
                  apr_pool_t *scratch_pool)
{
  const char *session_path;
  SVN_ERR(get_session_path(session, &session_path, scratch_pool));

  return svn_error_trace(
            svn_ra_do_update4(session, reporter, report_baton,
                              session_path,
                              revision_to_update_to, update_target,
                              depth,
                              send_copyfrom_args,
                              FALSE /* ignore_ancestry */,
                              update_editor, update_baton,
                              result_pool, scratch_pool));
}

svn_error_t *
svn_ra_do_update2(svn_ra_session_t *session,
                  const svn_ra_reporter3_t **reporter,
                  void **report_baton,
                  svn_revnum_t revision_to_update_to,
                  const char *update_target,
                  svn_depth_t depth,
                  svn_boolean_t send_copyfrom_args,
                  const svn_delta_editor_t *update_editor,
                  void *update_baton,
                  apr_pool_t *pool)
{
  return svn_error_trace(
            svn_ra_do_update3(session,
                              reporter, report_baton,
                              revision_to_update_to, update_target,
                              depth,
                              send_copyfrom_args,
                              FALSE /* ignore_ancestry */,
                              update_editor, update_baton,
                              pool, pool));
}

svn_error_t *svn_ra_do_update(svn_ra_session_t *session,
                              const svn_ra_reporter2_t **reporter,
                              void **report_baton,
                              svn_revnum_t revision_to_update_to,
                              const char *update_target,
                              svn_boolean_t recurse,
                              const svn_delta_editor_t *update_editor,
                              void *update_baton,
                              apr_pool_t *pool)
{
  struct reporter_3in2_baton *b = apr_palloc(pool, sizeof(*b));
  SVN_ERR_ASSERT(svn_path_is_empty(update_target)
                 || svn_path_is_single_path_component(update_target));
  *reporter = &reporter_3in2_wrapper;
  *report_baton = b;
  return svn_ra_do_update2(session,
                           &(b->reporter3), &(b->reporter3_baton),
                           revision_to_update_to, update_target,
                           SVN_DEPTH_INFINITY_OR_FILES(recurse),
                           FALSE, /* no copyfrom args */
                           update_editor, update_baton,
                           pool);
}


svn_error_t *
svn_ra_do_switch3(svn_ra_session_t *session,
                  const svn_ra_reporter3_t **reporter,
                  void **report_baton,
                  svn_revnum_t revision_to_switch_to,
                  const char *switch_target,
                  svn_depth_t depth,
                  const char *switch_url,
                  svn_boolean_t send_copyfrom_args,
                  svn_boolean_t ignore_ancestry,
                  const svn_delta_editor_t *switch_editor,
                  void *switch_baton,
                  apr_pool_t *result_pool,
                  apr_pool_t *scratch_pool)
{
  const char *session_path;
  SVN_ERR(get_session_path(session, &session_path, scratch_pool));

  return svn_error_trace(
            svn_ra_do_switch4(session,
                              reporter, report_baton,
                              session_path,
                              revision_to_switch_to, switch_target,
                              depth,
                              switch_url,
                              send_copyfrom_args,
                              ignore_ancestry,
                              switch_editor, switch_baton,
                              result_pool, scratch_pool));
}

svn_error_t *
svn_ra_do_switch2(svn_ra_session_t *session,
                  const svn_ra_reporter3_t **reporter,
                  void **report_baton,
                  svn_revnum_t revision_to_switch_to,
                  const char *switch_target,
                  svn_depth_t depth,
                  const char *switch_url,
                  const svn_delta_editor_t *switch_editor,
                  void *switch_baton,
                  apr_pool_t *pool)
{
  return svn_error_trace(
            svn_ra_do_switch3(session,
                              reporter, report_baton,
                              revision_to_switch_to, switch_target,
                              depth,
                              switch_url,
                              FALSE /* send_copyfrom_args */,
                              TRUE /* ignore_ancestry */,
                              switch_editor, switch_baton,
                              pool, pool));
}

svn_error_t *svn_ra_do_switch(svn_ra_session_t *session,
                              const svn_ra_reporter2_t **reporter,
                              void **report_baton,
                              svn_revnum_t revision_to_switch_to,
                              const char *switch_target,
                              svn_boolean_t recurse,
                              const char *switch_url,
                              const svn_delta_editor_t *switch_editor,
                              void *switch_baton,
                              apr_pool_t *pool)
{
  struct reporter_3in2_baton *b = apr_palloc(pool, sizeof(*b));
  SVN_ERR_ASSERT(svn_path_is_empty(switch_target)
                 || svn_path_is_single_path_component(switch_target));
  *reporter = &reporter_3in2_wrapper;
  *report_baton = b;
  return svn_ra_do_switch2(session,
                           &(b->reporter3), &(b->reporter3_baton),
                           revision_to_switch_to, switch_target,
                           SVN_DEPTH_INFINITY_OR_FILES(recurse),
                           switch_url,
                           switch_editor, switch_baton,
                           pool);
}

svn_error_t *
svn_ra_do_status2(svn_ra_session_t *session,
                  const svn_ra_reporter3_t **reporter,
                  void **report_baton,
                  const char *status_target,
                  svn_revnum_t revision,
                  svn_depth_t depth,
                  const svn_delta_editor_t *status_editor,
                  void *status_baton,
                  apr_pool_t *pool)
{
  const char *session_path;
  SVN_ERR(get_session_path(session, &session_path, pool));

  return svn_ra_do_status3(session, reporter, report_baton, session_path,
                           status_target, revision, depth, status_editor,
                           status_baton, pool);
}

svn_error_t *svn_ra_do_status(svn_ra_session_t *session,
                              const svn_ra_reporter2_t **reporter,
                              void **report_baton,
                              const char *status_target,
                              svn_revnum_t revision,
                              svn_boolean_t recurse,
                              const svn_delta_editor_t *status_editor,
                              void *status_baton,
                              apr_pool_t *pool)
{
  struct reporter_3in2_baton *b = apr_palloc(pool, sizeof(*b));
  SVN_ERR_ASSERT(svn_path_is_empty(status_target)
                 || svn_path_is_single_path_component(status_target));
  *reporter = &reporter_3in2_wrapper;
  *report_baton = b;
  return svn_ra_do_status2(session,
                           &(b->reporter3), &(b->reporter3_baton),
                           status_target, revision,
                           SVN_DEPTH_INFINITY_OR_IMMEDIATES(recurse),
                           status_editor, status_baton, pool);
}

svn_error_t *svn_ra_get_dir(svn_ra_session_t *session,
                            const char *path,
                            svn_revnum_t revision,
                            apr_hash_t **dirents,
                            svn_revnum_t *fetched_rev,
                            apr_hash_t **props,
                            apr_pool_t *pool)
{
  SVN_ERR_ASSERT(*path != '/');
  return svn_ra_get_dir2(session, dirents, fetched_rev, props,
                         path, revision, SVN_DIRENT_ALL, pool);
}

svn_error_t *svn_ra_get_dir2(svn_ra_session_t *session,
                             apr_hash_t **dirents,
                             svn_revnum_t *fetched_rev,
                             apr_hash_t **props,
                             const char *path,
                             svn_revnum_t revision,
                             apr_uint32_t dirent_fields,
                             apr_pool_t *pool)
{
  const char *session_path;
  SVN_ERR_ASSERT(svn_relpath_is_canonical(path));

  SVN_ERR(get_session_path(session, &session_path, pool));
  SVN_ERR(svn_ra_get_dir3(session, dirents, fetched_rev, props,
                          svn_relpath_join(session_path, path, pool),
                          revision, dirent_fields, pool));

  return SVN_NO_ERROR;
}

svn_error_t *
svn_ra_stat(svn_ra_session_t *session,
            const char *path,
            svn_revnum_t revision,
            svn_dirent_t **dirent,
            apr_pool_t *pool)
{
  const char *session_path;
  SVN_ERR_ASSERT(svn_relpath_is_canonical(path));

  SVN_ERR(get_session_path(session, &session_path, pool));
  SVN_ERR(svn_ra_stat2(session,
                       svn_relpath_join(session_path, path, pool),
                       revision, dirent, pool));

  return SVN_NO_ERROR;
}

svn_error_t *
svn_ra_check_path(svn_ra_session_t *session,
                  const char *path,
                  svn_revnum_t revision,
                  svn_node_kind_t *kind,
                  apr_pool_t *pool)
{
  const char *session_path;
  SVN_ERR_ASSERT(svn_relpath_is_canonical(path));

  SVN_ERR(get_session_path(session, &session_path, pool));
  SVN_ERR(svn_ra_check_path2(session,
                             svn_relpath_join(session_path, path, pool),
                             revision, kind, pool));

  return SVN_NO_ERROR;
}

svn_error_t *
svn_ra_get_file(svn_ra_session_t *session,
                const char *path,
                svn_revnum_t revision,
                svn_stream_t *stream,
                svn_revnum_t *fetched_rev,
                apr_hash_t **props,
                apr_pool_t *pool)
{
  const char *session_path;
  SVN_ERR_ASSERT(svn_relpath_is_canonical(path));

  SVN_ERR(get_session_path(session, &session_path, pool));
  SVN_ERR(svn_ra_get_file2(session,
                           svn_relpath_join(session_path, path, pool),
                           revision, stream, fetched_rev, props, pool));

  return SVN_NO_ERROR;
}

svn_error_t *
svn_ra_list(svn_ra_session_t *session,
            const char *path,
            svn_revnum_t revision,
            const apr_array_header_t *patterns,
            svn_depth_t depth,
            apr_uint32_t dirent_fields,
            svn_ra_dirent_receiver_t receiver,
            void *receiver_baton,
            apr_pool_t *scratch_pool)
{
  const char *session_path;
  SVN_ERR_ASSERT(svn_relpath_is_canonical(path));

  SVN_ERR(get_session_path(session, &session_path, scratch_pool));
  SVN_ERR(svn_ra_list2(session,
                       svn_relpath_join(session_path, path, scratch_pool),
                       revision, patterns, depth, dirent_fields, receiver,
                       receiver_baton, scratch_pool));

  return SVN_NO_ERROR;
}

svn_error_t *
svn_ra_get_locations(svn_ra_session_t *session,
                     apr_hash_t **locations,
                     const char *path,
                     svn_revnum_t peg_revision,
                     const apr_array_header_t *location_revisions,
                     apr_pool_t *pool)
{
  const char *session_path;
  SVN_ERR_ASSERT(svn_relpath_is_canonical(path));

  SVN_ERR(get_session_path(session, &session_path, pool));
  SVN_ERR(svn_ra_get_locations2(session, locations,
                                svn_relpath_join(session_path, path, pool),
                                peg_revision, location_revisions, pool));

  return SVN_NO_ERROR;
}

svn_error_t *
svn_ra_get_deleted_rev(svn_ra_session_t *session,
                       const char *path,
                       svn_revnum_t peg_revision,
                       svn_revnum_t end_revision,
                       svn_revnum_t *revision_deleted,
                       apr_pool_t *pool)
{
  const char *session_path;
  SVN_ERR_ASSERT(svn_relpath_is_canonical(path));

  SVN_ERR(get_session_path(session, &session_path, pool));
  SVN_ERR(svn_ra_get_deleted_rev2(session,
                                  svn_relpath_join(session_path, path, pool),
                                  peg_revision, end_revision, revision_deleted,
                                  pool));

  return SVN_NO_ERROR;
}

svn_error_t *
svn_ra_fetch_file_contents(svn_ra_session_t *session,
                           const char *path,
                           svn_revnum_t revision,
                           svn_stream_t *stream,
                           apr_pool_t *scratch_pool)
{
  const char *session_path;
  SVN_ERR_ASSERT(svn_relpath_is_canonical(path));

  SVN_ERR(get_session_path(session, &session_path, scratch_pool));
  SVN_ERR(svn_ra_fetch_file_contents2(
        session,
        svn_relpath_join(session_path, path, scratch_pool),
        revision, stream, scratch_pool));

  return SVN_NO_ERROR;

}


svn_error_t *
svn_ra_get_location_segments(svn_ra_session_t *session,
                             const char *path,
                             svn_revnum_t peg_revision,
                             svn_revnum_t start_rev,
                             svn_revnum_t end_rev,
                             svn_location_segment_receiver_t receiver,
                             void *receiver_baton,
                             apr_pool_t *pool)
{
  const char *session_path;
  SVN_ERR_ASSERT(svn_relpath_is_canonical(path));

  SVN_ERR(get_session_path(session, &session_path, pool));
  SVN_ERR(svn_ra_get_location_segments2(
      session,
      svn_relpath_join(session_path, path, pool),
      peg_revision, start_rev, end_rev,
      receiver, receiver_baton, pool));

  return SVN_NO_ERROR;
}

svn_error_t *
svn_ra_get_inherited_props(svn_ra_session_t *session,
                           apr_array_header_t **inherited_props,
                           const char *path,
                           svn_revnum_t revision,
                           apr_pool_t *result_pool,
                           apr_pool_t *scratch_pool)
{
  const char *session_path;
  SVN_ERR_ASSERT(svn_relpath_is_canonical(path));

  SVN_ERR(get_session_path(session, &session_path, scratch_pool));
  SVN_ERR(svn_ra_get_inherited_props2(
      session, inherited_props,
      svn_relpath_join(session_path, path, scratch_pool),
      revision, result_pool, scratch_pool));

  return SVN_NO_ERROR;
}

svn_error_t *
svn_ra_get_mergeinfo(svn_ra_session_t *session,
                     svn_mergeinfo_catalog_t *catalog,
                     const apr_array_header_t *paths,
                     svn_revnum_t revision,
                     svn_mergeinfo_inheritance_t inherit,
                     svn_boolean_t include_descendants,
                     apr_pool_t *pool)
{
  int i;
  const char *session_path;
  apr_array_header_t *abspaths =
    apr_array_make(pool, 0, sizeof(const char *));
  svn_mergeinfo_catalog_t tmp_catalog;

  SVN_ERR(get_session_path(session, &session_path, pool));

  for (i = 0; i < paths->nelts; i++)
    {
      const char *relative_path = APR_ARRAY_IDX(paths, i, const char *);
      APR_ARRAY_PUSH(abspaths, const char *) =
        svn_relpath_join(session_path, relative_path, pool);
    }

  SVN_ERR(svn_ra_get_mergeinfo2(session, &tmp_catalog, abspaths, revision,
                                inherit, include_descendants, pool));

  if (tmp_catalog && apr_hash_count(tmp_catalog) > 0)
    SVN_ERR(svn_mergeinfo__remove_prefix_from_catalog(
                    catalog, tmp_catalog,
                    session_path,
                    pool));
  else
    *catalog = NULL;

  return SVN_NO_ERROR;
}

/* For each libsvn_ra_foo library, provide an implementation of deprecated
   svn_ra_foo_init function that wraps svn_ra_foo__compat_init, or returns
   a "not implemented" error if it was not linked. */

#ifndef SVN_LIBSVN_RA_LINKS_RA_NEON
svn_error_t *
svn_ra_dav_init(int abi_version,
                apr_pool_t *pool,
                apr_hash_t *hash)
{
  return svn_error_create(SVN_ERR_RA_NOT_IMPLEMENTED, NULL, NULL);
}
#endif /* ! SVN_LIBSVN_RA_LINKS_RA_NEON */

svn_error_t *
svn_ra_svn_init(int abi_version,
                apr_pool_t *pool,
                apr_hash_t *hash)
{
  return svn_error_create(SVN_ERR_RA_NOT_IMPLEMENTED, NULL, NULL);
}

svn_error_t *
svn_ra_local_init(int abi_version,
                  apr_pool_t *pool,
                  apr_hash_t *hash)
{
  return svn_error_create(SVN_ERR_RA_NOT_IMPLEMENTED, NULL, NULL);
}

svn_error_t *
svn_ra_serf_init(int abi_version,
                 apr_pool_t *pool,
                 apr_hash_t *hash)
{
  return svn_error_create(SVN_ERR_RA_NOT_IMPLEMENTED, NULL, NULL);
}
