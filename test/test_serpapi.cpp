// Tests against the live SerpApi service.
#include "../src/serpapi.hpp"
#include <gtest/gtest.h>
#include <cstdlib>
#include <string>

// Skips the test when SERPAPI_KEY is unset or empty; otherwise provides a
// Google client with that key.
class LiveApi : public ::testing::Test {
protected:
  void SetUp() override {
    const char *key = std::getenv("SERPAPI_KEY");
    if (key == nullptr || *key == '\0') {
      GTEST_SKIP() << "SERPAPI_KEY not set";
    }
    api_key_ = key;
  }

  serpapi::Client google() const { return serpapi::Client({{"api_key", api_key_}, {"engine", "google"}}); }

  std::string api_key_;
};

TEST_F(LiveApi, search) {
  rapidjson::Document d = google().search({{"q", "coffee"}, {"location", "Austin,TX"}});

  ASSERT_TRUE(d.HasMember("search_metadata"));
  ASSERT_EQ(d["search_metadata"]["status"], "Success");
}

// No api_key needed, so this test always runs.
TEST(client, location) {
  serpapi::Client client;
  rapidjson::Document doc = client.location({{"q", "Austin"}, {"limit", "3"}});
  ASSERT_TRUE(doc.IsArray());
  ASSERT_GT(doc.GetArray().Size(), 1u);
}

TEST_F(LiveApi, account) {
  rapidjson::Document d = serpapi::Client({{"api_key", api_key_}}).account();
  ASSERT_TRUE(d.HasMember("account_id"));
}

TEST_F(LiveApi, search_archive) {
  serpapi::Client client = google();
  rapidjson::Document d = client.search({{"q", "coffee"}, {"location", "Austin,TX"}});

  ASSERT_TRUE(d.HasMember("search_metadata"));
  ASSERT_TRUE(d["search_metadata"].HasMember("id"));
  ASSERT_TRUE(d["search_metadata"]["id"].IsString());
  ASSERT_EQ(d["search_metadata"]["status"], "Success");
  const std::string id = d["search_metadata"]["id"].GetString();

  rapidjson::Document archived = client.search_archive(id);
  ASSERT_TRUE(archived.HasMember("search_metadata"));
  ASSERT_TRUE(archived["search_metadata"].HasMember("id"));
  EXPECT_EQ(std::string(archived["search_metadata"]["id"].GetString()), id);
}

TEST_F(LiveApi, search_archive_md) {
  serpapi::Client client = google();
  rapidjson::Document d = client.search({{"q", "coffee"}, {"location", "Austin,TX"}});
  ASSERT_TRUE(d.HasMember("search_metadata"));
  const std::string id = d["search_metadata"]["id"].GetString();

  std::string markdown = client.search_archive_md(id);
  ASSERT_FALSE(markdown.empty());
  EXPECT_NE(markdown.find(id), std::string::npos);
}

TEST_F(LiveApi, html) {
  std::string html = google().html({{"q", "coffee"}});
  ASSERT_FALSE(html.empty());
  EXPECT_NE(html.find("coffee"), std::string::npos);
}

TEST_F(LiveApi, markdown) {
  std::string markdown = google().markdown({{"q", "coffee"}});
  ASSERT_FALSE(markdown.empty());
  EXPECT_NE(markdown.find("coffee"), std::string::npos);
}

// Checks the Extract API metadata and records the search id in the test report.
static void expectExtractSuccess(const rapidjson::Document &d) {
  ASSERT_TRUE(d.IsObject());
  ASSERT_TRUE(d.HasMember("search_metadata"));
  ASSERT_EQ(d["search_metadata"]["status"], "Success");
  ASSERT_TRUE(d["search_metadata"]["id"].IsString());
  ::testing::Test::RecordProperty("search_id", d["search_metadata"]["id"].GetString());
  ASSERT_TRUE(d.HasMember("search_parameters"));
  EXPECT_EQ(d["search_parameters"]["engine"], "extract");
}

// The google() client sets engine=google as a default; extract() must replace it.
TEST_F(LiveApi, extract_scrape) {
  rapidjson::Document d = google().extract({{"url", "https://example.com/"}, {"timeout", "30000"}});
  expectExtractSuccess(d);
  ASSERT_TRUE(d.HasMember("markdown") || d.HasMember("page_information"));
  if (d.HasMember("markdown")) {
    ASSERT_TRUE(d["markdown"].IsString());
    EXPECT_NE(std::string(d["markdown"].GetString()).find("Example Domain"), std::string::npos);
  }
  // The call-level timeout reaches the API as its fetch timeout, in milliseconds.
  EXPECT_EQ(d["search_parameters"]["timeout"], "30000");
}

// An out-of-range fetch timeout is rejected by the API, which confirms it is
// read there as milliseconds and not consumed by the client.
TEST_F(LiveApi, extract_timeout_out_of_range_throws) {
  try {
    google().extract({{"url", "https://example.com/"}, {"timeout", "500"}});
    FAIL() << "expected serpapi::Error";
  } catch (const serpapi::Error &e) {
    EXPECT_EQ(e.http_code(), 400);
    EXPECT_NE(e.cause().find("milliseconds"), std::string::npos) << e.cause();
  }
}

TEST_F(LiveApi, extract_map) {
  serpapi::Client client({{"api_key", api_key_}});
  rapidjson::Document d = client.extract({{"url", "https://books.toscrape.com/"}, {"mode", "map"}});
  expectExtractSuccess(d);
  ASSERT_TRUE(d.HasMember("urls"));
  ASSERT_TRUE(d["urls"].IsArray());
  EXPECT_GT(d["urls"].Size(), 0u);
}

// Crawl uses one credit per extracted page, so keep max_pages small.
TEST_F(LiveApi, extract_crawl) {
  serpapi::Client client({{"api_key", api_key_}});
  client.set_timeout(120);
  rapidjson::Document d = client.extract({{"url", "https://books.toscrape.com/"},
                                          {"mode", "crawl"},
                                          {"max_pages", "2"},
                                          {"max_depth", "1"}});
  expectExtractSuccess(d);
  ASSERT_TRUE(d.HasMember("pages"));
  ASSERT_TRUE(d["pages"].IsArray());
  EXPECT_GE(d["pages"].Size(), 1u);
  EXPECT_LE(d["pages"].Size(), 2u);
}

// A search with no results returns HTTP 200 with an error in the body; it must
// still throw, independent of the HTTP status.
// The quoted token never appears on example.com, and nfpr=1 stops Google from
// auto-correcting it. Google ignores a site: filter on an unknown domain, so a
// bare site:<random>.invalid query now returns results.
static const serpapi::Parameters kNoResults = {
    {"q", "\"zxqvjkwplmrtnbhgfqqzzxxkkvvwwjjhh\" site:example.com"}, {"nfpr", "1"}};

TEST_F(LiveApi, search_no_results_throws_with_http_200) {
  try {
    google().search(kNoResults);
    FAIL() << "expected serpapi::Error";
  } catch (const serpapi::Error &e) {
    EXPECT_EQ(e.http_code(), 200);
    EXPECT_EQ(e.cause(), "Google hasn't returned any results for this query.");
    EXPECT_NE(e.payload().find("search_metadata"), std::string::npos);
  }
}

TEST_F(LiveApi, markdown_no_results_throws_with_http_200) {
  try {
    google().markdown(kNoResults);
    FAIL() << "expected serpapi::Error";
  } catch (const serpapi::Error &e) {
    EXPECT_EQ(e.http_code(), 200);
    EXPECT_EQ(e.cause(), "Google hasn't returned any results for this query.");
  }
}
