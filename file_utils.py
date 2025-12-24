"""File utility functions for cross-platform file operations."""
import os
import re
from pathlib import Path


def get_home_directory():
    """Get home directory path (cross-platform)."""
    return str(Path.home())


def get_config_directory():
    """Get config directory path."""
    home = get_home_directory()
    if not home:
        return ""
    return os.path.join(home, "interviewscraper")


def get_config_file_path():
    """Get config file path."""
    config_dir = get_config_directory()
    if not config_dir:
        return ""
    return os.path.join(config_dir, "config.json")


def create_directory(path):
    """Create directory if it doesn't exist."""
    if directory_exists(path):
        return True
    try:
        os.makedirs(path, exist_ok=True)
        return True
    except OSError:
        return False


def sanitize_url_for_folder(url):
    """Sanitize URL for use as folder name."""
    result = url
    
    # Remove protocol
    if "://" in result:
        result = result.split("://", 1)[1]
    
    # Remove www.
    if result.startswith("www."):
        result = result[4:]
    
    # Replace invalid characters with underscore
    result = re.sub(r'[^a-zA-Z0-9._-]', '_', result)
    
    # Remove trailing dots/underscores
    result = result.rstrip('._')
    
    return result


def read_file(file_path):
    """Read file content."""
    try:
        with open(file_path, 'r', encoding='utf-8') as f:
            return f.read()
    except (IOError, OSError):
        return ""


def write_file(file_path, content):
    """Write file content."""
    try:
        # Create directory if it doesn't exist
        directory = os.path.dirname(file_path)
        if directory and not directory_exists(directory):
            create_directory(directory)
        
        with open(file_path, 'w', encoding='utf-8') as f:
            f.write(content)
        return True
    except (IOError, OSError):
        return False


def file_exists(file_path):
    """Check if file exists."""
    return os.path.isfile(file_path)


def directory_exists(path):
    """Check if directory exists."""
    return os.path.isdir(path)

