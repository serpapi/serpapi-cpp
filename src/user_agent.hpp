/***
 * User-Agent construction (internal, not installed)
 */
#ifndef SERPAPI_USER_AGENT_HPP
#define SERPAPI_USER_AGENT_HPP

#include <string>

namespace serpapi {

/**
 * @brief Formats the User-Agent header that identifies this library to SerpApi.
 *
 * e.g. formatUserAgent("1.0.0", "clang", "17.0.0", "darwin", "arm64") returns
 * "serpapi-cpp/1.0.0 clang/17.0.0 (darwin; arm64)".
 *
 * @param version Library version.
 * @param compiler Compiler that built the library (e.g. "gcc", "clang", "msvc").
 * @param compiler_version Version of that compiler (e.g. "13.3.0").
 * @param os Target operating system (e.g. "linux", "darwin", "windows").
 * @param arch Target CPU architecture (e.g. "x86_64", "arm64").
 */
std::string formatUserAgent(const std::string &version, const std::string &compiler,
                            const std::string &compiler_version, const std::string &os,
                            const std::string &arch);

/**
 * @brief Formats MSVC's _MSC_FULL_VER as cl.exe prints its version.
 *
 * e.g. 193833130 returns "19.38.33130".
 */
std::string msvcVersion(long full_version);

/**
 * @brief The User-Agent of this build.
 *
 * Names the library version, the compiler that built it and the platform it
 * was built for, all taken from compile-time macros, e.g.
 * "serpapi-cpp/1.0.0 gcc/13.3.0 (linux; x86_64)".
 */
std::string buildUserAgent();

} // namespace serpapi

#endif
