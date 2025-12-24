#ifndef CONFIG_MANAGER_H
#define CONFIG_MANAGER_H

#include <string>
#include <vector>

class ConfigManager {
public:
    ConfigManager();
    
    // Load configuration from file
    bool loadConfig();
    
    // Save configuration to file
    bool saveConfig();
    
    // Check if config exists (first run check)
    bool configExists();
    
    // Get API key (actual key, not hash)
    std::string getAPIKey() const { return apiKey; }
    
    // Set API key (will be hashed when saved)
    void setAPIKey(const std::string& key);
    
    // Get API key hash
    std::string getAPIKeyHash() const { return apiKeyHash; }
    
    // Get selected model
    std::string getModel() const { return model; }
    
    // Set model
    void setModel(const std::string& m) { model = m; }
    
    // Hash API key using SHA-256
    static std::string hashAPIKey(const std::string& key);
    
    // Get available models
    static std::vector<std::string> getAvailableModels();
    
private:
    std::string apiKey;
    std::string apiKeyHash;
    std::string model;
    std::string configPath;
    
    void initializeConfigPath();
};

#endif // CONFIG_MANAGER_H

