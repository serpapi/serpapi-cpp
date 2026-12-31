#include "user_agent.hpp"
#include <cstdio>

#ifndef SERPAPI_VERSION
#error "SERPAPI_VERSION must be defined by the build system"
#endif

// The platform is the one the library was built for, read from the compiler's
// predefined macros rather than uname() at run time: it is fixed for a given
// binary, works the same on Windows, and costs nothing per request. Names follow
// each platform's own convention, as `uname -m` prints them: arm64 on macOS and
// Windows, aarch64 on Linux.
#if defined(__APPLE__)
#define SERPAPI_OS "darwin"
#elif defined(__ANDROID__)
#define SERPAPI_OS "android"
#elif defined(__linux__)
#define SERPAPI_OS "linux"
#elif defined(_WIN32)
#define SERPAPI_OS "windows"
#elif defined(__FreeBSD__)
#define SERPAPI_OS "freebsd"
#elif defined(__OpenBSD__)
#define SERPAPI_OS "openbsd"
#elif defined(__NetBSD__)
#define SERPAPI_OS "netbsd"
#else
#define SERPAPI_OS "unknown"
#endif

#if defined(__aarch64__) || defined(_M_ARM64)
#if defined(__APPLE__) || defined(_WIN32)
#define SERPAPI_ARCH "arm64"
#else
#define SERPAPI_ARCH "aarch64"
#endif
#elif defined(__x86_64__) || defined(_M_X64)
#define SERPAPI_ARCH "x86_64"
#elif defined(__i386__) || defined(_M_IX86)
#define SERPAPI_ARCH "x86"
#elif defined(__arm__) || defined(_M_ARM)
#define SERPAPI_ARCH "arm"
#elif defined(__riscv) && __riscv_xlen == 64
#define SERPAPI_ARCH "riscv64"
#elif defined(__powerpc64__) && defined(__LITTLE_ENDIAN__)
#define SERPAPI_ARCH "ppc64le"
#elif defined(__powerpc64__)
#define SERPAPI_ARCH "ppc64"
#elif defined(__s390x__)
#define SERPAPI_ARCH "s390x"
#else
#define SERPAPI_ARCH "unknown"
#endif

namespace serpapi {

std::string formatUserAgent(const std::string &version, const std::string &compiler,
                            const std::string &compiler_version, const std::string &os,
                            const std::string &arch) {
  return "serpapi-cpp/" + version + " " + compiler + "/" + compiler_version + " (" + os + "; " +
         arch + ")";
}

std::string msvcVersion(long full_version) {
  // _MSC_FULL_VER is MMmmBBBBB: major, two-digit minor, five-digit build.
  char buffer[32];
  std::snprintf(buffer, sizeof buffer, "%ld.%02ld.%05ld", full_version / 10000000,
                full_version / 100000 % 100, full_version % 100000);
  return buffer;
}

std::string buildUserAgent() {
  // clang comes first: it also defines __GNUC__, and clang-cl defines _MSC_VER.
  // Apple clang reports its own version (e.g. 17.0.0), not the upstream LLVM one.
#if defined(__clang__)
  const std::string compiler = "clang";
  const std::string compiler_version = std::to_string(__clang_major__) + "." +
                                       std::to_string(__clang_minor__) + "." +
                                       std::to_string(__clang_patchlevel__);
#elif defined(__GNUC__)
  const std::string compiler = "gcc";
  const std::string compiler_version = std::to_string(__GNUC__) + "." +
                                       std::to_string(__GNUC_MINOR__) + "." +
                                       std::to_string(__GNUC_PATCHLEVEL__);
#elif defined(_MSC_VER)
  const std::string compiler = "msvc";
  const std::string compiler_version = msvcVersion(_MSC_FULL_VER);
#else
  const std::string compiler = "unknown";
  const std::string compiler_version = "unknown";
#endif
  return formatUserAgent(SERPAPI_VERSION, compiler, compiler_version, SERPAPI_OS, SERPAPI_ARCH);
}

} // namespace serpapi
