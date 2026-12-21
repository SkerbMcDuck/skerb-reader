#pragma once

#include <string>

class Epub;

// Keeps explicitly chosen per-book dictionaries; other books use the reader's default dictionary.
namespace DictionaryEraPick {
// Sets the first default (Modern) and leaves a book unassigned when its chosen dictionary was deleted.
void apply(const Epub& epub);
// An empty path clears the manual choice so the default applies.
void setBookChoice(const std::string& cachePath, const std::string& dictPath);
// True when the reader picked this book's dictionary by hand.
bool isManual(const std::string& cachePath);
}  // namespace DictionaryEraPick
