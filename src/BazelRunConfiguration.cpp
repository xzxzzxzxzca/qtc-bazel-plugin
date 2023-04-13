#include "BazelRunConfiguration.h"

// IDE
#include <projectexplorer/buildsystem.h>
#include <projectexplorer/localenvironmentaspect.h>
#include <projectexplorer/projectexplorerconstants.h>
#include <projectexplorer/runconfigurationaspects.h>
#include <projectexplorer/runcontrol.h>
#include <projectexplorer/target.h>
#include <utils/aspects.h>

// Own
#include "BazelTargetDeviceFactory.h"
#include "plugin_constants.h"


namespace BazelProjectManager::Internal {
using namespace ProjectExplorer;

const char BazelRunConfiguration::ID[] = "BazelProjectManager.RunConfiguration";


BazelRunConfigurationFactory::BazelRunConfigurationFactory()
  : RunConfigurationFactory() {
  registerRunConfiguration<BazelRunConfiguration>(BazelRunConfiguration::ID);
  addSupportedProjectType(Constants::Project::ID);
  addSupportedTargetDeviceType(BazelTargetDeviceFactory::DEV_TYPE_ID);
}


BazelRunConfiguration::BazelRunConfiguration(Target* target, Utils::Id id)
  : ProjectExplorer::RunConfiguration(target, id) {

  _targetIdAspect = addAspect<Utils::StringAspect>();
  QTC_CHECK(_targetIdAspect);
  _targetIdAspect->setLabelText(tr("Target:"));
  addAspect<ArgumentsAspect>(macroExpander());
  addAspect<TerminalAspect>();

  setUpdater([this] { updateTargetInformation(); });
  setRunnableModifier(std::bind(&BazelRunConfiguration::modifyRunnable, this, std::placeholders::_1));

  connect(target, &Target::buildSystemUpdated, this, &RunConfiguration::update);
}

void BazelRunConfiguration::modifyRunnable(ProjectExplorer::Runnable& runnable) const {
  // Bazel has to be run from withing the workspace directory.
  runnable.workingDirectory = project()->rootProjectDirectory();
}

void BazelRunConfiguration::updateTargetInformation() {
  if (!activeBuildSystem())
      return;

  const BuildTargetInfo& bti = buildTargetInfo();
  setDefaultDisplayName(bti.displayName);

  _targetIdAspect->setValue(bti.buildKey);
  aspect<TerminalAspect>()->setUseTerminalHint(bti.usesTerminal);
}

}  // namespace BazelProjectManager::Internal
