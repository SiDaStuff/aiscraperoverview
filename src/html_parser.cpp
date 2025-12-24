#include "html_parser.h"
#include <regex>
#include <algorithm>
#include <cctype>
#include <sstream>

namespace HtmlParser {
    
    std::string extractTitle(const std::string& html) {
        std::regex titleRegex(R"(<title[^>]*>(.*?)</title>)", std::regex_constants::icase);
        std::smatch match;
        
        if (std::regex_search(html, match, titleRegex)) {
            std::string title = match[1].str();
            // Decode basic HTML entities
            std::regex entityRegex(R"(&(?:amp|lt|gt|quot|apos|nbsp);)");
            title = std::regex_replace(title, entityRegex, " ");
            return title;
        }
        
        return "";
    }
    
    std::string extractTextContent(const std::string& html) {
        std::string text = html;
        
        // Remove script and style tags and their content
        std::regex scriptRegex(R"(<script[^>]*>.*?</script>)", std::regex_constants::icase | std::regex_constants::dotall);
        text = std::regex_replace(text, scriptRegex, "");
        
        std::regex styleRegex(R"(<style[^>]*>.*?</style>)", std::regex_constants::icase | std::regex_constants::dotall);
        text = std::regex_replace(text, styleRegex, "");
        
        // Remove HTML tags
        std::regex tagRegex(R"(<[^>]+>)");
        text = std::regex_replace(text, tagRegex, " ");
        
        // Decode HTML entities
        std::regex entityRegex(R"(&(?:amp|lt|gt|quot|apos|nbsp|#\d+);)");
        text = std::regex_replace(text, entityRegex, " ");
        
        // Clean up whitespace
        std::regex whitespaceRegex(R"(\s+)");
        text = std::regex_replace(text, whitespaceRegex, " ");
        
        // Trim
        text.erase(0, text.find_first_not_of(" \t\n\r"));
        text.erase(text.find_last_not_of(" \t\n\r") + 1);
        
        return text;
    }
    
    std::vector<std::string> extractLinks(const std::string& html) {
        std::vector<std::string> links;
        std::regex linkRegex(R"(<a[^>]+href\s*=\s*["']([^"']+)["'][^>]*>)", std::regex_constants::icase);
        
        std::sregex_iterator iter(html.begin(), html.end(), linkRegex);
        std::sregex_iterator end;
        
        for (; iter != end; ++iter) {
            std::smatch match = *iter;
            if (match.size() > 1) {
                links.push_back(match[1].str());
            }
        }
        
        return links;
    }
    
    std::string resolveUrl(const std::string& baseUrl, const std::string& relativeUrl) {
        if (relativeUrl.empty()) {
            return baseUrl;
        }
        
        // If already absolute URL, return as is
        if (relativeUrl.find("://") != std::string::npos) {
            return relativeUrl;
        }
        
        // Extract base URL components
        size_t protocolPos = baseUrl.find("://");
        if (protocolPos == std::string::npos) {
            return relativeUrl;
        }
        
        std::string protocol = baseUrl.substr(0, protocolPos + 3);
        std::string rest = baseUrl.substr(protocolPos + 3);
        
        size_t pathPos = rest.find('/');
        std::string domain = (pathPos == std::string::npos) ? rest : rest.substr(0, pathPos);
        std::string basePath = (pathPos == std::string::npos) ? "/" : rest.substr(pathPos);
        
        // Remove filename from base path if it exists
        size_t lastSlash = basePath.find_last_of('/');
        if (lastSlash != std::string::npos && lastSlash < basePath.length() - 1) {
            basePath = basePath.substr(0, lastSlash + 1);
        }
        
        if (relativeUrl[0] == '/') {
            // Absolute path
            return protocol + domain + relativeUrl;
        } else {
            // Relative path
            return protocol + domain + basePath + relativeUrl;
        }
    }
    
    std::string getDomain(const std::string& url) {
        size_t protocolPos = url.find("://");
        if (protocolPos == std::string::npos) {
            return "";
        }
        
        std::string rest = url.substr(protocolPos + 3);
        size_t pathPos = rest.find('/');
        
        if (pathPos == std::string::npos) {
            return rest;
        }
        
        return rest.substr(0, pathPos);
    }
    
    bool isSameDomain(const std::string& url1, const std::string& url2) {
        std::string domain1 = getDomain(url1);
        std::string domain2 = getDomain(url2);
        
        // Remove www. prefix for comparison
        if (domain1.substr(0, 4) == "www.") {
            domain1 = domain1.substr(4);
        }
        if (domain2.substr(0, 4) == "www.") {
            domain2 = domain2.substr(4);
        }
        
        return domain1 == domain2;
    }
    
    std::vector<RelevantLink> findRelevantLinks(const std::string& html, const std::string& baseUrl) {
        std::vector<RelevantLink> relevantLinks;
        std::vector<std::string> allLinks = extractLinks(html);
        
        // Keywords to look for in URLs or link text
        std::vector<std::pair<std::string, std::string>> keywords = {
            {"about", "about"},
            {"product", "product"},
            {"products", "product"},
            {"blog", "blog"},
            {"press", "press"},
            {"news", "press"},
            {"careers", "careers"},
            {"team", "about"},
            {"company", "about"},
            {"story", "about"},
            {"mission", "about"},
            {"values", "about"}
        };
        
        std::string baseDomain = getDomain(baseUrl);
        
        for (const auto& link : allLinks) {
            std::string absoluteUrl = resolveUrl(baseUrl, link);
            std::string lowerUrl = absoluteUrl;
            std::transform(lowerUrl.begin(), lowerUrl.end(), lowerUrl.begin(), ::tolower);
            
            // Check if link is from same domain
            if (!isSameDomain(absoluteUrl, baseUrl)) {
                continue;
            }
            
            // Check for keywords
            for (const auto& keyword : keywords) {
                if (lowerUrl.find(keyword.first) != std::string::npos) {
                    RelevantLink rl;
                    rl.url = absoluteUrl;
                    rl.type = keyword.second;
                    relevantLinks.push_back(rl);
                    break; // Found a match, move to next link
                }
            }
        }
        
        // Remove duplicates
        std::sort(relevantLinks.begin(), relevantLinks.end(), 
            [](const RelevantLink& a, const RelevantLink& b) {
                return a.url < b.url;
            });
        relevantLinks.erase(
            std::unique(relevantLinks.begin(), relevantLinks.end(),
                [](const RelevantLink& a, const RelevantLink& b) {
                    return a.url == b.url;
                }),
            relevantLinks.end()
        );
        
        return relevantLinks;
    }
    
    PageContent parseHTML(const std::string& html) {
        PageContent content;
        content.title = extractTitle(html);
        content.textContent = extractTextContent(html);
        content.links = extractLinks(html);
        return content;
    }
}

