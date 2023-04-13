#pragma once

#include <projectexplorer/runcontrol.h>


namespace BazelProjectManager::Internal {

/// This creates workers to launch Bazel targets. Actual work is delegated to BazelTargetRunner.
class BazelRunWorkerFactory final : public ProjectExplorer::RunWorkerFactory {
public:
  BazelRunWorkerFactory();
};

}  // namespace BazelProjectManager::Internal
