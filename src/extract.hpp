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
 * The result is the call parameters with engine=extract. The request merges
 * them over the client defaults, where call parameters win, so this also
 * replaces a default engine. Every other parameter, including the API's own
 * millisecond `timeout`, is passed through unchanged.
 *
 * @param defaults Client-wide default parameters, used only to find the url.
 * @param parameter Call-specific parameters; must contain a non-empty url,
 *        unless the client defaults supply one.
 * @throws Error when the url that would be sent is missing or empty, before
 *         any request is made.
 */
inline Parameters extractParameters(const Parameters &defaults, const Parameters &parameter) {
  // The url that would be sent: the call's, else the client default's.
  auto url = parameter.find("url");
  const bool from_call = url != parameter.end();
  if (!from_call) url = defaults.find("url");
  if ((!from_call && url == defaults.end()) || url->second.empty()) {
    throw Error("url parameter is required by the extract API");
  }

  Parameters call = parameter;
  call["engine"] = "extract";
  return call;
}

} // namespace serpapi

#endif
