#pragma once

#include <projectexplorer/runcontrol.h>


namespace BazelProjectManager::Internal {

/// This factory produces instances of `Debugger::DebuggerRunTool` which set up the IDE's debug
/// engine to work with Bazel targets launched under a debug server.
/// @see BazelTargetRunner which is responsible for actually launching the targets.
class BazelDebugWorkerFactory final : public ProjectExplorer::RunWorkerFactory {
public:
  BazelDebugWorkerFactory();
};

}  // namespace BazelProjectManager::Internal
