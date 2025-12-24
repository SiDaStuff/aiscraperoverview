# Interview Scraper CLI

A Python command-line application that scrapes company websites, extracts relevant pages (about, product, blog, press, etc.), and uses OpenAI API to generate interview research summaries.

## Features

- **Website Scraping**: Automatically discovers and scrapes relevant pages from company websites
- **AI-Powered Summaries**: Uses OpenAI API to generate comprehensive interview research summaries
- **Configurable**: Store and manage OpenAI API keys and model selection
- **Data Persistence**: Saves scraped data as JSON and summaries as text files
- **Iterative Refinement**: Modify prompts and regenerate summaries

## Requirements

### Dependencies

- **Python 3.7** or later
- **requests**: For HTTP requests (website scraping and OpenAI API)
- **beautifulsoup4**: For HTML parsing

### Installing Dependencies

1. **Install Python**: Download from [python.org](https://www.python.org/downloads/) or use your system's package manager

2. **Install dependencies**:
   ```bash
   pip install -r requirements.txt
   ```

   Or install individually:
   ```bash
   pip install requests beautifulsoup4
   ```

## Running the Project

1. **Navigate to the project directory**

2. **Run the application**:
   ```bash
   python main.py
   ```

   Or on some systems:
   ```bash
   python3 main.py
   ```

## Usage

### First Run

On first launch, the application will prompt you to:
1. Enter your OpenAI API key (will be hashed with SHA-256 for privacy)
2. Select a model from available options:
   - gpt-4o
   - gpt-4o-mini
   - gpt-4-turbo
   - gpt-3.5-turbo

Configuration is saved to `{home}/interviewscraper/config.json`

### Main Menu

- **A - Settings**: Modify OpenAI API key and model selection
- **R - Run**: Start the scraping workflow
- **E - Exit**: Quit the application

### Running a Scrape

1. Select **R** from the main menu
2. Enter the following information:
   - **Company name** (optional)
   - **Website URL** (required, must start with http:// or https://)
   - **Role/Interview context** (optional)
   - **Notes** (optional)

3. The application will:
   - Scrape the main website page
   - Discover relevant pages (about, product, blog, press, etc.)
   - Validate that pages exist
   - Extract text content from each page
   - Save all data to `data/{sanitized_url}/data.json`

4. Generate AI summary:
   - Sends scraped data to OpenAI API
   - Displays the summary

5. After summary generation:
   - **S - Save**: Save summary to `data/{sanitized_url}/summary.txt`
   - **I - Iterate**: Modify the prompt and regenerate the summary
   - **C - Continue**: Return to main menu

## Project Structure

```
interview-scraper/
├── main.py                   # Entry point, menu system
├── config_manager.py         # Configuration management
├── scraper.py                # Website scraping logic
├── openai_client.py          # OpenAI API integration
├── file_utils.py             # File I/O and path handling
├── html_parser.py             # HTML parsing utilities
├── requirements.txt           # Python dependencies
├── data/                     # Scraped data storage (created at runtime)
│   └── {website_url}/        # Per-website folders
│       ├── data.json         # Scraped page data
│       └── summary.txt       # AI-generated summary (optional)
├── README.md                  # This file
└── .gitignore
```

## Data Format

### Scraped Data (data.json)

```json
{
    "company_name": "Example Corp",
    "website_url": "https://example.com",
    "role_context": "Software Engineer",
    "notes": "Interview next week",
    "scraped_at": "2024-01-15 10:30:00 UTC",
    "pages": [
        {
            "url": "https://example.com",
            "title": "Home - Example Corp",
            "content": "Extracted text content...",
            "type": "main"
        },
        {
            "url": "https://example.com/about",
            "title": "About Us",
            "content": "Company information...",
            "type": "about"
        }
    ]
}
```

## Configuration

Configuration is stored in `{home}/interviewscraper/config.json`:

```json
{
    "api_key": "sk-...",
    "api_key_hash": "sha256_hash_here",
    "model": "gpt-4"
}
```

**Note**: The API key is stored in plain text in the config file. The hash is provided for verification purposes only. Keep your config file secure!

## Limitations

- Maximum of 15 pages scraped per website
- Only scrapes pages from the same domain
- Requires valid OpenAI API key with sufficient credits
- Network timeouts set to 30 seconds for page fetching

## Troubleshooting

### Installation Issues

- **pip not found**: Ensure Python is installed and pip is available. On some systems, use `pip3` instead of `pip`
- **Permission errors**: Use `pip install --user -r requirements.txt` or a virtual environment
- **Module not found**: Ensure all dependencies are installed: `pip install -r requirements.txt`

### Runtime Issues

- **API key errors**: Verify your OpenAI API key is correct and has credits
- **Scraping fails**: Check internet connection and verify the website URL is accessible
- **No pages found**: The website may not have discoverable links matching the keywords
- **Import errors**: Ensure you're running from the project root directory and all dependencies are installed

## License

This project is provided as-is for educational and personal use.

