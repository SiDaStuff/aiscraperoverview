"""HTML parsing utilities for extracting content and links."""
import re
from urllib.parse import urljoin, urlparse
from bs4 import BeautifulSoup


class PageContent:
    """Container for parsed page content."""
    def __init__(self):
        self.title = ""
        self.text_content = ""
        self.links = []
        self.images = []  # List of image info dicts with 'src', 'alt', 'title'


class RelevantLink:
    """Container for relevant link information."""
    def __init__(self, url, link_type):
        self.url = url
        self.type = link_type


def extract_title(html):
    """Extract title from HTML."""
    try:
        soup = BeautifulSoup(html, 'html.parser')
        title_tag = soup.find('title')
        if title_tag:
            return title_tag.get_text().strip()
    except Exception:
        pass
    
    # Fallback to regex if BeautifulSoup fails
    match = re.search(r'<title[^>]*>(.*?)</title>', html, re.IGNORECASE | re.DOTALL)
    if match:
        title = match.group(1)
        # Decode basic HTML entities
        title = re.sub(r'&(?:amp|lt|gt|quot|apos|nbsp);', ' ', title)
        return title.strip()
    
    return ""


def extract_text_content(html, base_url=""):
    """Extract text content from HTML (strip tags), excluding headers and footers."""
    try:
        soup = BeautifulSoup(html, 'html.parser')
        
        # Remove script and style tags
        for tag in soup(["script", "style", "noscript", "iframe"]):
            tag.decompose()
        
        # Remove header, footer, and nav elements
        for tag in soup.find_all(['header', 'footer', 'nav']):
            tag.decompose()
        
        # Remove common header/footer class/id patterns
        header_footer_selectors = [
            {'class': re.compile(r'header|top-bar|topbar|site-header', re.I)},
            {'class': re.compile(r'footer|site-footer|bottom-bar', re.I)},
            {'id': re.compile(r'header|top-bar|topbar|site-header', re.I)},
            {'id': re.compile(r'footer|site-footer|bottom-bar', re.I)},
            {'class': re.compile(r'navigation|nav-menu|main-nav', re.I)},
            {'id': re.compile(r'navigation|nav-menu|main-nav', re.I)},
        ]
        
        for selector in header_footer_selectors:
            for tag in soup.find_all(attrs=selector):
                tag.decompose()
        
        # Also remove common header/footer patterns in divs
        for tag in soup.find_all(['div', 'section']):
            classes = tag.get('class', [])
            tag_id = tag.get('id', '')
            classes_str = ' '.join(classes).lower() if classes else ''
            combined = (classes_str + ' ' + tag_id.lower()).strip()
            
            if any(keyword in combined for keyword in ['header', 'footer', 'top-bar', 'topbar', 
                                                        'site-header', 'site-footer', 'navigation', 
                                                        'nav-menu', 'main-nav', 'menu-bar']):
                tag.decompose()
        
        # Get text from main content areas (main, article, section, div)
        content_parts = []
        
        # Try to find main content areas first
        main_content = soup.find(['main', 'article'])
        if main_content:
            content_parts.append(main_content.get_text())
        else:
            # Fallback: get all text but prioritize content areas
            for tag in soup.find_all(['section', 'div', 'p', 'h1', 'h2', 'h3', 'h4', 'h5', 'h6', 'li', 'td', 'th']):
                text = tag.get_text().strip()
                if text:
                    content_parts.append(text)
        
        # If no main content found, get all remaining text
        if not content_parts:
            text = soup.get_text()
        else:
            text = ' '.join(content_parts)
        
        # Clean up whitespace
        lines = (line.strip() for line in text.splitlines())
        chunks = (phrase.strip() for line in lines for phrase in line.split("  "))
        text = ' '.join(chunk for chunk in chunks if chunk)
        
        return text
    except Exception:
        # Fallback to regex-based extraction
        text = html
        
        # Remove script and style tags and their content
        text = re.sub(r'<script[^>]*>.*?</script>', '', text, flags=re.IGNORECASE | re.DOTALL)
        text = re.sub(r'<style[^>]*>.*?</style>', '', text, flags=re.IGNORECASE | re.DOTALL)
        text = re.sub(r'<header[^>]*>.*?</header>', '', text, flags=re.IGNORECASE | re.DOTALL)
        text = re.sub(r'<footer[^>]*>.*?</footer>', '', text, flags=re.IGNORECASE | re.DOTALL)
        text = re.sub(r'<nav[^>]*>.*?</nav>', '', text, flags=re.IGNORECASE | re.DOTALL)
        
        # Remove HTML tags
        text = re.sub(r'<[^>]+>', ' ', text)
        
        # Decode HTML entities
        text = re.sub(r'&(?:amp|lt|gt|quot|apos|nbsp|#\d+);', ' ', text)
        
        # Clean up whitespace
        text = re.sub(r'\s+', ' ', text)
        text = text.strip()
        
        return text


def extract_links(html):
    """Extract all links from HTML."""
    links = []
    try:
        soup = BeautifulSoup(html, 'html.parser')
        for a_tag in soup.find_all('a', href=True):
            links.append(a_tag['href'])
    except Exception:
        # Fallback to regex
        link_pattern = re.compile(r'<a[^>]+href\s*=\s*["\']([^"\']+)["\'][^>]*>', re.IGNORECASE)
        for match in link_pattern.finditer(html):
            links.append(match.group(1))
    
    return links


def resolve_url(base_url, relative_url):
    """Resolve relative URL to absolute URL."""
    if not relative_url:
        return base_url
    
    # If already absolute URL, return as is
    if '://' in relative_url:
        return relative_url
    
    # Use urljoin for proper URL resolution
    return urljoin(base_url, relative_url)


def get_domain(url):
    """Get domain from URL."""
    try:
        parsed = urlparse(url)
        return parsed.netloc
    except Exception:
        # Fallback parsing
        if '://' not in url:
            return ""
        rest = url.split('://', 1)[1]
        if '/' in rest:
            return rest.split('/', 1)[0]
        return rest


def is_same_domain(url1, url2):
    """Check if URL is from same domain."""
    domain1 = get_domain(url1)
    domain2 = get_domain(url2)
    
    # Remove www. prefix for comparison
    if domain1.startswith("www."):
        domain1 = domain1[4:]
    if domain2.startswith("www."):
        domain2 = domain2[4:]
    
    return domain1 == domain2


def find_relevant_links(html, base_url):
    """Find relevant links (about, product, blog, press, etc.)."""
    relevant_links = []
    all_links = extract_links(html)
    
    # Keywords to look for in URLs or link text
    keywords = [
        ("about", "about"),
        ("product", "product"),
        ("products", "product"),
        ("blog", "blog"),
        ("press", "press"),
        ("news", "press"),
        ("careers", "careers"),
        ("team", "about"),
        ("company", "about"),
        ("story", "about"),
        ("mission", "about"),
        ("values", "about")
    ]
    
    base_domain = get_domain(base_url)
    seen_urls = set()
    
    for link in all_links:
        absolute_url = resolve_url(base_url, link)
        lower_url = absolute_url.lower()
        
        # Check if link is from same domain
        if not is_same_domain(absolute_url, base_url):
            continue
        
        # Skip if already seen
        if absolute_url in seen_urls:
            continue
        
        # Check for keywords
        for keyword, link_type in keywords:
            if keyword in lower_url:
                relevant_links.append(RelevantLink(absolute_url, link_type))
                seen_urls.add(absolute_url)
                break  # Found a match, move to next link
    
    # Remove duplicates (already handled by seen_urls, but sort for consistency)
    relevant_links.sort(key=lambda x: x.url)
    
    return relevant_links


def extract_images(html, base_url=""):
    """Extract images from HTML with their alt text and URLs."""
    images = []
    try:
        soup = BeautifulSoup(html, 'html.parser')
        
        # Remove header/footer images
        for tag in soup.find_all(['header', 'footer', 'nav']):
            tag.decompose()
        
        # Find all img tags
        for img in soup.find_all('img'):
            img_info = {}
            
            # Get src
            src = img.get('src') or img.get('data-src') or img.get('data-lazy-src') or ''
            if src:
                # Resolve relative URLs
                if base_url:
                    img_info['src'] = resolve_url(base_url, src)
                else:
                    img_info['src'] = src
            
            # Get alt text
            img_info['alt'] = img.get('alt', '')
            
            # Get title
            img_info['title'] = img.get('title', '')
            
            # Only add if we have at least src or meaningful alt text
            if img_info.get('src') or img_info.get('alt'):
                images.append(img_info)
        
        # Also look for background images in style attributes
        for tag in soup.find_all(style=True):
            style = tag.get('style', '')
            bg_match = re.search(r'background-image:\s*url\(["\']?([^"\']+)["\']?\)', style, re.I)
            if bg_match:
                img_info = {
                    'src': resolve_url(base_url, bg_match.group(1)) if base_url else bg_match.group(1),
                    'alt': tag.get('alt', '') or tag.get('title', ''),
                    'title': tag.get('title', '')
                }
                images.append(img_info)
    except Exception:
        pass
    
    return images


def parse_html(html, base_url=""):
    """Parse HTML and extract content."""
    content = PageContent()
    content.title = extract_title(html)
    content.text_content = extract_text_content(html, base_url)
    content.links = extract_links(html)
    content.images = extract_images(html, base_url)
    return content

