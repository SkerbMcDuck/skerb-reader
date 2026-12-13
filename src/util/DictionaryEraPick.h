#pragma once

class Epub;

// Picks a book's dictionary by when it was written, once per book. Dictionary folders named with a year
// ("Johnson 1755", "Webster 1828", "Webster 1913") are era dictionaries; a book gets the one nearest its publication
// year (the OPF's dc:date), or keeps the global dictionary when it is newer than the last era plus 30 years. A book
// whose dictionary was already chosen, by hand or by this, is left alone.
namespace DictionaryEraPick {
void applyIfUnset(Epub& epub);
}
