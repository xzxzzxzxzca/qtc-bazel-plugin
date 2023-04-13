#include "BazelRunWorkerFactory.h"

// IDE
#include <projectexplorer/projectexplorerconstants.h>

// Own
#include "BazelRunConfiguration.h"
#include "BazelTargetDeviceFactory.h"
#include "BazelTargetRunner.h"


namespace BazelProjectManager::Internal {

// == BazelRunWorkerFactory

BazelRunWorkerFactory::BazelRunWorkerFactory() {
  setProduct<BazelTargetRunner>();
  addSupportedRunMode(ProjectExplorer::Constants::NORMAL_RUN_MODE);
  // Unfortunately, we can't just stick to the ProjectExplorer::Constants::DESKTOP_DEVICE_TYPE.
  // That's because the IDE's Debugger::DebuggerRunWorkerFactory registers itself with an empty list
  // of supported run configurations, and so it takes precedence over any
  // more specific debug worker on the DESKTOP_DEVICE_TYPE just because it was instantiated earlier.
  addSupportedDeviceType(BazelTargetDeviceFactory::DEV_TYPE_ID);
  addSupportedRunConfig(BazelRunConfiguration::ID);
}

}  // namespace BazelProjectManager::Internal
