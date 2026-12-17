#pragma once

#include <string>

class Epub;

// Supplies the Modern default and preserves explicitly chosen per-book dictionaries.
namespace DictionaryEraPick {
// Apply the default unless a manual choice is saved.
void apply(const Epub& epub);
// An empty path clears the manual choice and restores the default.
void setBookChoice(const std::string& cachePath, const std::string& dictPath);
// True when the reader picked this book's dictionary by hand.
bool isManual(const std::string& cachePath);
}  // namespace DictionaryEraPick
