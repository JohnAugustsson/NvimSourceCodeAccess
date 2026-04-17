#include "Features/IModularFeatures.h"
#include "Modules/ModuleManager.h"
#include "NvimSourceCodeAccessor.h"

class FNvimSourceCodeAccessModule final : public IModuleInterface {
public:
  virtual void StartupModule() override {
    Accessor = MakeShared<FNvimSourceCodeAccessor>();
    IModularFeatures::Get().RegisterModularFeature(TEXT("SourceCodeAccessor"),
                                                   Accessor.Get());
  }

  virtual void ShutdownModule() override {
    if (Accessor.IsValid()) {
      IModularFeatures::Get().UnregisterModularFeature(
          TEXT("SourceCodeAccessor"), Accessor.Get());
      Accessor.Reset();
    }
  }

private:
  TSharedPtr<FNvimSourceCodeAccessor> Accessor;
};

IMPLEMENT_MODULE(FNvimSourceCodeAccessModule, NvimSourceCodeAccess)
