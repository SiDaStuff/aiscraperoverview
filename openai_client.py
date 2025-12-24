"""OpenAI API client for generating summaries."""
import json
import requests
import file_utils


class OpenAIClient:
    """OpenAI API client."""
    
    API_URL = "https://api.openai.com/v1/chat/completions"
    
    def __init__(self, api_key, model):
        """Initialize OpenAI client."""
        self.api_key = api_key
        self.model = model
    
    def build_prompt(self, scraped_data):
        """Build comprehensive prompt from scraped data."""
        prompt_parts = []
        prompt_parts.append("You are an expert research analyst preparing comprehensive interview research. ")
        prompt_parts.append("Analyze the following website data and provide an extremely detailed, thorough summary. ")
        prompt_parts.append("Be comprehensive, specific, and include as much relevant information as possible.\n\n")
        
        prompt_parts.append("INSTRUCTIONS:\n")
        prompt_parts.append("- Provide a comprehensive overview of the company/organization\n")
        prompt_parts.append("- Include key products, services, and offerings\n")
        prompt_parts.append("- Detail company culture, values, mission, and vision\n")
        prompt_parts.append("- Highlight recent news, press releases, or blog posts\n")
        prompt_parts.append("- Note any technical details, technologies used, or industry focus\n")
        prompt_parts.append("- Include information about team, leadership, or company structure if available\n")
        prompt_parts.append("- Mention any notable achievements, partnerships, or milestones\n")
        prompt_parts.append("- Describe the company's market position and competitive advantages\n")
        prompt_parts.append("- Include any relevant details about the industry or market\n")
        prompt_parts.append("- Be specific with names, dates, numbers, and concrete details\n")
        prompt_parts.append("- Organize information in clear, logical sections\n")
        prompt_parts.append("- Aim for maximum detail and comprehensiveness\n\n")
        
        if scraped_data.company_name:
            prompt_parts.append(f"COMPANY NAME: {scraped_data.company_name}\n")
        
        if scraped_data.role_context:
            prompt_parts.append(f"ROLE/INTERVIEW CONTEXT: {scraped_data.role_context}\n")
            prompt_parts.append("(Please pay special attention to information relevant to this role)\n")
        
        if scraped_data.notes:
            prompt_parts.append(f"ADDITIONAL NOTES: {scraped_data.notes}\n")
        
        prompt_parts.append(f"\nWEBSITE URL: {scraped_data.website_url}\n")
        prompt_parts.append(f"SCRAPED PAGES: {len(scraped_data.pages)}\n")
        prompt_parts.append("=" * 80 + "\n\n")
        
        for idx, page in enumerate(scraped_data.pages, 1):
            prompt_parts.append(f"\n{'='*80}\n")
            prompt_parts.append(f"PAGE {idx}/{len(scraped_data.pages)}: {page.type.upper()} PAGE\n")
            prompt_parts.append(f"URL: {page.url}\n")
            if page.title:
                prompt_parts.append(f"TITLE: {page.title}\n")
            prompt_parts.append(f"\nCONTENT:\n{page.content}\n")
            
            # Add image information if available
            if hasattr(page, 'images') and page.images:
                prompt_parts.append(f"\nIMAGES FOUND ({len(page.images)}):\n")
                for img_idx, img in enumerate(page.images[:15], 1):  # Increased to 15 images per page
                    img_desc = []
                    if img.get('alt'):
                        img_desc.append(f"Alt text: {img['alt']}")
                    if img.get('title'):
                        img_desc.append(f"Title: {img['title']}")
                    if img.get('src'):
                        img_desc.append(f"Image URL: {img['src']}")
                    if img_desc:
                        prompt_parts.append(f"  Image {img_idx}: {' | '.join(img_desc)}\n")
            
            prompt_parts.append(f"\n{'='*80}\n")
        
        prompt_parts.append("\n\n")
        prompt_parts.append("Now provide a comprehensive, detailed summary covering all aspects mentioned in the instructions. ")
        prompt_parts.append("Be thorough, specific, and include as much information as possible. ")
        prompt_parts.append("Organize your response with clear sections and use specific details, numbers, and names wherever available.\n")
        
        return "".join(prompt_parts)
    
    def make_api_request(self, prompt, status_callback=None):
        """Make API request to OpenAI."""
        if status_callback:
            status_callback("Preparing API request...", 0, 0)
        
        headers = {
            "Content-Type": "application/json",
            "Authorization": f"Bearer {self.api_key}"
        }
        
        payload = {
            "model": self.model,
            "messages": [
                {"role": "user", "content": prompt}
            ],
            "temperature": 0.7,
            "max_tokens": 4000  # Increased for more detailed responses
        }
        
        try:
            if status_callback:
                status_callback("Sending request to OpenAI API...", 0, 0)
            response = requests.post(
                self.API_URL,
                headers=headers,
                json=payload,
                timeout=120  # Increased timeout for longer responses
            )
            
            if response.status_code != 200:
                if status_callback:
                    status_callback(f"API error: {response.status_code}", 0, 0)
                return f"Error: API request failed with code {response.status_code}\nResponse: {response.text}"
            
            if status_callback:
                status_callback("Processing AI response...", 0, 0)
            
            data = response.json()
            
            if "choices" in data and len(data["choices"]) > 0:
                if "message" in data["choices"][0] and "content" in data["choices"][0]["message"]:
                    if status_callback:
                        status_callback("AI summary generated successfully!", 1, 1)
                    return data["choices"][0]["message"]["content"]
            
            return "Error: Unexpected response format"
        except requests.exceptions.RequestException as e:
            return f"Error: Network request failed: {str(e)}"
        except json.JSONDecodeError as e:
            return f"Error: Failed to parse API response: {str(e)}"
        except Exception as e:
            return f"Error: {str(e)}"
    
    def generate_summary(self, scraped_data, status_callback=None):
        """Generate summary from scraped data."""
        if status_callback:
            status_callback("Building comprehensive prompt...", 0, 0)
        prompt = self.build_prompt(scraped_data)
        return self.make_api_request(prompt, status_callback)
    
    def generate_summary_with_prompt(self, custom_prompt, scraped_data, status_callback=None):
        """Generate summary with custom prompt."""
        if status_callback:
            status_callback("Building prompt with custom instructions...", 0, 0)
        base_prompt = self.build_prompt(scraped_data)
        full_prompt = f"{custom_prompt}\n\n{base_prompt}"
        return self.make_api_request(full_prompt, status_callback)
    
    def save_summary(self, summary, file_path):
        """Save summary to text file."""
        return file_utils.write_file(file_path, summary)

