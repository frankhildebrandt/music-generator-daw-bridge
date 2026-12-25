#include "ara/bridge_document.h"
#include "version.h"
#include "vst3/bridge_plugin.h"

#include <public.sdk/source/main/pluginfactory.h>

DEF_CLASS_IID(ARA::IMainFactory)
DEF_CLASS_IID(ARA::IPlugInEntryPoint)
DEF_CLASS_IID(ARA::IPlugInEntryPoint2)

namespace bridge {
namespace {

/// Lets a DAW find the ARA side without creating the effect.
class MainFactory : public Steinberg::FObject, public ARA::IMainFactory {
public:
    static Steinberg::FUnknown* create(void*) { return static_cast<ARA::IMainFactory*>(new MainFactory); }

    const ARA::ARAFactory* PLUGIN_API getFactory() override { return araFactory(); }

    OBJ_METHODS(MainFactory, FObject)
    DEFINE_INTERFACES
        DEF_INTERFACE(ARA::IMainFactory)
    END_DEFINE_INTERFACES(FObject)
    REFCOUNT_METHODS(FObject)
};

const Steinberg::FUID kMainFactoryId(0x2C95E7A4, 0xB1684D03, 0x8E72F05B, 0x93D6A41C);

} // namespace
} // namespace bridge

BEGIN_FACTORY_DEF(BRIDGE_VENDOR_STRING, BRIDGE_URL_STRING, "")

DEF_CLASS2(INLINE_UID_FROM_FUID(bridge::BridgePlugin::kId), PClassInfo::kManyInstances, kVstAudioEffectClass,
           BRIDGE_NAME_STRING, 0, "Fx|Tools", BRIDGE_VERSION_STRING, kVstVersionString, bridge::BridgePlugin::create)

DEF_CLASS2(INLINE_UID_FROM_FUID(bridge::kMainFactoryId), PClassInfo::kManyInstances, kARAMainFactoryClass,
           BRIDGE_NAME_STRING, 0, "", BRIDGE_VERSION_STRING, kVstVersionString, bridge::MainFactory::create)

END_FACTORY
