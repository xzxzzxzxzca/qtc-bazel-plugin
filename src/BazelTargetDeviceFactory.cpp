#include "BazelTargetDeviceFactory.h"

// IDE
#include <projectexplorer/devicesupport/idevice.h>
#include <projectexplorer/devicesupport/devicemanager.h>
#include <projectexplorer/kitinformation.h>
#include <projectexplorer/kitmanager.h>

// Own
#include "plugin_constants.h"


namespace BazelProjectManager::Internal {

const Utils::Id BazelTargetDeviceFactory::DEV_TYPE_ID = "Bazel.Device.Type";
const QString BazelTargetDeviceFactory::DEV_NAME = "Bazel Builder/Runner";
const char KIT_DISPLAY_NAME[] = "Bazel Build Kit";

namespace {

void registerBazelKit(ProjectExplorer::IDevice::ConstPtr bazelDevice) {
  using namespace ProjectExplorer;

  const std::function<void(Kit*)> kitInitializer = [bazelDevice] (Kit* kit) {
    kit->setUnexpandedDisplayName(KIT_DISPLAY_NAME);  // TODO: Translate.
    kit->setAutoDetected(true);  // Makes it undeletable.

    // These are the only kit aspects that we care about.
    static const QSet<Utils::Id> relevantAspects {
      DeviceTypeKitAspect::id(),
      DeviceKitAspect::id(),
      BuildDeviceKitAspect::id(),
    };
    // Create a set of aspects we'd like to ignore.
    static const auto irrelevantAspects = [] () {
      QSet<Utils::Id> result;
      for (const auto* kit : KitManager::kitAspects()) {
        if (!relevantAspects.contains(kit->id())) {
          result << kit->id();
        }
      }
      return result;
    }();
    kit->setIrrelevantAspects(irrelevantAspects);

    DeviceTypeKitAspect::setDeviceTypeId(kit, BazelTargetDeviceFactory::DEV_TYPE_ID);
    BuildDeviceKitAspect::setDeviceId(kit, bazelDevice->id());
    DeviceKitAspect::setDeviceId(kit, bazelDevice->id());

    kit->makeSticky();  // Makes all aspect values read-only.
  };

  static const Utils::Id BAZEL_KIT_ID = "Bazel.Kit.Default";
  auto bazelKit = KitManager::kit(BAZEL_KIT_ID);
  if (bazelKit) {
    // Reset kit aspects to their defailts.
    kitInitializer(bazelKit);
    return;
  }

  KitManager::registerKit(kitInitializer, BAZEL_KIT_ID);
}

}  // namespace


// BazelRuntimeDevice

class BazelRuntimeDevice final : public ProjectExplorer::IDevice {
  public:
    BazelRuntimeDevice();

    // IDevice interface
    ProjectExplorer::IDeviceWidget* createWidget() override;
    bool usableAsBuildDevice() const override { return true; }
};

BazelRuntimeDevice::BazelRuntimeDevice() {
  setupId(IDevice::AutoDetected, Utils::Id::fromString(BazelTargetDeviceFactory::DEV_NAME));
  setType(BazelTargetDeviceFactory::DEV_TYPE_ID);
  setDefaultDisplayName("Bazel");  // Labeled as "Name" in the UI. FIXME: Translate.
  setDisplayType("Bazel Projects");          // Labeled as "Type" in the UI. FIXME: Translate.
  setMachineType(IDevice::Hardware);
  setOsType(Utils::OsType::OsTypeOtherUnix);  // FIXME: What will this affect?
  setDeviceState(DeviceReadyToUse);  // TODO: Should we first perform bazel executable discovery?
}

ProjectExplorer::IDeviceWidget* BazelRuntimeDevice::createWidget() {
  return nullptr;
}


// BazelTargetDeviceFactory

BazelTargetDeviceFactory::BazelTargetDeviceFactory()
  : ProjectExplorer::IDeviceFactory(DEV_TYPE_ID)
{
  setDisplayName(DEV_NAME);
  setIcon(QIcon(Constants::Icons::BAZEL_ICON));

  static const auto factory = [] {
    return ProjectExplorer::IDevice::Ptr(new BazelRuntimeDevice);
  };

  // There are 2 similar construction functors which could possible be set here.
  //
  // The factory set via `setCreator` is called from DeviceSettingsWidget and DeviceCheckBuildStep
  // and seems to involve opening a user-facing dialogue.
  // Without it being set the user is not allowed to manually create instances of such devices,
  // which is exactly what we need since our Bazel "pseudo-device" should have just one instance.
  //
  // This one seems to be invoked either by the DeviceManager, or from IDevice::clone().
  setConstructionFunction(factory);

  connect(
    ProjectExplorer::DeviceManager::instance(), &ProjectExplorer::DeviceManager::devicesLoaded,
    this, &BazelTargetDeviceFactory::registerBazelDevice
  );
}

void BazelTargetDeviceFactory::registerBazelDevice() {
  using namespace ProjectExplorer;

  DeviceManager* const devManager = DeviceManager::instance();
  IDevice::ConstPtr bazelDevice = devManager->defaultDevice(DEV_TYPE_ID);
  if (bazelDevice.isNull()) {
    bazelDevice = IDevice::ConstPtr(new BazelRuntimeDevice());
    devManager->addDevice(bazelDevice);
  }

  connect(
    ProjectExplorer::KitManager::instance(), &ProjectExplorer::KitManager::kitsLoaded,
    this, [bazelDevice] () { registerBazelKit(bazelDevice); }
  );
}

}  // namespace BazelProjectManager::Internal
