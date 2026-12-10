/***
 * Extract API request parameters (internal, not installed)
 */
#ifndef SERPAPI_EXTRACT_HPP
#define SERPAPI_EXTRACT_HPP

#include "serpapi.hpp"
#include <string>

namespace serpapi {

/**
 * @brief Returns the call parameters for an Extract API request.
 *
 * Merges the client defaults with the call parameters (call wins), then sets
 * engine=extract, replacing an engine from either. Every other parameter,
 * including the API's own millisecond `timeout`, is passed through unchanged.
 *
 * @param defaults Client-wide default parameters.
 * @param parameter Call-specific parameters; must contain a non-empty url,
 *        unless the client defaults supply one.
 * @throws Error when url is missing or empty, before any request is made.
 */
inline Parameters extractParameters(const Parameters &defaults, const Parameters &parameter) {
  Parameters merged = defaults;
  for (const auto &entry : parameter) {
    merged[entry.first] = entry.second;
  }
  const auto url = merged.find("url");
  if (url == merged.end() || url->second.empty()) {
    throw Error("url parameter is required by the extract API");
  }
  merged["engine"] = "extract";
  return merged;
}

} // namespace serpapi

#endif
