"""Configuration management for API keys and model selection."""
import json
import hashlib
import file_utils


class ConfigManager:
    """Manages application configuration including API keys and model selection."""
    
    AVAILABLE_MODELS = ["gpt-4o", "gpt-4o-mini", "gpt-4-turbo", "gpt-3.5-turbo"]
    
    def __init__(self):
        """Initialize ConfigManager with default model."""
        self.api_key = ""
        self.api_key_hash = ""
        self.model = "gpt-4o"
        self.config_path = file_utils.get_config_file_path()
    
    def config_exists(self):
        """Check if config file exists (first run check)."""
        return file_utils.file_exists(self.config_path)
    
    def load_config(self):
        """Load configuration from file."""
        if not self.config_exists():
            return False
        
        content = file_utils.read_file(self.config_path)
        if not content:
            return False
        
        try:
            config = json.loads(content)
            
            if "api_key" in config:
                self.api_key = config["api_key"]
            
            if "api_key_hash" in config:
                self.api_key_hash = config["api_key_hash"]
            
            if "model" in config:
                self.model = config["model"]
            
            return True
        except (json.JSONDecodeError, KeyError):
            return False
    
    def save_config(self):
        """Save configuration to file."""
        config_dir = file_utils.get_config_directory()
        if not config_dir:
            return False
        
        if not file_utils.create_directory(config_dir):
            return False
        
        # Create JSON object
        config = {
            "api_key": self.api_key,
            "api_key_hash": self.api_key_hash,
            "model": self.model
        }
        
        # Write to file
        content = json.dumps(config, indent=4)
        return file_utils.write_file(self.config_path, content)
    
    def get_api_key(self):
        """Get API key (actual key, not hash)."""
        return self.api_key
    
    def set_api_key(self, key):
        """Set API key (will be hashed when saved)."""
        self.api_key = key
        self.api_key_hash = self.hash_api_key(key)
    
    def get_api_key_hash(self):
        """Get API key hash."""
        return self.api_key_hash
    
    def get_model(self):
        """Get selected model."""
        return self.model
    
    def set_model(self, model):
        """Set model."""
        self.model = model
    
    @staticmethod
    def hash_api_key(key):
        """Hash API key using SHA-256."""
        return hashlib.sha256(key.encode('utf-8')).hexdigest()
    
    @staticmethod
    def get_available_models():
        """Get available models."""
        return ConfigManager.AVAILABLE_MODELS.copy()

