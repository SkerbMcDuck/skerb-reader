#include "ReleaseNotes.h"

#include <I18n.h>

#include <cstring>

// Skerb build log: newest build first, "Test these first" always on top. Replace the test list each build.
const ReleaseNoteItem RELEASE_NOTES[] = {
    {StrId::STR_SKERB_NOTES_TEST_TITLE, StrId::STR_SKERB_NOTES_TEST_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_OTA2_TITLE, StrId::STR_SKERB_NOTES_OTA2_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_OTA_TITLE, StrId::STR_SKERB_NOTES_OTA_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_ART1_TITLE, StrId::STR_SKERB_NOTES_ART1_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_BIG1_TITLE, StrId::STR_SKERB_NOTES_BIG1_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_USB1_TITLE, StrId::STR_SKERB_NOTES_USB1_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_HOME1_TITLE, StrId::STR_SKERB_NOTES_HOME1_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_BOOT1_TITLE, StrId::STR_SKERB_NOTES_BOOT1_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_FNT1_TITLE, StrId::STR_SKERB_NOTES_FNT1_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_CTL1_TITLE, StrId::STR_SKERB_NOTES_CTL1_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_JMP1_TITLE, StrId::STR_SKERB_NOTES_JMP1_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_PRE1_TITLE, StrId::STR_SKERB_NOTES_PRE1_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_READ2_TITLE, StrId::STR_SKERB_NOTES_READ2_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_READ1_TITLE, StrId::STR_SKERB_NOTES_READ1_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_STYLE1_TITLE, StrId::STR_SKERB_NOTES_STYLE1_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_DEC18H_TITLE, StrId::STR_SKERB_NOTES_DEC18H_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_DEC18G_TITLE, StrId::STR_SKERB_NOTES_DEC18G_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_DEC18F_TITLE, StrId::STR_SKERB_NOTES_DEC18F_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_DEC18E_TITLE, StrId::STR_SKERB_NOTES_DEC18E_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_DEC18D_TITLE, StrId::STR_SKERB_NOTES_DEC18D_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_DEC18C_TITLE, StrId::STR_SKERB_NOTES_DEC18C_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_DEC18B_TITLE, StrId::STR_SKERB_NOTES_DEC18B_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_DEC18_TITLE, StrId::STR_SKERB_NOTES_DEC18_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_DEC17B_TITLE, StrId::STR_SKERB_NOTES_DEC17B_BODY, nullptr, 0, nullptr},
    {StrId::STR_SKERB_NOTES_DEC17A_TITLE, StrId::STR_SKERB_NOTES_DEC17A_BODY, nullptr, 0, nullptr},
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
