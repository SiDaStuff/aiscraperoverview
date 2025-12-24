#include "openai_client.h"
#include <curl/curl.h>
#include <nlohmann/json.hpp>
#include <sstream>

using json = nlohmann::json;

// Callback function for curl to write data
static size_t WriteCallback(void* contents, size_t size, size_t nmemb, std::string* data) {
    size_t totalSize = size * nmemb;
    data->append((char*)contents, totalSize);
    return totalSize;
}

OpenAIClient::OpenAIClient(const std::string& apiKey, const std::string& model) 
    : apiKey(apiKey), model(model) {
}

std::string OpenAIClient::buildPrompt(const ScrapeResult& scrapedData) {
    std::ostringstream prompt;
    
    prompt << "Summarize this webpage for interview research.\n\n";
    
    if (!scrapedData.companyName.empty()) {
        prompt << "Company: " << scrapedData.companyName << "\n";
    }
    
    if (!scrapedData.roleContext.empty()) {
        prompt << "Role/Interview Context: " << scrapedData.roleContext << "\n";
    }
    
    if (!scrapedData.notes.empty()) {
        prompt << "Notes: " << scrapedData.notes << "\n";
    }
    
    prompt << "\nWebsite Data:\n";
    prompt << "URL: " << scrapedData.websiteUrl << "\n\n";
    
    for (const auto& page : scrapedData.pages) {
        prompt << "--- " << page.type << " Page: " << page.url << " ---\n";
        if (!page.title.empty()) {
            prompt << "Title: " << page.title << "\n";
        }
        prompt << "Content: " << page.content << "\n\n";
    }
    
    return prompt.str();
}

std::string OpenAIClient::makeAPIRequest(const std::string& prompt) {
    CURL* curl = curl_easy_init();
    if (!curl) {
        return "Error: Failed to initialize CURL";
    }
    
    // Build JSON request
    json request;
    request["model"] = model;
    request["messages"] = json::array({
        {{"role", "user"}, {"content", prompt}}
    });
    request["temperature"] = 0.7;
    request["max_tokens"] = 2000;
    
    std::string jsonData = request.dump();
    
    // Set up curl
    struct curl_slist* headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    std::string authHeader = "Authorization: Bearer " + apiKey;
    headers = curl_slist_append(headers, authHeader.c_str());
    
    std::string responseData;
    
    curl_easy_setopt(curl, CURLOPT_URL, "https://api.openai.com/v1/chat/completions");
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, jsonData.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &responseData);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
    
    CURLcode res = curl_easy_perform(curl);
    
    long responseCode;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &responseCode);
    
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    
    if (res != CURLE_OK) {
        return "Error: Network request failed";
    }
    
    if (responseCode != 200) {
        return "Error: API request failed with code " + std::to_string(responseCode) + "\nResponse: " + responseData;
    }
    
    // Parse response
    try {
        json response = json::parse(responseData);
        if (response.contains("choices") && response["choices"].is_array() && 
            !response["choices"].empty()) {
            if (response["choices"][0].contains("message") && 
                response["choices"][0]["message"].contains("content")) {
                return response["choices"][0]["message"]["content"].get<std::string>();
            }
        }
        return "Error: Unexpected response format";
    } catch (const json::exception& e) {
        return "Error: Failed to parse API response: " + std::string(e.what());
    }
}

std::string OpenAIClient::generateSummary(const ScrapeResult& scrapedData) {
    std::string prompt = buildPrompt(scrapedData);
    return makeAPIRequest(prompt);
}

std::string OpenAIClient::generateSummaryWithPrompt(const std::string& customPrompt, const ScrapeResult& scrapedData) {
    std::string basePrompt = buildPrompt(scrapedData);
    std::string fullPrompt = customPrompt + "\n\n" + basePrompt;
    return makeAPIRequest(fullPrompt);
}

bool OpenAIClient::saveSummary(const std::string& summary, const std::string& filePath) {
    return FileUtils::writeFile(filePath, summary);
}

