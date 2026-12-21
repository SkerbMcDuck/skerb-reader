// Skerb additions to OtaUpdater for the simulator. The simulator excludes OtaUpdater.cpp and takes the upstream
// methods from its own simulator_ota.cpp, so only the Skerb-only methods are stubbed here.
#ifdef SIMULATOR
#include "OtaUpdater.h"

OtaUpdater::OtaUpdaterError OtaUpdater::installTools(ProgressCallback, void*) { return NO_UPDATE; }
int OtaUpdater::currentBuild() { return 0; }
#endif
