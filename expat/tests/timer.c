/* A simple cross-platform timer
__  __            _
                         ___\ \/ /_ __   __ _| |_
                        / _ \\  /| '_ \ / _` | __|
                       |  __//  \| |_) | (_| | |_
                        \___/_/\_\ .__/ \__,_|\__|
                                 |_| XML parser

   Copyright (c) 2026 Sebastian Pipping <sebastian@pipping.org>
   Licensed under the MIT license:

   Permission is  hereby granted,  free of charge,  to any  person obtaining
   a  copy  of  this  software   and  associated  documentation  files  (the
   "Software"),  to  deal in  the  Software  without restriction,  including
   without  limitation the  rights  to use,  copy,  modify, merge,  publish,
   distribute, sublicense, and/or sell copies of the Software, and to permit
   persons  to whom  the Software  is  furnished to  do so,  subject to  the
   following conditions:

   The above copyright  notice and this permission notice  shall be included
   in all copies or substantial portions of the Software.

   THE  SOFTWARE  IS  PROVIDED  "AS  IS",  WITHOUT  WARRANTY  OF  ANY  KIND,
   EXPRESS  OR IMPLIED,  INCLUDING  BUT  NOT LIMITED  TO  THE WARRANTIES  OF
   MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN
   NO EVENT SHALL THE AUTHORS OR  COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM,
   DAMAGES OR  OTHER LIABILITY, WHETHER  IN AN  ACTION OF CONTRACT,  TORT OR
   OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE
   USE OR OTHER DEALINGS IN THE SOFTWARE.

   SPDX-License-Identifier: MIT
*/

#include "timer.h"

#if defined(_WIN32)
#  include <windows.h> // to not run into error C1189 "No Target Architecture"
#  include <profileapi.h>
#else
#  if ! defined(_POSIX_C_SOURCE) || _POSIX_C_SOURCE < 199309L
#    define _POSIX_C_SOURCE 199309L // for clock_gettime
#  endif
#  include <time.h> // for clock_gettime
#endif

double
getMonotonicTimeSeconds(void) {
#if defined(_WIN32)
  LARGE_INTEGER frequency = {.QuadPart = 1};
  if (QueryPerformanceFrequency(&frequency) == 0 || frequency.QuadPart == 0)
    return 0.0;

  LARGE_INTEGER duration = {.QuadPart = 0};
  if (QueryPerformanceCounter(&duration) == 0)
    return 0.0;

  return duration.QuadPart / frequency.QuadPart;
#else
  struct timespec duration;
  if (clock_gettime(CLOCK_MONOTONIC, &duration) == -1)
    return 0.0;

  return (double)duration.tv_sec + (double)duration.tv_nsec / 1e9;
#endif
}
