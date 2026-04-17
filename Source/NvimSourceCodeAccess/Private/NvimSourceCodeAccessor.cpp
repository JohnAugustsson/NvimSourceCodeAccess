#include "NvimSourceCodeAccessor.h"

#include "HAL/PlatformProcess.h"
#include "Math/UnrealMathUtility.h"
#include "Misc/Paths.h"

#include <sys/stat.h>

#define LOCTEXT_NAMESPACE "NvimSourceCodeAccessor"

namespace {
static const TCHAR *NvimServerPath = TEXT("/tmp/nvim-ue");

bool SocketExists(const FString &Path) {
  struct stat Info;
  return stat(TCHAR_TO_UTF8(*Path), &Info) == 0 && S_ISSOCK(Info.st_mode);
}

bool LaunchDetached(const FString &Command, const FString &Args) {
  uint32 ProcessId = 0;
  FProcHandle Proc = FPlatformProcess::CreateProc(
      *Command, *Args, true, false, false, &ProcessId, 0, nullptr, nullptr);

  return Proc.IsValid();
}

FString MakeJumpArg(int32 LineNumber, int32 ColumnNumber) {
  if (LineNumber > 0) {
    return FString::Printf(TEXT("+call cursor(%d,%d) "), LineNumber,
                           FMath::Max(ColumnNumber, 1));
  }
  return FString();
}
} // namespace

FNvimSourceCodeAccessor::FNvimSourceCodeAccessor() { RefreshAvailability(); }

bool FNvimSourceCodeAccessor::CanAccessSourceCode() const { return true; }

FName FNvimSourceCodeAccessor::GetFName() const {
  static const FName AccessorName(TEXT("Nvim"));
  return AccessorName;
}

FText FNvimSourceCodeAccessor::GetNameText() const {
  return LOCTEXT("NvimDisplayName", "Neovim");
}

FText FNvimSourceCodeAccessor::GetDescriptionText() const {
  return LOCTEXT("NvimDescription", "Open source files in Neovim");
}

bool FNvimSourceCodeAccessor::OpenSolution() {
  return LaunchNvim(FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()), 0,
                    0);
}

bool FNvimSourceCodeAccessor::OpenSolutionAtPath(
    const FString &InSolutionPath) {
  return LaunchNvim(InSolutionPath, 0, 0);
}

bool FNvimSourceCodeAccessor::DoesSolutionExist() const { return true; }

bool FNvimSourceCodeAccessor::OpenFileAtLine(const FString &FullPath,
                                             int32 LineNumber,
                                             int32 ColumnNumber) {
  return LaunchNvim(FullPath, LineNumber, ColumnNumber);
}

bool FNvimSourceCodeAccessor::OpenSourceFiles(
    const TArray<FString> &AbsoluteSourcePaths) {
  bool bAnySucceeded = false;

  for (const FString &Path : AbsoluteSourcePaths) {
    bAnySucceeded |= LaunchNvim(Path, 0, 0);
  }

  return bAnySucceeded;
}

bool FNvimSourceCodeAccessor::AddSourceFiles(
    const TArray<FString> &AbsoluteSourcePaths,
    const TArray<FString> &AvailableModules) {
  return OpenSourceFiles(AbsoluteSourcePaths);
}

bool FNvimSourceCodeAccessor::SaveAllOpenDocuments() const { return true; }

void FNvimSourceCodeAccessor::Tick(const float DeltaTime) {}

void FNvimSourceCodeAccessor::RefreshAvailability() {}

bool FNvimSourceCodeAccessor::LaunchNvim(const FString &FilePath,
                                         int32 LineNumber,
                                         int32 ColumnNumber) const {
  const FString NormalizedPath = FPaths::ConvertRelativePathToFull(FilePath);
  const FString JumpArg = MakeJumpArg(LineNumber, ColumnNumber);

  if (SocketExists(NvimServerPath)) {
    const FString Args =
        FString::Printf(TEXT("nvr --servername %s --remote-silent %s\"%s\""),
                        NvimServerPath, *JumpArg, *NormalizedPath);

    if (LaunchDetached(TEXT("/usr/bin/env"), Args)) {
      return true;
    }
  }

  const TCHAR *TerminalCommands[] = {TEXT("kitty"),          TEXT("foot"),
                                     TEXT("wezterm"),        TEXT("alacritty"),
                                     TEXT("gnome-terminal"), TEXT("konsole"),
                                     TEXT("xterm")};

  for (const TCHAR *Terminal : TerminalCommands) {
    FString Args;

    if (FCString::Strcmp(Terminal, TEXT("wezterm")) == 0) {
      Args = FString::Printf(TEXT("start -- nvim --listen %s %s\"%s\""),
                             NvimServerPath, *JumpArg, *NormalizedPath);
    } else if (FCString::Strcmp(Terminal, TEXT("alacritty")) == 0 ||
               FCString::Strcmp(Terminal, TEXT("konsole")) == 0 ||
               FCString::Strcmp(Terminal, TEXT("xterm")) == 0) {
      Args = FString::Printf(TEXT("-e nvim --listen %s %s\"%s\""),
                             NvimServerPath, *JumpArg, *NormalizedPath);
    } else if (FCString::Strcmp(Terminal, TEXT("gnome-terminal")) == 0) {
      Args = FString::Printf(TEXT("-- nvim --listen %s %s\"%s\""),
                             NvimServerPath, *JumpArg, *NormalizedPath);
    } else {
      Args = FString::Printf(TEXT("nvim --listen %s %s\"%s\""), NvimServerPath,
                             *JumpArg, *NormalizedPath);
    }

    if (LaunchDetached(TEXT("/usr/bin/env"),
                       FString::Printf(TEXT("%s %s"), Terminal, *Args))) {
      return true;
    }
  }

  return LaunchDetached(TEXT("/usr/bin/env"),
                        FString::Printf(TEXT("nvim --listen %s %s\"%s\""),
                                        NvimServerPath, *JumpArg,
                                        *NormalizedPath));
}

#undef LOCTEXT_NAMESPACE
