"""Main entry point for Interview Scraper CLI."""
import os
import sys
import time
from config_manager import ConfigManager
import file_utils
from scraper import Scraper
from openai_client import OpenAIClient


def clear_screen():
    """Clear the terminal screen."""
    os.system('cls' if os.name == 'nt' else 'clear')


def print_header():
    """Print application header."""
    print("========================================")
    print("   Interview Scraper CLI")
    print("========================================\n")


def print_menu():
    """Print main menu."""
    print("Main Menu:")
    print("  A - Settings (Modify API key and model)")
    print("  R - Run (Scrape website and generate summary)")
    print("  E - Exit")
    print("\nEnter your choice: ", end="")


def get_input(prompt):
    """Get user input."""
    return input(prompt)


def print_status(message, current=0, total=0):
    """Print status message with optional progress."""
    # Clear line and print status
    print(f"\r{message}", end="", flush=True)
    if total > 0:
        percentage = int((current / total) * 100) if total > 0 else 0
        print(f" [{current}/{total}] ({percentage}%)", end="", flush=True)


def show_loading_spinner(message, duration=0.5):
    """Show a simple loading spinner."""
    spinner_chars = ['|', '/', '-', '\\']
    for i in range(int(duration * 4)):
        print(f"\r{message} {spinner_chars[i % 4]}", end="", flush=True)
        time.sleep(0.25)
    print("\r" + " " * (len(message) + 2), end="", flush=True)  # Clear line


def first_run_setup(config):
    """Handle first run setup."""
    clear_screen()
    print_header()
    print("First Run Setup")
    print("===============\n")
    
    # Get API key
    api_key = get_input("Enter your OpenAI API key: ")
    if not api_key:
        print("Error: API key cannot be empty.")
        sys.exit(1)
    config.set_api_key(api_key)
    
    # Get model selection
    print("\nAvailable models:")
    models = ConfigManager.get_available_models()
    for i, model in enumerate(models, 1):
        print(f"  {i}. {model}")
    
    model_choice = get_input(f"\nSelect model (1-{len(models)}): ")
    try:
        choice = int(model_choice)
        if 1 <= choice <= len(models):
            config.set_model(models[choice - 1])
        else:
            config.set_model(models[0])  # Default to first model
    except ValueError:
        config.set_model(models[0])  # Default to first model
    
    # Save config
    if config.save_config():
        print("\nConfiguration saved successfully!")
    else:
        print("\nError: Failed to save configuration.")
        sys.exit(1)
    
    print("\nPress Enter to continue...", end="")
    input()


def settings_menu(config):
    """Handle settings menu."""
    clear_screen()
    print_header()
    print("Settings")
    print("========\n")
    
    print(f"Current model: {config.get_model()}")
    print(f"API key hash: {config.get_api_key_hash()}\n")
    
    choice = get_input("Update API key? (y/n): ")
    if choice.lower() == "y":
        api_key = get_input("Enter new OpenAI API key: ")
        if api_key:
            config.set_api_key(api_key)
    
    print("\n")
    models = ConfigManager.get_available_models()
    for i, model in enumerate(models, 1):
        current = " (current)" if model == config.get_model() else ""
        print(f"  {i}. {model}{current}")
    
    choice = get_input(f"\nSelect model (1-{len(models)}) or press Enter to skip: ")
    if choice:
        try:
            model_choice = int(choice)
            if 1 <= model_choice <= len(models):
                config.set_model(models[model_choice - 1])
        except ValueError:
            pass  # Invalid input, skip
    
    if config.save_config():
        print("\nSettings saved successfully!")
    else:
        print("\nError: Failed to save settings.")
    
    print("\nPress Enter to continue...", end="")
    input()


def is_valid_url(url):
    """Check if URL is valid."""
    return url.startswith("http://") or url.startswith("https://")


def run_scraper(config):
    """Run the scraper workflow."""
    clear_screen()
    print_header()
    print("Run Scraper")
    print("===========\n")
    
    # Get inputs
    company_name = get_input("Company name (optional): ")
    website_url = ""
    
    while True:
        website_url = get_input("Website URL (required): ")
        if not website_url:
            print("Error: Website URL is required.")
            continue
        if not is_valid_url(website_url):
            print("Error: URL must start with http:// or https://")
            continue
        break
    
    role_context = get_input("Role/Interview context (optional): ")
    notes = get_input("Notes (optional): ")
    
    print("\n" + "=" * 60)
    print("Starting Website Scraping")
    print("=" * 60 + "\n")
    
    # Status callback function
    def status_update(message, current, total):
        print_status(message, current, total)
    
    # Scrape website
    scraper = Scraper()
    result = scraper.scrape_website(website_url, company_name, role_context, notes, status_update)
    
    print()  # New line after status updates
    
    if not result.pages:
        print("\n❌ Error: Failed to scrape website or no pages found.")
        print("Press Enter to continue...", end="")
        input()
        return
    
    print(f"\n✓ Successfully scraped {len(result.pages)} page(s).\n")
    
    # Save to JSON
    print("Saving data to JSON...", end="", flush=True)
    sanitized_url = file_utils.sanitize_url_for_folder(website_url)
    data_dir = os.path.join("data", sanitized_url)
    
    if not file_utils.create_directory("data"):
        print(" ⚠ Warning: Failed to create data directory.")
    else:
        print(" ✓", end="", flush=True)
    
    if not file_utils.create_directory(data_dir):
        print(" ⚠ Warning: Failed to create data directory for website.")
    else:
        print(" ✓", end="", flush=True)
    
    json_path = os.path.join(data_dir, "data.json")
    
    if scraper.save_to_json(result, json_path):
        print(f" ✓\n✓ Data saved to: {json_path}\n")
    else:
        print(" ⚠\n⚠ Warning: Failed to save data to JSON.\n")
    
    print("=" * 60)
    print("Generating AI Summary")
    print("=" * 60 + "\n")
    
    # Generate summary with status updates
    ai_client = OpenAIClient(config.get_api_key(), config.get_model())
    summary = ai_client.generate_summary(result, status_update)
    print()  # New line after status updates
    
    if summary.startswith("Error:"):
        print(summary)
        print("Press Enter to continue...", end="")
        input()
        return
    
    print("\n" + "=" * 60)
    print("AI Summary")
    print("=" * 60 + "\n")
    print(summary)
    print("\n" + "=" * 60 + "\n")
    
    # Options after summary
    while True:
        print("Options:")
        print("  S - Save summary to file")
        print("  I - Iterate (modify prompt and regenerate)")
        print("  C - Continue (return to main menu)")
        choice = get_input("\nEnter your choice: ")
        
        if choice.lower() == "s":
            summary_path = os.path.join(data_dir, "summary.txt")
            
            if ai_client.save_summary(summary, summary_path):
                print(f"✓ Summary saved to: {summary_path}")
            else:
                print("❌ Error: Failed to save summary.")
        elif choice.lower() == "i":
            custom_prompt = get_input("Enter additional prompt or modification: ")
            print("\n" + "=" * 60)
            print("Regenerating AI Summary")
            print("=" * 60 + "\n")
            summary = ai_client.generate_summary_with_prompt(custom_prompt, result, status_update)
            print()  # New line after status updates
            
            print("\n" + "=" * 60)
            print("Updated AI Summary")
            print("=" * 60 + "\n")
            print(summary)
            print("\n" + "=" * 60 + "\n")
        elif choice.lower() == "c":
            break
        else:
            print("Invalid choice. Please try again.")
    
    print("\nPress Enter to continue...", end="")
    input()


def main():
    """Main entry point."""
    config = ConfigManager()
    
    # Check if first run
    if not config.config_exists():
        first_run_setup(config)
    else:
        # Load existing config
        if not config.load_config():
            print("Error: Failed to load configuration. Please delete config file and restart.")
            sys.exit(1)
    
    # Main menu loop
    while True:
        clear_screen()
        print_header()
        print_menu()
        
        choice = input().strip().upper()
        
        if choice == "A":
            settings_menu(config)
        elif choice == "R":
            run_scraper(config)
        elif choice == "E":
            print("Goodbye!")
            break
        else:
            print("Invalid choice. Please try again.")
            print("Press Enter to continue...", end="")
            input()


if __name__ == "__main__":
    main()

