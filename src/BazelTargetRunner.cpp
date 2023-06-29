#include "BazelTargetRunner.h"

// IDE
#include <projectexplorer/project.h>
#include <projectexplorer/projectexplorer.h>
#include <projectexplorer/projectexplorersettings.h>
#include <projectexplorer/runconfigurationaspects.h>
#include <projectexplorer/target.h>

// Own
#include "BazelBuildConfiguration.h"


namespace {
// FIXME: Obtain path from the Kit (derive from debugger path maybe?)
const char LLDB_SERVER_PATH[] =
    "/Applications/Xcode.app/Contents/SharedFrameworks/LLDB.framework/Resources/debugserver";
}

namespace BazelProjectManager::Internal {

// == BazelTargetRunner

BazelTargetRunner::BazelTargetRunner(ProjectExplorer::RunControl* runCtl, bool debug)
  : ProjectExplorer::RunWorker(runCtl)
  , _debug(debug)
  , _outputCodec(QTextCodec::codecForLocale())
{
  using ProjectExplorer::ProjectExplorerPlugin;
  using Utils::QtcProcess;

  QTC_CHECK(runControl());
  auto* const project = runControl()->project();
  QTC_CHECK(project);

  // Bazel must be run from within the project workspace directory.
  _bazelProcess.setWorkingDirectory(project->rootProjectDirectory());
  _bazelProcess.setProcessChannelMode(
    ProjectExplorerPlugin::appOutputSettings().mergeChannels
    ? QProcess::MergedChannels : QProcess::SeparateChannels
  );
  _bazelProcess.setTerminalMode(
    [this]() {
      const auto* const terminalAspect = runControl()->aspect<ProjectExplorer::TerminalAspect>();
      if (!terminalAspect) {
        return Utils::TerminalMode::Off;
      }
      return terminalAspect->useTerminal ? Utils::TerminalMode::On : Utils::TerminalMode::Off;
    }()
  );

  connect(&_bazelProcess, &QtcProcess::started, this, &BazelTargetRunner::onProcStarted);
  connect(&_bazelProcess, &QtcProcess::done, this, &BazelTargetRunner::onProcDone);
  connect(
    &_bazelProcess, &QtcProcess::readyReadStandardError,
    this, &BazelTargetRunner::handleStandardError
  );
  connect(
    &_bazelProcess, &QtcProcess::readyReadStandardOutput,
    this, &BazelTargetRunner::handleStandardOutput
  );

}

void BazelTargetRunner::start() {
  _bazelProcess.setCommand(commandLine());
  _bazelProcess.start();
}

void BazelTargetRunner::stop() {
  if (_bazelProcess.isRunning()) {
    _bazelProcess.stop();
  }
}

Utils::CommandLine BazelTargetRunner::commandLine() const {
  auto* const project = runControl()->project();
  QTC_CHECK(project);
  auto* const activeTarget = runControl()->project()->activeTarget();
  QTC_CHECK(activeTarget);
  auto* const activeRunConfig = activeTarget->activeRunConfiguration();
  QTC_CHECK(activeRunConfig);

  // We delegate launching the target to Bazel. This is required because it needs to set up
  // "run-files" and stuff.
  //
  // To test manually:
  // bazel run '//main:hello-world' -c dbg --run_under "/Applications/Xcode.app/Contents/SharedFrameworks/LLDB.framework/Resources/debugserver localhost:3333"
  //
  // Then from another terminal stard `lldb` and in its shell do:
  // process connect connect://localhost:3333
  // breakpoint set -f main/hello-world.cc -l 12
  // c
  Utils::CommandLine bazelLaunchCmdLine{"bazel", "run", Utils::CommandLine::Raw};

  const auto* const buildConf =
      static_cast<BazelBuildConfiguration*>(activeTarget->activeBuildConfiguration());
  if (buildConf) {
    bazelLaunchCmdLine.addArgs({
      "--compilation_mode",
      compileModeToCLIArg(buildConf->compileMode()).toString()
    });
  }

  if (_debug) {
    bazelLaunchCmdLine.addArgs({
      // Bypass sandboxing so that debuggers could locate debug symbols following paths written into
      // the binaries by the linker.
      // NOTE: This is actually only needed for the build step.
      // FIXME: So is this needed here or not?
      "--spawn_strategy=local",

      // Launch debug server. Once it's running, BazelDebugWorkerFactory will be responsible for
      // connecting the IDE to it.
      "--run_under",
      QString{LLDB_SERVER_PATH} + " localhost:" + QString::number(debugPortNumber)
    });
  }

  // TODO: Support passing extra arguments to Bazel itself.

  // Build key is the Bazel executable target id.
  bazelLaunchCmdLine.addArgs({"--", activeRunConfig->buildKey()});

  // Passed user-specified arguments to the target.
  //
  // This CommandLine is a proxy for `runControl()->runnable()->command`. That Runnable gets fetched
  // by RunControl::copyDataFromRunConfiguration() which gets it from RunConfiguration::runnable().
  // In our case that Runnable contains just the arguments, whereas the target itself is obtained
  // from the run configuration build key.
  bazelLaunchCmdLine.addArgs(
    runControl()->commandLine().arguments(),
    Utils::CommandLine::Raw
  );

  return bazelLaunchCmdLine;
}

void BazelTargetRunner::onProcStarted() {
  Utils::ProcessHandle procHandle{_bazelProcess.processId()};
  runControl()->setApplicationProcessHandle(procHandle);
  procHandle.activate();

  reportStarted();
}

void BazelTargetRunner::onProcDone() {
  _procResultData = _bazelProcess.resultData();
  reportDone();
}

void BazelTargetRunner::reportDone() {
  appendMessage("Bazel process done.", Utils::NormalMessageFormat);  // TODO: extend message.
  reportStopped();
}

void BazelTargetRunner::handleStandardOutput() {
  const QByteArray data = _bazelProcess.readAllRawStandardOutput();
  const QString msg = _outputCodec->toUnicode(data.constData(), data.length(), &_outputCodecState);
  appendMessageChunk(msg, Utils::StdOutFormat);
}

void BazelTargetRunner::handleStandardError() {
  const QByteArray data = _bazelProcess.readAllRawStandardError();
  const QString msg = _outputCodec->toUnicode(data.constData(), data.length(), &_errorCodecState);
  appendMessageChunk(msg, Utils::StdErrFormat);
}

}  // namespace BazelProjectManager::Internal
