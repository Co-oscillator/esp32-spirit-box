import urllib.request
import re
import os

SOURCES = [
    ("https://www.gutenberg.org/files/2147/2147-0.txt", "Poe"),
    ("https://www.gutenberg.org/files/84/84-0.txt", "Shelley"),
    ("https://www.gutenberg.org/files/1260/1260-0.txt", "Bronte"),
    ("https://www.gutenberg.org/files/345/345-0.txt", "Stoker"),
    # Lovecraft is tricky on Gutenberg due to copyright in some regions, 
    # but "The Shunned House" is usually safe or we can use "The Dunwich Horror" if available.
    # Using a known safe shorter work for Lovecraft or similar style.
    ("https://www.gutenberg.org/cache/epub/68283/pg68283.txt", "Lovecraft_ShunnedHouse") 
]

OUTPUT_FILE = "../data/corpus.txt"

def clean_text(text):
    # Remove Gutenberg headers/footers
    start_marker = "*** START OF THE PROJECT GUTENBERG EBOOK"
    end_marker = "*** END OF THE PROJECT GUTENBERG EBOOK"
    
    start_idx = text.find(start_marker)
    if start_idx != -1:
        text = text[text.find("\n", start_idx) + 1:]
        
    end_idx = text.find(end_marker)
    if end_idx != -1:
        text = text[:end_idx]
        
    # Remove extra whitespace
    text = re.sub(r'\s+', ' ', text).strip()
    return text

def main():
    if not os.path.exists("../data"):
        os.makedirs("../data")
        
    full_corpus = ""
    
    for url, name in SOURCES:
        print(f"Fetching {name} from {url}...")
        try:
            with urllib.request.urlopen(url) as response:
                data = response.read().decode('utf-8-sig') # Handle BOM
                cleaned = clean_text(data)
                full_corpus += cleaned + " "
                print(f"Added {len(cleaned.split())} words from {name}.")
        except Exception as e:
            print(f"Failed to fetch {name}: {e}")
            
    with open(OUTPUT_FILE, "w", encoding="utf-8") as f:
        f.write(full_corpus)
        
    print(f"Total corpus size: {len(full_corpus.split())} words.")
    print(f"Saved to {OUTPUT_FILE}")

if __name__ == "__main__":
    main()
