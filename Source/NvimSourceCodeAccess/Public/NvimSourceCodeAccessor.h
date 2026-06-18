#pragma once

#include "CoreMinimal.h"
#include "ISourceCodeAccessor.h"

class FNvimSourceCodeAccessor final : public ISourceCodeAccessor {
public:
  FNvimSourceCodeAccessor();

  virtual bool CanAccessSourceCode() const override;
  virtual FName GetFName() const override;
  virtual FText GetNameText() const override;
  virtual FText GetDescriptionText() const override;
  virtual bool OpenSolution() override;
  virtual bool OpenSolutionAtPath(const FString &InSolutionPath) override;
  virtual bool DoesSolutionExist() const override;
  virtual bool OpenFileAtLine(const FString &FullPath, int32 LineNumber,
                              int32 ColumnNumber) override;
  virtual bool
  OpenSourceFiles(const TArray<FString> &AbsoluteSourcePaths) override;
  virtual bool AddSourceFiles(const TArray<FString> &AbsoluteSourcePaths,
                              const TArray<FString> &AvailableModules) override;
  virtual bool SaveAllOpenDocuments() const override;
  virtual void Tick(const float DeltaTime) override;
  virtual void RefreshAvailability() override;

private:
  bool LaunchNvim(const FString &FilePath, int32 LineNumber,
                  int32 ColumnNumber) const;
  bool TryOpenWithNvr(const FString &FilePath, int32 LineNumber,
                      int32 ColumnNumber) const;
  bool LaunchNewNvim(const FString &FilePath, int32 LineNumber,
                     int32 ColumnNumber) const;

  FString NvimExecutablePath;
  FString NvrExecutablePath;
  bool bHasNvim = false;
};
