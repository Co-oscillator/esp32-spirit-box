#ifndef TEXT_GENERATOR_H
#define TEXT_GENERATOR_H

#include <Arduino.h>
#include <FS.h>
#include <LittleFS.h>

class TextGenerator {
public:
  TextGenerator();
  bool begin();
  String generatePhrase(int minLength, int maxLength);

private:
  size_t _fileSize;

  // Helper to read a word starting from a rough offset
  // Returns the word and updates offset to the end of that word
  String readWordAt(size_t &offset);

  // Helper to find a random valid starting offset (Capitalized word)
  size_t getRandomStartOffset();

  // Helper to check if a word is valid to end a phrase
  bool isValidEndWord(const String &word);
};

#endif
