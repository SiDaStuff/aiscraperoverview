"""Website scraping functionality."""
import json
import time
from datetime import datetime
import requests
from html_parser import parse_html, find_relevant_links
import file_utils


class ScrapedPage:
    """Container for scraped page data."""
    def __init__(self):
        self.url = ""
        self.title = ""
        self.content = ""
        self.type = ""  # "main", "about", "product", "blog", "press"
        self.images = []  # List of image info dicts


class ScrapeResult:
    """Container for scrape result data."""
    def __init__(self):
        self.company_name = ""
        self.website_url = ""
        self.role_context = ""
        self.notes = ""
        self.pages = []
        self.scraped_at = ""


class Scraper:
    """Website scraper class."""
    
    MAX_PAGES = 15
    TIMEOUT = 30
    
    def __init__(self):
        """Initialize scraper."""
        self.visited_urls = []
    
    def scrape_website(self, url, company_name="", role_context="", notes="", status_callback=None):
        """Main scraping function."""
        result = ScrapeResult()
        result.company_name = company_name
        result.website_url = url
        result.role_context = role_context
        result.notes = notes
        
        # Get current timestamp
        result.scraped_at = datetime.utcnow().strftime("%Y-%m-%d %H:%M:%S UTC")
        
        self.reset_visited()
        
        # Fetch main page
        if status_callback:
            status_callback("Fetching main page...", 0, 0)
        main_page_html = self.fetch_page(url)
        if not main_page_html:
            if status_callback:
                status_callback("Failed to fetch main page", 0, 0)
            return result  # Failed to fetch main page
        
        if status_callback:
            status_callback("Parsing main page...", 1, 1)
        
        # Parse main page
        main_content = parse_html(main_page_html, url)
        main_page = ScrapedPage()
        main_page.url = url
        main_page.title = main_content.title
        main_page.content = main_content.text_content
        main_page.images = main_content.images
        main_page.type = "main"
        result.pages.append(main_page)
        self.mark_visited(url)
        
        # Find relevant links
        if status_callback:
            status_callback("Discovering relevant pages...", 1, 1)
        relevant_links = find_relevant_links(main_page_html, url)
        
        if status_callback:
            status_callback(f"Found {len(relevant_links)} potential pages to scrape", 1, 1)
        
        # Limit number of pages to scrape
        pages_scraped = 1
        total_to_scrape = min(len(relevant_links), self.MAX_PAGES - 1)
        
        for idx, link in enumerate(relevant_links, 1):
            if pages_scraped >= self.MAX_PAGES:
                break
            
            if self.is_visited(link.url):
                if status_callback:
                    status_callback(f"Skipping already visited: {link.url}", pages_scraped, total_to_scrape + 1)
                continue
            
            # Validate page exists
            if status_callback:
                status_callback(f"Validating page {idx}/{total_to_scrape}: {link.url[:50]}...", pages_scraped, total_to_scrape + 1)
            if not self.validate_page(link.url):
                if status_callback:
                    status_callback(f"Page validation failed: {link.url}", pages_scraped, total_to_scrape + 1)
                continue
            
            # Fetch and parse page
            if status_callback:
                status_callback(f"Scraping page {idx}/{total_to_scrape}: {link.url[:50]}...", pages_scraped, total_to_scrape + 1)
            page_html = self.fetch_page(link.url)
            if not page_html:
                if status_callback:
                    status_callback(f"Failed to fetch: {link.url}", pages_scraped, total_to_scrape + 1)
                continue
            
            if status_callback:
                status_callback(f"Parsing content: {link.url[:50]}...", pages_scraped, total_to_scrape + 1)
            
            page_content = parse_html(page_html, link.url)
            page = ScrapedPage()
            page.url = link.url
            page.title = page_content.title
            page.content = page_content.text_content
            page.images = page_content.images
            page.type = link.type
            result.pages.append(page)
            self.mark_visited(link.url)
            pages_scraped += 1
            
            if status_callback:
                status_callback(f"✓ Scraped {page.type} page: {page.title[:40] or link.url[:40]}", pages_scraped, total_to_scrape + 1)
        
        if status_callback:
            status_callback(f"Scraping complete! Found {len(result.pages)} page(s)", len(result.pages), len(result.pages))
        
        return result
    
    def fetch_page(self, url):
        """Fetch a single page."""
        try:
            headers = {
                'User-Agent': 'Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36'
            }
            response = requests.get(url, headers=headers, timeout=self.TIMEOUT, allow_redirects=True)
            if response.status_code == 200:
                return response.text
        except Exception:
            pass
        return ""
    
    def validate_page(self, url):
        """Validate if URL returns a valid page (HTTP 200)."""
        try:
            headers = {
                'User-Agent': 'Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36'
            }
            response = requests.head(url, headers=headers, timeout=10, allow_redirects=True)
            return response.status_code == 200
        except Exception:
            return False
    
    def save_to_json(self, result, output_path):
        """Save scrape result to JSON file."""
        data = {
            "company_name": result.company_name,
            "website_url": result.website_url,
            "role_context": result.role_context,
            "notes": result.notes,
            "scraped_at": result.scraped_at,
            "pages": [
                {
                    "url": page.url,
                    "title": page.title,
                    "content": page.content,
                    "type": page.type,
                    "images": page.images
                }
                for page in result.pages
            ]
        }
        
        content = json.dumps(data, indent=4)
        return file_utils.write_file(output_path, content)
    
    def is_visited(self, url):
        """Check if URL was already visited."""
        return url in self.visited_urls
    
    def mark_visited(self, url):
        """Mark URL as visited."""
        if not self.is_visited(url):
            self.visited_urls.append(url)
    
    def reset_visited(self):
        """Reset visited URLs."""
        self.visited_urls.clear()

