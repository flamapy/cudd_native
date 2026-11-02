/**
  @file

  @ingroup util

  @brief Access to datasize limit.

  @copyright@parblock
  Copyright (c) 1995-2015, Regents of the University of Colorado

  All rights reserved.

  Redistribution and use in source and binary forms, with or without
  modification, are permitted provided that the following conditions
  are met:

  Redistributions of source code must retain the above copyright
  notice, this list of conditions and the following disclaimer.

  Redistributions in binary form must reproduce the above copyright
  notice, this list of conditions and the following disclaimer in the
  documentation and/or other materials provided with the distribution.

  Neither the name of the University of Colorado nor the names of its
  contributors may be used to endorse or promote products derived from
  this software without specific prior written permission.

  THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
  "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
  LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
  FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
  COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
  INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
  BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
  LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER
  CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
  LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
  ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
  POSSIBILITY OF SUCH DAMAGE.
  @endparblock

*/

#include "config.h"

#include <stdio.h>
#include <stdint.h>
#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>
#elif defined(__linux__) 
#include <sys/sysinfo.h>
#include <unistd.h>
#elif defined(__APPLE__)
#include <sys/types.h>
#include <sys/sysctl.h>
#endif

/**
 * @brief Default value returned if getrlimit not available.
 */
#ifndef RLIMIT_DATA_DEFAULT
//#define RLIMIT_DATA_DEFAULT 268435456	/* assume 256MB by default */
#define RLIMIT_DATA_DEFAULT 17179869184ULL /* 16GB */
#endif

/**
 * @def EXTERN
 * @brief Allows C linkage when compiling as C++.
 */
#ifndef EXTERN
#   ifdef __cplusplus
#	define EXTERN extern "C"
#   else
#	define EXTERN extern
#   endif
#endif

EXTERN size_t getSoftDataLimit(void);

/**
 * @brief Gets the soft datasize limit.
 */
/* The memory size, clamped to what the address space can hold: at most 2 GiB on 32-bit
 * targets such as wasm32, where size_t cannot even represent the default above. */
static size_t
clampToAddressSpace(unsigned long long bytes)
{
    unsigned long long cap = sizeof(size_t) < 8 ? (2ULL << 30)
                                                : (unsigned long long) SIZE_MAX;
    return (size_t) (bytes > cap ? cap : bytes);
}

size_t
getSoftDataLimit(void)
{
#if defined(_WIN32) || defined(_WIN64)
    MEMORYSTATUSEX statex;
    statex.dwLength = sizeof(statex);
    if (GlobalMemoryStatusEx(&statex)) {
        return clampToAddressSpace(statex.ullTotalPhys);
    } else {
       return clampToAddressSpace(RLIMIT_DATA_DEFAULT);
    }
#elif defined(__linux__)
    struct sysinfo info;
    if (sysinfo(&info) == 0) {
        return clampToAddressSpace((unsigned long long) info.totalram * info.mem_unit);
    } else {
       return clampToAddressSpace(RLIMIT_DATA_DEFAULT);
    }
#elif defined(__APPLE__)
    int mib[2] = {CTL_HW, HW_MEMSIZE};
    int64_t ram;
    size_t len = sizeof(ram);
    if (sysctl(mib, 2, &ram, &len, NULL, 0) == 0) {
        return clampToAddressSpace((unsigned long long) ram);
    } else {  
      return clampToAddressSpace(RLIMIT_DATA_DEFAULT);
    }
#else
    return clampToAddressSpace(RLIMIT_DATA_DEFAULT);
#endif

} /* end of getSoftDataLimit */
