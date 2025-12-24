#ifndef SCRAPER_H
#define SCRAPER_H

#include <string>
#include <vector>
#include <nlohmann/json.hpp>

struct ScrapedPage {
    std::string url;
    std::string title;
    std::string content;
    std::string type; // "main", "about", "product", "blog", "press"
};

struct ScrapeResult {
    std::string companyName;
    std::string websiteUrl;
    std::string roleContext;
    std::string notes;
    std::vector<ScrapedPage> pages;
    std::string scrapedAt;
};

class Scraper {
public:
    Scraper();
    
    // Main scraping function
    ScrapeResult scrapeWebsite(const std::string& url, 
                               const std::string& companyName = "",
                               const std::string& roleContext = "",
                               const std::string& notes = "");
    
    // Fetch a single page
    std::string fetchPage(const std::string& url);
    
    // Validate if URL returns a valid page (HTTP 200)
    bool validatePage(const std::string& url);
    
    // Save scrape result to JSON file
    bool saveToJson(const ScrapeResult& result, const std::string& outputPath);
    
private:
    // Maximum number of pages to scrape
    static const int MAX_PAGES = 20;
    
    // Already visited URLs to prevent loops
    std::vector<std::string> visitedUrls;
    
    // Check if URL was already visited
    bool isVisited(const std::string& url);
    
    // Mark URL as visited
    void markVisited(const std::string& url);
    
    // Reset visited URLs
    void resetVisited();
};

#endif // SCRAPER_H

