#include "SleepQueue.h"

#include <FsHelpers.h>
#include <HalStorage.h>
#include <Logging.h>

#include "CrossPointState.h"

namespace SleepQueue {

bool resolveFolder(std::string& folder) {
  folder.clear();
  if (!APP_STATE.preferredSleepFolderPath.empty() && Storage.exists(APP_STATE.preferredSleepFolderPath.c_str())) {
    folder = APP_STATE.preferredSleepFolderPath;
    return true;
  }
  char resolved[16];
  if (FsHelpers::resolveRootDirectoryIgnoreCase("/.sleep", resolved, sizeof(resolved)) && Storage.exists(resolved)) {
    folder = resolved;
    return true;
  }
  if (FsHelpers::resolveRootDirectoryIgnoreCase("/sleep", resolved, sizeof(resolved)) && Storage.exists(resolved)) {
    folder = resolved;
    return true;
  }
  if (!Storage.mkdir("/sleep")) {
    LOG_ERR("SLPQ", "Cannot create /sleep");
    return false;
  }
  folder = "/sleep";
  return true;
}

}  // namespace SleepQueue
