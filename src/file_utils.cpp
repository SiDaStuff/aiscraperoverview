#include "file_utils.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cctype>

#ifdef _WIN32
#include <windows.h>
#include <shlobj.h>
#else
#include <unistd.h>
#include <sys/stat.h>
#include <pwd.h>
#include <errno.h>
#endif

namespace FileUtils {
    
    std::string getHomeDirectory() {
#ifdef _WIN32
        char path[MAX_PATH];
        if (SUCCEEDED(SHGetFolderPathA(NULL, CSIDL_PROFILE, NULL, 0, path))) {
            return std::string(path);
        }
        // Fallback to environment variable
        const char* home = getenv("USERPROFILE");
        if (home) return std::string(home);
        home = getenv("HOMEPATH");
        if (home) {
            const char* drive = getenv("HOMEDRIVE");
            if (drive) {
                return std::string(drive) + std::string(home);
            }
        }
        return "";
#else
        const char* home = getenv("HOME");
        if (home) return std::string(home);
        
        // Fallback to passwd entry
        struct passwd* pw = getpwuid(getuid());
        if (pw && pw->pw_dir) {
            return std::string(pw->pw_dir);
        }
        return "";
#endif
    }
    
    std::string getConfigDirectory() {
        std::string home = getHomeDirectory();
        if (home.empty()) return "";
        
#ifdef _WIN32
        return home + "\\interviewscraper";
#else
        return home + "/interviewscraper";
#endif
    }
    
    std::string getConfigFilePath() {
        std::string configDir = getConfigDirectory();
        if (configDir.empty()) return "";
        
#ifdef _WIN32
        return configDir + "\\config.json";
#else
        return configDir + "/config.json";
#endif
    }
    
    bool createDirectory(const std::string& path) {
        if (directoryExists(path)) {
            return true;
        }
        
#ifdef _WIN32
        return CreateDirectoryA(path.c_str(), NULL) != 0 || GetLastError() == ERROR_ALREADY_EXISTS;
#else
        return mkdir(path.c_str(), 0755) == 0 || errno == EEXIST;
#endif
    }
    
    std::string sanitizeUrlForFolder(const std::string& url) {
        std::string result = url;
        
        // Remove protocol
        size_t pos = result.find("://");
        if (pos != std::string::npos) {
            result = result.substr(pos + 3);
        }
        
        // Remove www.
        if (result.substr(0, 4) == "www.") {
            result = result.substr(4);
        }
        
        // Replace invalid characters with underscore
        for (char& c : result) {
            if (!std::isalnum(c) && c != '.' && c != '-' && c != '_') {
                c = '_';
            }
        }
        
        // Remove trailing dots/underscores
        while (!result.empty() && (result.back() == '.' || result.back() == '_')) {
            result.pop_back();
        }
        
        return result;
    }
    
    std::string readFile(const std::string& filePath) {
        std::ifstream file(filePath, std::ios::binary);
        if (!file.is_open()) {
            return "";
        }
        
        std::ostringstream buffer;
        buffer << file.rdbuf();
        return buffer.str();
    }
    
    bool writeFile(const std::string& filePath, const std::string& content) {
        std::ofstream file(filePath, std::ios::binary);
        if (!file.is_open()) {
            return false;
        }
        
        file << content;
        file.close();
        return file.good();
    }
    
    bool fileExists(const std::string& filePath) {
        std::ifstream file(filePath);
        return file.good();
    }
    
    bool directoryExists(const std::string& path) {
#ifdef _WIN32
        DWORD dwAttrib = GetFileAttributesA(path.c_str());
        return (dwAttrib != INVALID_FILE_ATTRIBUTES && 
                (dwAttrib & FILE_ATTRIBUTE_DIRECTORY));
#else
        struct stat info;
        if (stat(path.c_str(), &info) != 0) {
            return false;
        }
        return (info.st_mode & S_IFDIR) != 0;
#endif
    }
}

