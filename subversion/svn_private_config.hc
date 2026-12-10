/*
 * svn_private_config.hc : Template for svn_private_config.h for CMake.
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

/* ==================================================================== */




#ifndef SVN_PRIVATE_CONFIG_HW
#define SVN_PRIVATE_CONFIG_HW


#define SVN_BUILD_HOST "@SVN_BUILD_HOST@"
#define SVN_BUILD_TARGET "@SVN_BUILD_TARGET@"

/* Path separator for local filesystem */
#ifdef WIN32
# define SVN_PATH_LOCAL_SEPARATOR '\\'
#else
# define SVN_PATH_LOCAL_SEPARATOR '/'
#endif

/* Name of system's null device */
#ifdef WIN32
# define SVN_NULL_DEVICE_NAME "nul"
#else
# define SVN_NULL_DEVICE_NAME "/dev/null"
#endif
@PRIVATE_CONFIG_DEFINITIONS@
/* Defined to be the path to the installed binaries */
#define SVN_BINDIR "/usr/local/bin"



/* The default FS back-end type */
#define DEFAULT_FS_TYPE "fsfs"

/* The default HTTP library to use */
#define DEFAULT_HTTP_LIBRARY "serf"

#include "private/svn_private.h"

#endif /* SVN_PRIVATE_CONFIG_HW */
