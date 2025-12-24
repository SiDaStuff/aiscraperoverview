#include "scraper.h"
#include "html_parser.h"
#include "file_utils.h"
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <algorithm>

using json = nlohmann::json;

// Callback function for curl to write data
static size_t WriteCallback(void* contents, size_t size, size_t nmemb, std::string* data) {
    size_t totalSize = size * nmemb;
    data->append((char*)contents, totalSize);
    return totalSize;
}

Scraper::Scraper() {
    // curl_global_init is called in main()
}

ScrapeResult Scraper::scrapeWebsite(const std::string& url, 
                                    const std::string& companyName,
                                    const std::string& roleContext,
                                    const std::string& notes) {
    ScrapeResult result;
    result.companyName = companyName;
    result.websiteUrl = url;
    result.roleContext = roleContext;
    result.notes = notes;
    
    // Get current timestamp
    std::time_t now = std::time(nullptr);
    std::ostringstream oss;
    oss << std::put_time(std::gmtime(&now), "%Y-%m-%d %H:%M:%S UTC");
    result.scrapedAt = oss.str();
    
    resetVisited();
    
    // Fetch main page
    std::string mainPageHtml = fetchPage(url);
    if (mainPageHtml.empty()) {
        return result; // Failed to fetch main page
    }
    
    // Parse main page
    PageContent mainContent = HtmlParser::parseHTML(mainPageHtml);
    ScrapedPage mainPage;
    mainPage.url = url;
    mainPage.title = mainContent.title;
    mainPage.content = mainContent.textContent;
    mainPage.type = "main";
    result.pages.push_back(mainPage);
    markVisited(url);
    
    // Find relevant links
    std::vector<RelevantLink> relevantLinks = HtmlParser::findRelevantLinks(mainPageHtml, url);
    
    // Limit number of pages to scrape
    int pagesScraped = 1;
    for (const auto& link : relevantLinks) {
        if (pagesScraped >= MAX_PAGES) {
            break;
        }
        
        if (isVisited(link.url)) {
            continue;
        }
        
        // Validate page exists
        if (!validatePage(link.url)) {
            continue;
        }
        
        // Fetch and parse page
        std::string pageHtml = fetchPage(link.url);
        if (pageHtml.empty()) {
            continue;
        }
        
        PageContent pageContent = HtmlParser::parseHTML(pageHtml);
        ScrapedPage page;
        page.url = link.url;
        page.title = pageContent.title;
        page.content = pageContent.textContent;
        page.type = link.type;
        result.pages.push_back(page);
        markVisited(link.url);
        pagesScraped++;
    }
    
    return result;
}

std::string Scraper::fetchPage(const std::string& url) {
    CURL* curl = curl_easy_init();
    if (!curl) {
        return "";
    }
    
    std::string responseData;
    
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &responseData);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36");
    
    CURLcode res = curl_easy_perform(curl);
    
    long responseCode;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &responseCode);
    
    curl_easy_cleanup(curl);
    
    if (res != CURLE_OK || responseCode != 200) {
        return "";
    }
    
    return responseData;
}

bool Scraper::validatePage(const std::string& url) {
    CURL* curl = curl_easy_init();
    if (!curl) {
        return false;
    }
    
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_NOBODY, 1L); // HEAD request only
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);
    
    CURLcode res = curl_easy_perform(curl);
    
    long responseCode;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &responseCode);
    
    curl_easy_cleanup(curl);
    
    return (res == CURLE_OK && responseCode == 200);
}

bool Scraper::saveToJson(const ScrapeResult& result, const std::string& outputPath) {
    json j;
    j["company_name"] = result.companyName;
    j["website_url"] = result.websiteUrl;
    j["role_context"] = result.roleContext;
    j["notes"] = result.notes;
    j["scraped_at"] = result.scrapedAt;
    
    json pagesArray = json::array();
    for (const auto& page : result.pages) {
        json pageObj;
        pageObj["url"] = page.url;
        pageObj["title"] = page.title;
        pageObj["content"] = page.content;
        pageObj["type"] = page.type;
        pagesArray.push_back(pageObj);
    }
    j["pages"] = pagesArray;
    
    std::string content = j.dump(4); // Pretty print
    return FileUtils::writeFile(outputPath, content);
}

bool Scraper::isVisited(const std::string& url) {
    return std::find(visitedUrls.begin(), visitedUrls.end(), url) != visitedUrls.end();
}

void Scraper::markVisited(const std::string& url) {
    if (!isVisited(url)) {
        visitedUrls.push_back(url);
    }
}

void Scraper::resetVisited() {
    visitedUrls.clear();
}

