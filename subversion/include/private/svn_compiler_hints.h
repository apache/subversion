/**
 * @copyright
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
 * @endcopyright
 *
 * @file svn_compiler_hints.h
 * @brief Private macros to hint compiler.
 */

#ifndef SVN_COMPILER_HINTS_H
#define SVN_COMPILER_HINTS_H

/* compiler hints */
#if defined(__GNUC__) && (__GNUC__ >= 3)
#define SVN__PREDICT_FALSE(x) (__builtin_expect(x, 0))
#define SVN__PREDICT_TRUE(x) (__builtin_expect(!!(x), 1))
#else
#define SVN__PREDICT_FALSE(x) (x)
#define SVN__PREDICT_TRUE(x) (x)
#endif

#if defined(SVN_DEBUG)
#define SVN__FORCE_INLINE
#define SVN__PREVENT_INLINE
#elif defined(_MSC_VER)
#define SVN__FORCE_INLINE __forceinline
#define SVN__PREVENT_INLINE __declspec(noinline)
#elif defined(__GNUC__)
#define SVN__FORCE_INLINE APR_INLINE __attribute__((always_inline))
#define SVN__PREVENT_INLINE __attribute__((noinline))
#else
#define SVN__FORCE_INLINE APR_INLINE
#define SVN__PREVENT_INLINE
#endif

/* Macro used to specify that a variable is intentionally left unused.
   Suppresses compiler warnings about the variable being unused.  */
#define SVN__UNUSED(v) ((void)(v))

#endif /* SVN_COMPILER_HINTS_H */
