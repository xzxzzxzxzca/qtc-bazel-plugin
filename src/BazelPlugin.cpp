#include "BazelPlugin.h"

// Qt Creator API:
#include <app/app_version.h>
#include <coreplugin/icore.h>
#include <coreplugin/icontext.h>
#include <coreplugin/actionmanager/actionmanager.h>
#include <coreplugin/actionmanager/command.h>
#include <coreplugin/actionmanager/actioncontainer.h>
#include <coreplugin/coreconstants.h>
#include <projectexplorer/projectmanager.h>
#include <projectexplorer/runconfiguration.h>
#include <projectexplorer/runcontrol.h>

// Our stuff:
#include "BazelBuildConfiguration.h"
#include "BazelBuildStep.h"
#include "BazelCleanStep.h"
#include "BazelRunWorkerFactory.h"
#include "BazelDebugWorkerFactory.h"
#include "BazelProject.h"
#include "BazelRunConfiguration.h"
#include "BazelTargetDeviceFactory.h"
#include "logging.h"


namespace BazelProjectManager::Internal {

/// This is just a collection of components brought in by the plugin which register themselves and
/// hook into various aspects of the IDE.
struct PluginGuts
{
  BazelBuildStepFactory buildStepFactory;
  BazelCleanStepFactory cleanStepFactory;
  BazelBuildConfigurationFactory buildConfigFactory;

  // This exists basically just to fend of annoying built-in run/debug support mechanisms.
  BazelTargetDeviceFactory deviceFactory;

  // When launching a build target, the IDE works like this:
  //   ProjectExplorerPluginPrivate::executeRunConfiguration()
  //   RunControl::copyDataFromRunConfiguration()
  //   RunConfiguration::runnable()
  //
  // Here RunConfiguration uses its "command line getter" member, which can be overridden.
  // RunControl then invokes RunWorker::start
  // RunWorker has access to its RunControl and can fetch run mode and command line from it. It is
  // then responsible for carrying out the actual launching activities, like creating processes, or
  // sending commands to an external device/emulator.

  // Used for configuring the run/debug parameters.
  BazelRunConfigurationFactory runConfigurationFactory;

  // Running support.
  BazelRunWorkerFactory runWorkerFactory;

  // Debugging support.
  BazelDebugWorkerFactory debugWorkerFactory;
};


// --- BazelPlugin ---

BazelPlugin::BazelPlugin() = default;

BazelPlugin::~BazelPlugin() = default;

bool BazelPlugin::initialize(const QStringList &arguments, QString *errorString)
{
  Q_UNUSED(arguments)
  Q_UNUSED(errorString)

  qCDebug(BazelPluginLog) << __PRETTY_FUNCTION__;

  ProjectExplorer::ProjectManager::registerProjectType<BazelProject>("text/x-bazel");
  _guts = std::make_unique<PluginGuts>();

  // TODO: Add actions to menus. Connect to other plugins' signals

  // TODO: Add file overlay icons.
  // FileIconProvider::registerIconOverlayForFilename(Constants::Icons::BAZEL, "WORKSPACE.bazel");
  // FileIconProvider::registerIconOverlayForFilename(Constants::Icons::BAZEL, "WORKSPACE");
  // FileIconProvider::registerIconOverlayForFilename(Constants::Icons::BAZEL, "BUILD");

  return true;
}

ExtensionSystem::IPlugin::ShutdownFlag BazelPlugin::aboutToShutdown()
{
  // Save settings
  // Disconnect from signals that are not needed during shutdown
  // Hide UI (if you add UI that is not in the main window directly)
  return SynchronousShutdown;
}

} // namespace BazelProjectManager::Internal
