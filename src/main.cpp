#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <curl/curl.h>
#include "config_manager.h"
#include "file_utils.h"
#include "scraper.h"
#include "openai_client.h"

void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void printHeader() {
    std::cout << "========================================\n";
    std::cout << "   Interview Scraper CLI\n";
    std::cout << "========================================\n\n";
}

void printMenu() {
    std::cout << "Main Menu:\n";
    std::cout << "  A - Settings (Modify API key and model)\n";
    std::cout << "  R - Run (Scrape website and generate summary)\n";
    std::cout << "  E - Exit\n";
    std::cout << "\nEnter your choice: ";
}

std::string getInput(const std::string& prompt) {
    std::string input;
    std::cout << prompt;
    std::getline(std::cin, input);
    return input;
}

void firstRunSetup(ConfigManager& config) {
    clearScreen();
    printHeader();
    std::cout << "First Run Setup\n";
    std::cout << "===============\n\n";
    
    // Get API key
    std::string apiKey = getInput("Enter your OpenAI API key: ");
    if (apiKey.empty()) {
        std::cout << "Error: API key cannot be empty.\n";
        exit(1);
    }
    config.setAPIKey(apiKey);
    
    // Get model selection
    std::cout << "\nAvailable models:\n";
    std::vector<std::string> models = ConfigManager::getAvailableModels();
    for (size_t i = 0; i < models.size(); i++) {
        std::cout << "  " << (i + 1) << ". " << models[i] << "\n";
    }
    
    std::string modelChoice = getInput("\nSelect model (1-3): ");
    int choice = 0;
    try {
        choice = std::stoi(modelChoice);
        if (choice >= 1 && choice <= static_cast<int>(models.size())) {
            config.setModel(models[choice - 1]);
        } else {
            config.setModel(models[0]); // Default to first model
        }
    } catch (...) {
        config.setModel(models[0]); // Default to first model
    }
    
    // Save config
    if (config.saveConfig()) {
        std::cout << "\nConfiguration saved successfully!\n";
    } else {
        std::cout << "\nError: Failed to save configuration.\n";
        exit(1);
    }
    
    std::cout << "\nPress Enter to continue...";
    std::cin.get();
}

void settingsMenu(ConfigManager& config) {
    clearScreen();
    printHeader();
    std::cout << "Settings\n";
    std::cout << "========\n\n";
    
    std::cout << "Current model: " << config.getModel() << "\n";
    std::cout << "API key hash: " << config.getAPIKeyHash() << "\n\n";
    
    std::string choice = getInput("Update API key? (y/n): ");
    if (choice == "y" || choice == "Y") {
        std::string apiKey = getInput("Enter new OpenAI API key: ");
        if (!apiKey.empty()) {
            config.setAPIKey(apiKey);
        }
    }
    
    std::cout << "\n";
    std::vector<std::string> models = ConfigManager::getAvailableModels();
    for (size_t i = 0; i < models.size(); i++) {
        std::cout << "  " << (i + 1) << ". " << models[i];
        if (models[i] == config.getModel()) {
            std::cout << " (current)";
        }
        std::cout << "\n";
    }
    
    choice = getInput("\nSelect model (1-3) or press Enter to skip: ");
    if (!choice.empty()) {
        try {
            int modelChoice = std::stoi(choice);
            if (modelChoice >= 1 && modelChoice <= static_cast<int>(models.size())) {
                config.setModel(models[modelChoice - 1]);
            }
        } catch (...) {
            // Invalid input, skip
        }
    }
    
    if (config.saveConfig()) {
        std::cout << "\nSettings saved successfully!\n";
    } else {
        std::cout << "\nError: Failed to save settings.\n";
    }
    
    std::cout << "\nPress Enter to continue...";
    std::cin.get();
}

bool isValidUrl(const std::string& url) {
    return url.find("http://") == 0 || url.find("https://") == 0;
}

void runScraper(ConfigManager& config) {
    clearScreen();
    printHeader();
    std::cout << "Run Scraper\n";
    std::cout << "===========\n\n";
    
    // Get inputs
    std::string companyName = getInput("Company name (optional): ");
    std::string websiteUrl;
    
    while (true) {
        websiteUrl = getInput("Website URL (required): ");
        if (websiteUrl.empty()) {
            std::cout << "Error: Website URL is required.\n";
            continue;
        }
        if (!isValidUrl(websiteUrl)) {
            std::cout << "Error: URL must start with http:// or https://\n";
            continue;
        }
        break;
    }
    
    std::string roleContext = getInput("Role/Interview context (optional): ");
    std::string notes = getInput("Notes (optional): ");
    
    std::cout << "\nScraping website...\n";
    
    // Scrape website
    Scraper scraper;
    ScrapeResult result = scraper.scrapeWebsite(websiteUrl, companyName, roleContext, notes);
    
    if (result.pages.empty()) {
        std::cout << "Error: Failed to scrape website or no pages found.\n";
        std::cout << "Press Enter to continue...";
        std::cin.get();
        return;
    }
    
    std::cout << "Found " << result.pages.size() << " page(s).\n";
    
    // Save to JSON
    std::string sanitizedUrl = FileUtils::sanitizeUrlForFolder(websiteUrl);
    std::string dataDir = "data/" + sanitizedUrl;
    
    if (!FileUtils::createDirectory("data")) {
        std::cout << "Warning: Failed to create data directory.\n";
    }
    
    if (!FileUtils::createDirectory(dataDir)) {
        std::cout << "Warning: Failed to create data directory for website.\n";
    }
    
    std::string jsonPath = dataDir + "/data.json";
#ifdef _WIN32
    jsonPath = dataDir + "\\data.json";
#endif
    
    if (scraper.saveToJson(result, jsonPath)) {
        std::cout << "Data saved to: " << jsonPath << "\n";
    } else {
        std::cout << "Warning: Failed to save data to JSON.\n";
    }
    
    std::cout << "\nGenerating AI summary...\n";
    
    // Generate summary
    OpenAIClient aiClient(config.getAPIKey(), config.getModel());
    std::string summary = aiClient.generateSummary(result);
    
    if (summary.find("Error:") == 0) {
        std::cout << summary << "\n";
        std::cout << "Press Enter to continue...";
        std::cin.get();
        return;
    }
    
    std::cout << "\n" << std::string(60, '=') << "\n";
    std::cout << "AI Summary\n";
    std::cout << std::string(60, '=') << "\n\n";
    std::cout << summary << "\n\n";
    std::cout << std::string(60, '=') << "\n\n";
    
    // Options after summary
    while (true) {
        std::cout << "Options:\n";
        std::cout << "  S - Save summary to file\n";
        std::cout << "  I - Iterate (modify prompt and regenerate)\n";
        std::cout << "  C - Continue (return to main menu)\n";
        std::string choice = getInput("\nEnter your choice: ");
        
        if (choice == "s" || choice == "S") {
            std::string summaryPath = dataDir + "/summary.txt";
#ifdef _WIN32
            summaryPath = dataDir + "\\summary.txt";
#endif
            
            if (aiClient.saveSummary(summary, summaryPath)) {
                std::cout << "Summary saved to: " << summaryPath << "\n";
            } else {
                std::cout << "Error: Failed to save summary.\n";
            }
        } else if (choice == "i" || choice == "I") {
            std::string customPrompt = getInput("Enter additional prompt or modification: ");
            std::cout << "\nRegenerating summary...\n";
            summary = aiClient.generateSummaryWithPrompt(customPrompt, result);
            
            std::cout << "\n" << std::string(60, '=') << "\n";
            std::cout << "Updated AI Summary\n";
            std::cout << std::string(60, '=') << "\n\n";
            std::cout << summary << "\n\n";
            std::cout << std::string(60, '=') << "\n\n";
        } else if (choice == "c" || choice == "C") {
            break;
        } else {
            std::cout << "Invalid choice. Please try again.\n";
        }
    }
    
    std::cout << "\nPress Enter to continue...";
    std::cin.get();
}

int main() {
    // Initialize curl globally
    curl_global_init(CURL_GLOBAL_DEFAULT);
    
    ConfigManager config;
    
    // Check if first run
    if (!config.configExists()) {
        firstRunSetup(config);
    } else {
        // Load existing config
        if (!config.loadConfig()) {
            std::cout << "Error: Failed to load configuration. Please delete config file and restart.\n";
            curl_global_cleanup();
            return 1;
        }
    }
    
    // Main menu loop
    while (true) {
        clearScreen();
        printHeader();
        printMenu();
        
        std::string choice;
        std::getline(std::cin, choice);
        
        // Convert to uppercase
        std::transform(choice.begin(), choice.end(), choice.begin(), ::toupper);
        
        if (choice == "A") {
            settingsMenu(config);
        } else if (choice == "R") {
            runScraper(config);
        } else if (choice == "E") {
            std::cout << "Goodbye!\n";
            break;
        } else {
            std::cout << "Invalid choice. Please try again.\n";
            std::cout << "Press Enter to continue...";
            std::cin.get();
        }
    }
    
    // Cleanup curl
    curl_global_cleanup();
    
    return 0;
}

