// Demonstrates Client::extract(): a web page as Markdown, a website's URLs, and a small crawl.
// Uses up to 4 search credits: scrape 1, map 1, crawl 1 per extracted page (max_pages=2).
// SerpApi Extract API docs: https://serpapi.com/extract-api
#include <cstdlib>
#include <iostream>
#include <rapidjson/document.h>
#include <serpapi.hpp>
#include <string>

static const char *string_member(const rapidjson::Value &object, const char *name) {
  if (object.IsObject() && object.HasMember(name) && object[name].IsString()) {
    return object[name].GetString();
  }
  return "";
}

static const char *search_id(const rapidjson::Document &results) {
  if (results.IsObject() && results.HasMember("search_metadata")) {
    return string_member(results["search_metadata"], "id");
  }
  return "";
}

int main() {
  const char *env_p = std::getenv("SERPAPI_API_KEY");
  if (env_p == nullptr || *env_p == '\0') {
    std::cout << "SERPAPI_API_KEY not set, skipping example" << std::endl;
    return 0;
  }

  // extract() sets engine=extract itself.
  serpapi::Client client({{"api_key", env_p}});
  // A crawl extracts several pages in one request: allow more than the default 60 seconds.
  client.set_timeout(120);

  try {
    // 1. scrape (default mode): one page, its main content as Markdown
    rapidjson::Document page = client.extract({{"url", "https://example.com/"}});
    if (!page.IsObject() || !page.HasMember("markdown") || !page["markdown"].IsString()) {
      std::cerr << "Unexpected response: no markdown" << std::endl;
      return 1;
    }
    const std::string markdown = page["markdown"].GetString();
    std::cout << "scrape (" << search_id(page) << "): " << markdown.size() << " bytes of Markdown"
              << std::endl;
    std::cout << markdown.substr(0, 300) << std::endl;

    // 2. map: the website's URLs, from page links and sitemaps
    rapidjson::Document map = client.extract({{"url", "https://books.toscrape.com/"}, {"mode", "map"}});
    if (!map.IsObject() || !map.HasMember("urls") || !map["urls"].IsArray()) {
      std::cerr << "Unexpected response: no urls" << std::endl;
      return 1;
    }
    std::cout << "map (" << search_id(map) << "): " << map["urls"].Size() << " urls" << std::endl;
    std::size_t printed = 0;
    for (const auto &url : map["urls"].GetArray()) {
      const char *link = url.IsString() ? url.GetString() : string_member(url, "url");
      std::cout << "  " << link << std::endl;
      if (++printed == 3) break;
    }

    // 3. crawl: follow links and extract each page (one credit per extracted page)
    rapidjson::Document crawl = client.extract({{"url", "https://books.toscrape.com/"},
                                                {"mode", "crawl"},
                                                {"max_pages", "2"},
                                                {"max_depth", "1"}});
    if (!crawl.IsObject() || !crawl.HasMember("pages") || !crawl["pages"].IsArray()) {
      std::cerr << "Unexpected response: no pages" << std::endl;
      return 1;
    }
    std::cout << "crawl (" << search_id(crawl) << "): " << crawl["pages"].Size() << " pages" << std::endl;
    for (const auto &crawled : crawl["pages"].GetArray()) {
      std::cout << "  " << string_member(crawled, "url") << std::endl;
    }
  } catch (const serpapi::Error &e) {
    std::cerr << "Request failed: " << e.cause() << " (HTTP " << e.http_code() << ")" << std::endl;
    return 1;
  }

  return 0;
}
