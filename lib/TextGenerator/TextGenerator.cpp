#include "TextGenerator.h"

TextGenerator::TextGenerator() : _fileSize(0) {}

bool TextGenerator::begin() {
  if (!LittleFS.begin()) {
    Serial.println("LittleFS Mount Failed");
    return false;
  }

  File file = LittleFS.open("/corpus.txt", "r");
  if (!file) {
    Serial.println("Failed to open corpus.txt");
    return false;
  }
  _fileSize = file.size();
  file.close();

  Serial.printf("Corpus found. Size: %d bytes\n", _fileSize);
  return true;
}

String TextGenerator::readWordAt(size_t &offset) {
  File file = LittleFS.open("/corpus.txt", "r");
  if (!file)
    return "";

  // Safety clamp
  if (offset >= _fileSize)
    offset = 0;

  file.seek(offset);

  // Read untill we find a non-space (start of word)
  while (file.available()) {
    char c = file.read();
    offset++;
    if (c != ' ' && c != '\n' && c != '\r') {
      // We found the start. Backtrack one char to read it properly or just keep
      // it. It's just one char. Let's start capturing.
      String word = "";
      word += c;

      // Capture rest of word
      while (file.available()) {
        char c2 = file.read();
        offset++;
        if (c2 == ' ' || c2 == '\n' || c2 == '\r') {
          break; // End of word
        }
        word += c2;
      }
      file.close();
      return word;
    }
  }

  file.close();
  return ""; // End of file
}

size_t TextGenerator::getRandomStartOffset() {
  // Try random seeks
  int attempts = 0;
  while (attempts < 50) {
    size_t randPos = random(0, _fileSize - 1);

    // Align to next word
    // Crude alignment: read until space, then next is start
    File file = LittleFS.open("/corpus.txt", "r");
    if (file) {
      file.seek(randPos);
      // Scan for space
      while (file.available()) {
        char c = file.read();
        randPos++;
        if (c == ' ' || c == '\n')
          break;
      }
      file.close();

      // Now randPos is at a delimiter. The *next* readWordAt will skip it and
      // find a word.
      size_t checkOffset = randPos;
      String word = readWordAt(checkOffset);

      if (word.length() > 0 && isupper(word.charAt(0))) {
        return randPos; // This delimiter offset is a good starting point
      }
    }
    attempts++;
  }
  return 0;
}

bool TextGenerator::isValidEndWord(const String &word) {
  String w = word;
  w.toLowerCase();

  if (w.length() == 0)
    return false;

  char last = w.charAt(w.length() - 1);
  if (last == '.' || last == '!' || last == '?')
    return true;

  const char *bad[] = {"the", "and",  "or",  "of",  "to",    "a",    "an",
                       "is",  "at",   "in",  "on",  "for",   "with", "my",
                       "our", "your", "his", "her", "their", "but"};

  for (const char *b : bad) {
    if (w == b)
      return false;
  }
  return true;
}

String TextGenerator::generatePhrase(int minLength, int maxLength) {
  if (_fileSize == 0)
    return "No corpus.";

  int targetLen = random(minLength, maxLength + 1);
  String words[6]; // max 6 words
  int filled = 0;

  while (filled < targetLen) {
    // Pick a random starting position for this segment
    size_t segOffset = getRandomStartOffset();

    // Decide segment length: 1-6, but don't exceed remaining slots
    int remaining = targetLen - filled;
    int segLen = random(1, min(remaining, 6) + 1);

    // Read consecutive words from this segment
    for (int i = 0; i < segLen; i++) {
      String word = readWordAt(segOffset);
      if (word.length() == 0) {
        segOffset = 0;
        word = readWordAt(segOffset);
      }
      if (word.length() > 0) {
        words[filled] = word;
        filled++;
      }
    }
  }

  // Build phrase
  String phrase = "";
  for (int i = 0; i < filled; i++) {
    if (i > 0)
      phrase += " ";
    phrase += words[i];
  }

  // Remove bad ending
  while (true) {
    int lastSpace = phrase.lastIndexOf(' ');
    if (lastSpace == -1)
      break;

    String lastWord = phrase.substring(lastSpace + 1);
    if (isValidEndWord(lastWord)) {
      break;
    } else {
      phrase = phrase.substring(0, lastSpace);
      filled--;
      if (filled < 1)
        break;
    }
  }

  // Filter unwanted punctuation (keep spaces, alphanumerics, '?', '!')
  String filteredPhrase = "";
  for (unsigned int i = 0; i < phrase.length(); i++) {
    char c = phrase.charAt(i);
    if (isalnum(c) || c == ' ' || c == '?' || c == '!' || c == '\'') {
      filteredPhrase += c;
    }
  }

  // Capitalize first letter just in case
  if (filteredPhrase.length() > 0) {
    String firstChar = String(filteredPhrase.charAt(0));
    firstChar.toUpperCase();
    filteredPhrase = firstChar + filteredPhrase.substring(1);
  }

  // Check for chapter headers
  String testLower = filteredPhrase;
  testLower.toLowerCase();
  if (testLower.indexOf("chapter") != -1 || testLower.indexOf("chaper") != -1 ||
      testLower.indexOf("xiv") != -1) {
    return generatePhrase(minLength, maxLength); // Retry
  }

  return filteredPhrase;
}
