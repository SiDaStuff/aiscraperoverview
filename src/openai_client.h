#ifndef OPENAI_CLIENT_H
#define OPENAI_CLIENT_H

#include <string>
#include "scraper.h"

class OpenAIClient {
public:
    OpenAIClient(const std::string& apiKey, const std::string& model);
    
    // Generate summary from scraped data
    std::string generateSummary(const ScrapeResult& scrapedData);
    
    // Generate summary with custom prompt
    std::string generateSummaryWithPrompt(const std::string& prompt, const ScrapeResult& scrapedData);
    
    // Save summary to text file
    bool saveSummary(const std::string& summary, const std::string& filePath);
    
private:
    std::string apiKey;
    std::string model;
    
    // Make API request to OpenAI
    std::string makeAPIRequest(const std::string& prompt);
    
    // Build prompt from scraped data
    std::string buildPrompt(const ScrapeResult& scrapedData);
};

#endif // OPENAI_CLIENT_H

