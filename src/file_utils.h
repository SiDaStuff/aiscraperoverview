#ifndef FILE_UTILS_H
#define FILE_UTILS_H

#include <string>
#include <vector>

namespace FileUtils {
    // Get home directory path (cross-platform)
    std::string getHomeDirectory();
    
    // Get config directory path
    std::string getConfigDirectory();
    
    // Get config file path
    std::string getConfigFilePath();
    
    // Create directory if it doesn't exist
    bool createDirectory(const std::string& path);
    
    // Sanitize URL for use as folder name
    std::string sanitizeUrlForFolder(const std::string& url);
    
    // Read file content
    std::string readFile(const std::string& filePath);
    
    // Write file content
    bool writeFile(const std::string& filePath, const std::string& content);
    
    // Check if file exists
    bool fileExists(const std::string& filePath);
    
    // Check if directory exists
    bool directoryExists(const std::string& path);
}

#endif // FILE_UTILS_H

