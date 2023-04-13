#include "BazelDebugWorkerFactory.h"

// Qt
#include <qhostaddress.h>

// IDE
#include <projectexplorer/projectexplorerconstants.h>
#include <debugger/debuggerruncontrol.h>
#include <debugger/debuggerconstants.h>

// Own
#include "BazelRunConfiguration.h"
#include "BazelTargetRunner.h"
#include "BazelTargetDeviceFactory.h"
#include "logging.h"



namespace BazelProjectManager::Internal {

// == BazelDebugRunWorker

class BazelDebugRunWorker final : public ProjectExplorer::SimpleTargetRunner {
public:
  using ProjectExplorer::SimpleTargetRunner::SimpleTargetRunner;
};


// == BazelDebugRunTool

class BazelDebugRunTool final : public Debugger::DebuggerRunTool {
public:
  explicit BazelDebugRunTool(ProjectExplorer::RunControl* runControl);
  ~BazelDebugRunTool() override;

  void start() override;
  void stop() override;

private:
  BazelTargetRunner _worker;
};


BazelDebugRunTool::BazelDebugRunTool(ProjectExplorer::RunControl* runControl)
  : Debugger::DebuggerRunTool(runControl)
  , _worker{runControl, /* debug = */ true}
{
  setId("BazelProjectDebugger");
  addStartDependency(&_worker);
}

BazelDebugRunTool::~BazelDebugRunTool() {
  stop();
}

void BazelDebugRunTool::start() {
  qCInfo(BazelPluginLog) << "BazelDebugRunner::start()";

  setStartMode(Debugger::AttachToRemoteServer);
  // setRunControlName("wut?");
  setUseContinueInsteadOfRun(true);
  // Otherwise debugger script will complain about `bazel`, but this is not the debuggee here.
  setSkipExecutableValidation(true);

  if (cppEngineType() == Debugger::LldbEngineType) {
    // This is to trick the lldbbridge.py into doing the right thing which is to call
    // SBTarget.ConnectRemote()
    // See: https://lldb.llvm.org/python_api/lldb.SBTarget.html#lldb.SBTarget.ConnectRemote
    setLldbPlatform("remote-ios");

    setRemoteChannel(
      // WARNING: The 3 overloads of `setRemoteChannel` are NOT similar!
      // They handle seemingly equivalent data differently!
      QString{"connect://localhost:"} + QString::number(BazelTargetRunner::debugPortNumber)
    );
  } else {
    setUseExtendedRemote(true);  // GDB-specific.

    // TODO: Support GDB.
    // setRemoteChannel("...");
  }

  DebuggerRunTool::start();
}

void BazelDebugRunTool::stop() {

}


// == BazelDebugWorkerFactory

BazelDebugWorkerFactory::BazelDebugWorkerFactory()
  : ProjectExplorer::RunWorkerFactory()
{
  setProduct<BazelDebugRunTool>();
  addSupportedRunMode(ProjectExplorer::Constants::DEBUG_RUN_MODE);
  // Unfortunately, we can't just stick to the ProjectExplorer::Constants::DESKTOP_DEVICE_TYPE.
  // That's because the IDE's Debugger::DebuggerRunWorkerFactory registers itself with an empty list
  // of supported run configurations, and so it takes precedence over any
  // more specific debug worker on the DESKTOP_DEVICE_TYPE just because it was instantiated earlier.
  addSupportedDeviceType(BazelTargetDeviceFactory::DEV_TYPE_ID);
  addSupportedRunConfig(BazelRunConfiguration::ID);
}

}  // namespace BazelProjectManager::Internal
