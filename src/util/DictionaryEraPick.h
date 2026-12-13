#pragma once

#include <string>

class Epub;

// Picks a book's dictionary by when it was written. Dictionary folders named with a year ("Johnson 1755",
// "Webster 1828", "Webster 1913") are era dictionaries; a book gets the one nearest its publication year (the OPF's
// dc:date), or the global dictionary when it is newer than the last era plus 30 years. This is the default for every
// book ("Auto (by year)") and runs on every open, so a corrected year or a newly added dictionary takes effect. Only a
// dictionary picked by hand for the book (marker <cache>/dictionary.manual) stops it.
namespace DictionaryEraPick {
// On book open: reads the publication year from the OPF and applies the pick unless the book has a manual choice.
void apply(Epub& epub);
// Records the reader's own choice for a book. An empty path means "Auto (by year)": the manual marker is removed and
// the pick is applied again right away from the year remembered at the last open.
void setBookChoice(const std::string& cachePath, const std::string& dictPath);
// True when the reader picked this book's dictionary by hand.
bool isManual(const std::string& cachePath);
}  // namespace DictionaryEraPick
