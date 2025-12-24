#include "config_manager.h"
#include "file_utils.h"
#include <nlohmann/json.hpp>
#include <openssl/sha.h>
#include <sstream>
#include <iomanip>
#include <vector>
#include <cstring>

using json = nlohmann::json;

ConfigManager::ConfigManager() : model("gpt-4") {
    initializeConfigPath();
}

void ConfigManager::initializeConfigPath() {
    configPath = FileUtils::getConfigFilePath();
}

bool ConfigManager::configExists() {
    return FileUtils::fileExists(configPath);
}

bool ConfigManager::loadConfig() {
    if (!configExists()) {
        return false;
    }
    
    std::string content = FileUtils::readFile(configPath);
    if (content.empty()) {
        return false;
    }
    
    try {
        json config = json::parse(content);
        
        if (config.contains("api_key")) {
            apiKey = config["api_key"].get<std::string>();
        }
        
        if (config.contains("api_key_hash")) {
            apiKeyHash = config["api_key_hash"].get<std::string>();
        }
        
        if (config.contains("model")) {
            model = config["model"].get<std::string>();
        }
        
        return true;
    } catch (const json::exception& e) {
        return false;
    }
}

bool ConfigManager::saveConfig() {
    // Ensure config directory exists
    std::string configDir = FileUtils::getConfigDirectory();
    if (configDir.empty()) {
        return false;
    }
    
    if (!FileUtils::createDirectory(configDir)) {
        return false;
    }
    
    // Create JSON object
    json config;
    config["api_key"] = apiKey;
    config["api_key_hash"] = apiKeyHash;
    config["model"] = model;
    
    // Write to file
    std::string content = config.dump(4); // Pretty print with 4 spaces
    return FileUtils::writeFile(configPath, content);
}

void ConfigManager::setAPIKey(const std::string& key) {
    apiKey = key;
    apiKeyHash = hashAPIKey(key);
}

std::string ConfigManager::hashAPIKey(const std::string& key) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256_CTX sha256;
    SHA256_Init(&sha256);
    SHA256_Update(&sha256, key.c_str(), key.length());
    SHA256_Final(hash, &sha256);
    
    // Convert to hex string
    std::ostringstream ss;
    for (int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(hash[i]);
    }
    
    return ss.str();
}

std::vector<std::string> ConfigManager::getAvailableModels() {
    return {"gpt-4", "gpt-4-turbo", "gpt-3.5-turbo"};
}

