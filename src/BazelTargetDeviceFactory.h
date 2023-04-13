#pragma once

// Qt
#include <QObject>
#include <QString>

// IDE
#include <projectexplorer/devicesupport/idevicefactory.h>
#include <utils/id.h>


namespace BazelProjectManager::Internal {

/// The point of this device factory is to be able to register a fake "Bazel" device within the
/// DeviceManager (it wants a factory when internally cloning an IDevice instance).
/// That Bazel device is there in order to associate with it the Bazel-specific build/run/debug
/// handlers. As of QtC 10 there seems to be no other way to make sure that our custom debug worker
/// will be selected to handle the debug run, as the stock `DebuggerRunWorkerFactory` takes
/// presedence because it comes first in the internal list and doesn't limit itself to any
/// particular set of run configurations.
/// The registered "device" is then used to create a Kit for Bazel-based projects and is the only
/// device "supported" by our build configurations - i.e. working with a Bazel project requires
/// selecting the "Bazel Build Kit" which allows build steps invoking Bazel to perform actual build
/// and run actions.
class BazelTargetDeviceFactory final : public QObject, ProjectExplorer::IDeviceFactory {
public:
  static const Utils::Id DEV_TYPE_ID;
  static const QString DEV_NAME;

  BazelTargetDeviceFactory();

private:
  Q_OBJECT

  void registerBazelDevice();
};

}  // namespace BazelProjectManager::Internal
