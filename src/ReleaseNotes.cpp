#include "ReleaseNotes.h"

#include <I18n.h>

#include <cstring>

const ReleaseNoteItem RELEASE_NOTES[] = {
    {StrId::STR_SKERB_RELEASE_CONTROLS, StrId::STR_SKERB_RELEASE_CONTROLS_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_RELEASE_COVERS, StrId::STR_SKERB_RELEASE_COVERS_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_RELEASE_DICTIONARY, StrId::STR_SKERB_RELEASE_DICTIONARY_BODY, nullptr, 0, nullptr},
};
const size_t RELEASE_NOTES_COUNT = sizeof(RELEASE_NOTES) / sizeof(RELEASE_NOTES[0]);

bool releaseNotesNeedLanguageUpdate() {
  for (size_t i = 0; i < RELEASE_NOTES_COUNT; ++i) {
    const ReleaseNoteItem& item = RELEASE_NOTES[i];
    if (!I18N.hasTranslation(item.title)) return true;
    if (item.body != StrId::_COUNT && !I18N.hasTranslation(item.body)) return true;
  }
  return false;
}

bool releaseNotesOfferLanguageUpdate(const char* preferredCode, const char* activeCode, const uint16_t updateTried) {
  if (!preferredCode || !activeCode || updateTried >= RELEASE_NOTES_REVISION) return false;
  if (!std::strcmp(preferredCode, "EN") || !I18n::supportedDownload(preferredCode)) return false;
  return std::strcmp(preferredCode, activeCode) != 0 || releaseNotesNeedLanguageUpdate();
}
