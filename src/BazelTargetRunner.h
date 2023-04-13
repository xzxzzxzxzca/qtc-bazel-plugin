#pragma once

// std
#include <memory>

// Qt
#include <QTextCodec>

// IDE
#include <projectexplorer/runcontrol.h>
#include <utils/processinterface.h>
#include <utils/qtcprocess.h>


namespace BazelProjectManager::Internal {

/// This works by creating a Bazel process and telling it via the CLI which target to run.
/// It also supports debugging by using the `--run-under` CLI arg pointing to a debug server.
class BazelTargetRunner : public ProjectExplorer::RunWorker {
public:
  /// Debug server shall be started to listen on tihs port when the target is run in debug mode.
  static constexpr auto debugPortNumber = 3333;

  BazelTargetRunner(ProjectExplorer::RunControl* runControl, bool debug = false);

protected:
  // RunWorker interface
  void start() override;
  void stop() override;

private:
  Utils::CommandLine commandLine() const;

  void onProcStarted();
  void onProcDone();
  void reportDone();
  void handleStandardOutput();
  void handleStandardError();

  bool _debug = false;
  QTextCodec* _outputCodec = nullptr;
  QTextCodec::ConverterState _outputCodecState;
  QTextCodec::ConverterState _errorCodecState;

  Utils::QtcProcess _bazelProcess;
  Utils::ProcessResultData _procResultData;
};

}  // namespace BazelProjectManager::Internal
