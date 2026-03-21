import random
import sys

def load_corpus(filepath):
    try:
        with open(filepath, 'r', encoding='utf-8') as f:
            content = f.read()
        return content
    except FileNotFoundError:
        print(f"Error: File not found at {filepath}")
        sys.exit(1)

def tokenize(content):
    # Mimics the simple split logic in C++: _corpus.indexOf(' ', start)
    # The C++ code splits by space, and trims the result.
    raw_words = content.split(' ') # Rough approximation of C++ split
    # C++ code: word.trim(); if (word.length() > 0) push_back
    words = []
    for w in raw_words:
        w = w.strip()
        if len(w) > 0:
            words.append(w)
    return words

def get_random_start_index(words):
    count = 0
    while count < 100:
        idx = random.randint(0, len(words) - 1)
        word = words[idx]
        if len(word) > 0 and word[0].isupper():
            return idx
        count += 1
    return 0

def is_valid_end_word(word):
    w = word.lower()
    if not w: return False
    
    last_char = w[-1]
    if last_char in ['.', '!', '?']:
        return True
        
    bad_endings = ["the", "and", "or", "of", "to", "a", "an",
                   "is", "at", "in", "on", "for", "with", "my",
                   "our", "your", "his", "her", "their", "but"]
                   
    if w in bad_endings:
        return False
        
    return True

def generate_phrase(words, min_len, max_len):
    if not words:
        return "No corpus loaded."
        
    phrase_parts = []
    current_idx = get_random_start_index(words)
    target_len = random.randint(min_len, max_len)
    
    phrase_parts.append(words[current_idx])
    length = 1
    
    while length < target_len:
        current_word = words[current_idx]
        
        # Next index logic
        current_idx += 1
        if current_idx >= len(words):
            current_idx = 0
            
        # Jump mechanic: 30% chance (random(0, 100) < 30)
        if random.randint(0, 99) < 30:
             # Find another instance
             search_start = random.randint(0, len(words) - 1)
             found = False
             for i in range(len(words)):
                 idx = (search_start + i) % len(words)
                 if words[idx] == current_word:
                     current_idx = idx + 1
                     found = True
                     break
             
             if current_idx >= len(words):
                 current_idx = 0
        
        next_word = words[current_idx]
        phrase_parts.append(next_word)
        length += 1
        
    # Post-processing: remove bad endings
    while True:
        if not phrase_parts:
            break
        last_word = phrase_parts[-1]
        if is_valid_end_word(last_word):
            break
        else:
            phrase_parts.pop()
            length -= 1
            if length < 1:
                break
                
    return " ".join(phrase_parts)

if __name__ == "__main__":
    corpus_path = "/Users/danielmiller/Documents/Code Projects/Spirit Box/data/corpus.txt"
    content = load_corpus(corpus_path)
    words = tokenize(content)
    
    print(f"Loaded {len(words)} words.")
    print("-" * 20)
    
    for i in range(10):
        # Using similar min/max lengths as seen in main.cpp (3-10ish)
        phrase = generate_phrase(words, 3, 10)
        print(f"{i+1}: {phrase}")
