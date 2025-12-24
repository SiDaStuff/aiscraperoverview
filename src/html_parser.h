#ifndef HTML_PARSER_H
#define HTML_PARSER_H

#include <string>
#include <vector>

struct PageContent {
    std::string title;
    std::string textContent;
    std::vector<std::string> links;
};

struct RelevantLink {
    std::string url;
    std::string type; // "about", "product", "blog", "press", etc.
};

namespace HtmlParser {
    // Parse HTML and extract content
    PageContent parseHTML(const std::string& html);
    
    // Find relevant links (about, product, blog, press, etc.)
    std::vector<RelevantLink> findRelevantLinks(const std::string& html, const std::string& baseUrl);
    
    // Extract text content from HTML (strip tags)
    std::string extractTextContent(const std::string& html);
    
    // Extract title from HTML
    std::string extractTitle(const std::string& html);
    
    // Extract all links from HTML
    std::vector<std::string> extractLinks(const std::string& html);
    
    // Resolve relative URL to absolute URL
    std::string resolveUrl(const std::string& baseUrl, const std::string& relativeUrl);
    
    // Check if URL is from same domain
    bool isSameDomain(const std::string& url1, const std::string& url2);
    
    // Get domain from URL
    std::string getDomain(const std::string& url);
}

#endif // HTML_PARSER_H

