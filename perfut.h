#ifndef PERFUT_H
#define PERFUT_H

// -----------------------------------------------------------------------------
// A tiny header only library to help in instrumenting only parts code with
// perf hooks
//
// -----------------------------------------------------------------------------
// Author: aelobdog (dev.godboleashwin@gmail.com)
//
// Based on:
// https://pramodkumbhar.com/2024/04/linux-perf-measuring-specific-code-sections-with-pause-resume-apis/
//
// LICENSE: Public Domain (www.unlicense.org)
// This is free and unencumbered software released into the public domain.
// Anyone is free to copy, modify, publish, use, compile, sell, or distribute
// this software, either in source code form or as a compiled binary, for any
// purpose, commercial or non-commercial, and by any means. In jurisdictions
// that recognize copyright laws, the author or authors of this software
// dedicate any and all copyright interest in the software to the public domain.
// We make this dedication for the benefit of the public at large and to the
// detriment of our heirs and successors. We intend this dedication to be an
// overt act of relinquishment in perpetuity of all present and future rights to
// this software under copyright law.
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
// ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
// WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
// -----------------------------------------------------------------------------

// -----------------------------------------------------------------------------
// MACROS
// -----------------------------------------------------------------------------
// PERFUT_IMPLEMENTATION
//      This macro is used to "instantiate" the functions (definitions) for the
//      API. This should be done in *one file only* (per compilation unit).
//      Failure to do so will result in errors about multiple definitions.
//      If this macro is not used in *any* file, it will result in errors about
//      missing function definitions.
//
// PERFUT_DISABLE
//      When using the start/stop functions in the absence of a perf "profiling
//      session", the code will stop at each function (start/stop) call, and
//      report "ERROR[PERFUT]: Did not recieve acknowledgment from perf.\n"
//
//      To prevent this, recompiling with this macro will replace all the APIs
//      with dummy functions. This will allow the program to run without issues,
//      essentially by considering the APIs as NOPs.
//
// -----------------------------------------------------------------------------
// API:
// -----------------------------------------------------------------------------
// perfut_perf_manager perfut_create(int enable_at_start);
// int perfut_send_command(perfut_perf_manager* ppman, const char* command);
// int perfut_enable(perfut_perf_manager* ppman);
// int perfut_disable(perfut_perf_manager* ppman);
// int perfut_start(perfut_perf_manager* ppman);
// int perfut_stop(perfut_perf_manager* ppman);
//
// -----------------------------------------------------------------------------
// Example:
// -----------------------------------------------------------------------------
// #include <stdio.h>
//
// #define PERFUT_IMPLEMENTATION
// // #define PERFUT_DISABLE
// #include "perfut/perfut.h"
//
// int fn(int a)
// {
//     int sum = 0;
//     for (int i = 0; i < a; i++) { sum += a; }
//     return sum;
// }
//
// int as(int a)
// {
//     int sum = 0;
//     for (int i = 0; i < a; i++) { sum += a; }
//     return sum;
// }
//
// int main()
// {
//     int ans = 0;
//     perfut_perf_manager ppman = perfut_create(0);
//
//     perfut_enable(&ppman);
//     perfut_start(&ppman);
//     {
//         // the function "fn" will show up in the profile
//         for (int i = 0; i < 10000; i++) ans = fn(100000);
//     }
//     perfut_stop(&ppman);
//     perfut_disable(&ppman);
//
//     // the function "as" is not going to show up in the profile
//     for (int i = 0; i < 10000; i++) ans = as(100000);
//     return 0;
// }

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static const char *perfut_start_command = "enable";
static const char *perfut_stop_command = "disable";
static const char *perfut_acknowledge_command = "ack\n";

typedef struct perfut_perf_manager
{
  int control_fd;
  int acknowledge_fd;
  int is_enabled;
} perfut_perf_manager;

// Create the metadata struct
perfut_perf_manager perfut_create(int enable_at_start);

// Send a command to perf and ensure acknowledgment for the same
int perfut_send_command(perfut_perf_manager *ppman, const char *command);

// Make 'start' and 'stop' work as expected
int perfut_enable(perfut_perf_manager *ppman);

// Disable 'start' and 'stop', make them NOPs
int perfut_disable(perfut_perf_manager *ppman);

// Send perf the command to 'start profiling'
int perfut_start(perfut_perf_manager *ppman);

// Send perf the command to 'stop profiling'
int perfut_stop(perfut_perf_manager *ppman);

#ifdef PERFUT_IMPLEMENTATION

#ifndef PERFUT_DISABLE
perfut_perf_manager perfut_create(int enable_at_start)
{
  perfut_perf_manager ppman = {0};
  char *control_fd_env = getenv("PERF_CTL_FD");
  char *acknowledge_fd_env = getenv("PERF_ACK_FD");

  if (control_fd_env && acknowledge_fd_env) {
    ppman.is_enabled = enable_at_start;
    ppman.control_fd = atoi(control_fd_env);
    ppman.acknowledge_fd = atoi(acknowledge_fd_env);
  }
  return ppman;
}

int perfut_send_command(perfut_perf_manager *ppman, const char *command)
{
  if (ppman->is_enabled) {
    write(ppman->control_fd, command, strlen(command));
    char ack[5] = {0};
    read(ppman->acknowledge_fd, ack, 5);
    if (strcmp(ack, perfut_acknowledge_command) != 0) {
      fprintf(stderr,
              "ERROR[PERFUT]: Did not recieve acknowledgment from perf.\n");
      return -1;
    }
  }
  return 0;
}

int perfut_enable(perfut_perf_manager *ppman)
{
  ppman->is_enabled = 1;
  return 0;
}

int perfut_disable(perfut_perf_manager *ppman)
{
  ppman->is_enabled = 0;
  return 0;
}

int perfut_start(perfut_perf_manager *ppman)
{
  return perfut_send_command(ppman, perfut_start_command);
}

int perfut_stop(perfut_perf_manager *ppman)
{
  return perfut_send_command(ppman, perfut_stop_command);
}

#else // PERFUT_DISABLE

perfut_perf_manager perfut_create(int enable_at_start)
{
  return (perfut_perf_manager){0};
}

int perfut_send_command(perfut_perf_manager *ppman, const char *command)
{
  return 0;
}

int perfut_enable(perfut_perf_manager *ppman)
{
  return 0;
}

int perfut_disable(perfut_perf_manager *ppman) 
{
  return 0;
}

int perfut_start(perfut_perf_manager *ppman) 
{
  return 0;
}

int perfut_stop(perfut_perf_manager *ppman) 
{
  return 0;
}

#endif // PERFUT_DISABLE 
#endif // PERFUT_IMPLEMENTATION
#endif // PERFUT_H
