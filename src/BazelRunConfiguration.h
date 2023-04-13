#pragma once

#include <projectexplorer/runconfiguration.h>


namespace BazelProjectManager::Internal {

class BazelRunConfigurationFactory : public ProjectExplorer::RunConfigurationFactory {
public:
  BazelRunConfigurationFactory();
};


/// This is responsible for setting up various "aspects" of runnable targets. Since most of the
/// controls is done by Bazel, pretty much all that's left to us here is to set up the target's
/// command-line arguments and whether to use a terminal.
/// TODO: Support setting env vars (--test_env) as well as running tests with `bazel test`.
/// Those aspects shall also be automatically presented in the GUI for project run configurations.
class BazelRunConfiguration : public ProjectExplorer::RunConfiguration {
public:
  static const char ID[];

  /// Once registered, this ctor is invoked by the IDE to construct run configuration for one of the
  /// build targets.
  BazelRunConfiguration(ProjectExplorer::Target* target, Utils::Id id);

private:
  /// Updates run configuration from its `BuildTargetInfo`.
  /// Called whenever `RunConfiguration::update` is called.
  void updateTargetInformation();

  /// Modifies a \l Runnable after it has been created by the base implementation.
  void modifyRunnable(ProjectExplorer::Runnable& runnable) const;

  Utils::StringAspect* _targetIdAspect = nullptr;
};

}  // namespace BazelProjectManager::Internal
