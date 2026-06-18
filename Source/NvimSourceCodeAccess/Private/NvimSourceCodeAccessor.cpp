#include "NvimSourceCodeAccessor.h"

#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "Math/UnrealMathUtility.h"
#include "Misc/Paths.h"

#define LOCTEXT_NAMESPACE "NvimSourceCodeAccessor"

namespace {
DEFINE_LOG_CATEGORY_STATIC(LogNvimSourceCodeAccessor, Log, All);

#if PLATFORM_WINDOWS
static const TCHAR *NvimServerName = TEXT("\\\\.\\pipe\\nvim-ue");
static const TCHAR *PathListSeparator = TEXT(";");
#elif PLATFORM_LINUX
static const TCHAR *NvimServerName = TEXT("/tmp/nvim-ue");
static const TCHAR *PathListSeparator = TEXT(":");
#else
static const TCHAR *NvimServerName = TEXT("nvim-ue");
static const TCHAR *PathListSeparator = TEXT(":");
#endif

FString QuoteArg(const FString &Arg) {
  FString Escaped = Arg;
  Escaped.ReplaceInline(TEXT("\""), TEXT("\\\""));
  return FString::Printf(TEXT("\"%s\""), *Escaped);
}

FString JoinArgs(const TArray<FString> &Args) {
  FString ArgsString;

  for (const FString &Arg : Args) {
    if (!ArgsString.IsEmpty()) {
      ArgsString.AppendChar(TEXT(' '));
    }

    ArgsString.Append(QuoteArg(Arg));
  }

  return ArgsString;
}

bool ContainsPathSeparator(const FString &Path) {
  return Path.Contains(TEXT("/")) || Path.Contains(TEXT("\\"));
}

FString GetConfiguredExecutable(const TCHAR *EnvironmentVariable,
                                const TCHAR *DefaultExecutableName) {
  FString Executable =
      FPlatformMisc::GetEnvironmentVariable(EnvironmentVariable)
          .TrimStartAndEnd()
          .TrimQuotes();

  if (Executable.IsEmpty()) {
    Executable = DefaultExecutableName;
  }

  if (ContainsPathSeparator(Executable)) {
    if (FPaths::FileExists(Executable)) {
      return Executable;
    }

    const FString FullPath = FPaths::ConvertRelativePathToFull(Executable);
    return FPaths::FileExists(FullPath) ? FullPath : FString();
  }

  const FString PathValue = FPlatformMisc::GetEnvironmentVariable(TEXT("PATH"));
  TArray<FString> PathEntries;
  PathValue.ParseIntoArray(PathEntries, PathListSeparator, true);

  for (const FString &RawPathEntry : PathEntries) {
    const FString PathEntry =
        RawPathEntry.TrimStartAndEnd().TrimQuotes();
    const FString Candidate = FPaths::Combine(PathEntry, Executable);

    if (FPaths::FileExists(Candidate)) {
      return Candidate;
    }
  }

  return FString();
}

bool LaunchDetached(const FString &Command, const FString &Args,
                    bool bLaunchHidden = false) {
  uint32 ProcessId = 0;
  FProcHandle Proc = FPlatformProcess::CreateProc(
      *Command, *Args, true, bLaunchHidden, false, &ProcessId, 0, nullptr,
      nullptr);

  if (Proc.IsValid()) {
    FPlatformProcess::CloseProc(Proc);
    return true;
  }

  return false;
}

FString MakeJumpArg(int32 LineNumber, int32 ColumnNumber) {
  if (LineNumber > 0) {
    return FString::Printf(TEXT("+call cursor(%d,%d)"), LineNumber,
                           FMath::Max(ColumnNumber, 1));
  }
  return FString();
}

TArray<FString> MakeNvimArgs(const FString &FilePath, int32 LineNumber,
                             int32 ColumnNumber, bool bListen) {
  TArray<FString> Args;

  if (bListen) {
    Args.Add(TEXT("--listen"));
    Args.Add(NvimServerName);
  }

  const FString JumpArg = MakeJumpArg(LineNumber, ColumnNumber);
  if (!JumpArg.IsEmpty()) {
    Args.Add(JumpArg);
  }

  Args.Add(FilePath);
  return Args;
}

#if PLATFORM_WINDOWS
FString GetWindowsCommandProcessor() {
  const FString ComSpec =
      FPlatformMisc::GetEnvironmentVariable(TEXT("ComSpec"))
          .TrimStartAndEnd()
          .TrimQuotes();
  return ComSpec.IsEmpty() ? FString(TEXT("cmd.exe")) : ComSpec;
}

bool LaunchWindowsNvim(const FString &NvimExecutable,
                       const TArray<FString> &NvimArgs) {
  FString Args = TEXT("/C start \"\" ");
  Args.Append(QuoteArg(NvimExecutable));

  const FString NvimArgsString = JoinArgs(NvimArgs);
  if (!NvimArgsString.IsEmpty()) {
    Args.AppendChar(TEXT(' '));
    Args.Append(NvimArgsString);
  }

  return LaunchDetached(GetWindowsCommandProcessor(), Args, true);
}
#endif

#if PLATFORM_LINUX
bool LaunchLinuxNvim(const FString &NvimExecutable,
                     const TArray<FString> &NvimArgs) {
  const TCHAR *TerminalCommands[] = {TEXT("kitty"),          TEXT("foot"),
                                     TEXT("wezterm"),        TEXT("alacritty"),
                                     TEXT("gnome-terminal"), TEXT("konsole"),
                                     TEXT("xterm")};

  for (const TCHAR *Terminal : TerminalCommands) {
    TArray<FString> Args;

    if (FCString::Strcmp(Terminal, TEXT("wezterm")) == 0) {
      Args.Add(TEXT("start"));
      Args.Add(TEXT("--"));
    } else if (FCString::Strcmp(Terminal, TEXT("alacritty")) == 0 ||
               FCString::Strcmp(Terminal, TEXT("konsole")) == 0 ||
               FCString::Strcmp(Terminal, TEXT("xterm")) == 0) {
      Args.Add(TEXT("-e"));
    } else if (FCString::Strcmp(Terminal, TEXT("gnome-terminal")) == 0) {
      Args.Add(TEXT("--"));
    }

    Args.Add(NvimExecutable);
    Args.Append(NvimArgs);

    if (LaunchDetached(Terminal, JoinArgs(Args))) {
      return true;
    }
  }

  return LaunchDetached(NvimExecutable, JoinArgs(NvimArgs));
}
#endif
} // namespace

FNvimSourceCodeAccessor::FNvimSourceCodeAccessor() { RefreshAvailability(); }

bool FNvimSourceCodeAccessor::CanAccessSourceCode() const { return bHasNvim; }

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

void FNvimSourceCodeAccessor::RefreshAvailability() {
#if PLATFORM_WINDOWS
  NvimExecutablePath =
      GetConfiguredExecutable(TEXT("NVIM_SOURCE_CODE_ACCESS_NVIM"),
                              TEXT("nvim.exe"));
  NvrExecutablePath =
      GetConfiguredExecutable(TEXT("NVIM_SOURCE_CODE_ACCESS_NVR"),
                              TEXT("nvr.exe"));
#else
  NvimExecutablePath =
      GetConfiguredExecutable(TEXT("NVIM_SOURCE_CODE_ACCESS_NVIM"),
                              TEXT("nvim"));
  NvrExecutablePath =
      GetConfiguredExecutable(TEXT("NVIM_SOURCE_CODE_ACCESS_NVR"), TEXT("nvr"));
#endif

  bHasNvim = !NvimExecutablePath.IsEmpty();
}

bool FNvimSourceCodeAccessor::LaunchNvim(const FString &FilePath,
                                         int32 LineNumber,
                                         int32 ColumnNumber) const {
  if (!CanAccessSourceCode()) {
    UE_LOG(LogNvimSourceCodeAccessor, Warning,
           TEXT("Neovim executable was not found."));
    return false;
  }

  if (TryOpenWithNvr(FilePath, LineNumber, ColumnNumber)) {
    return true;
  }

  return LaunchNewNvim(FilePath, LineNumber, ColumnNumber);
}

bool FNvimSourceCodeAccessor::TryOpenWithNvr(const FString &FilePath,
                                             int32 LineNumber,
                                             int32 ColumnNumber) const {
  if (NvrExecutablePath.IsEmpty()) {
    return false;
  }

  const FString NormalizedPath = FPaths::ConvertRelativePathToFull(FilePath);
  TArray<FString> Args;
  Args.Add(TEXT("--servername"));
  Args.Add(NvimServerName);
  Args.Add(TEXT("--remote-silent"));

  const FString JumpArg = MakeJumpArg(LineNumber, ColumnNumber);
  if (!JumpArg.IsEmpty()) {
    Args.Add(JumpArg);
  }

  Args.Add(NormalizedPath);

  int32 ReturnCode = -1;
  const bool bInvoked = FPlatformProcess::ExecProcess(
      *NvrExecutablePath, *JoinArgs(Args), &ReturnCode, nullptr, nullptr);

  return bInvoked && ReturnCode == 0;
}

bool FNvimSourceCodeAccessor::LaunchNewNvim(const FString &FilePath,
                                            int32 LineNumber,
                                            int32 ColumnNumber) const {
  const FString NormalizedPath = FPaths::ConvertRelativePathToFull(FilePath);
  const TArray<FString> Args =
      MakeNvimArgs(NormalizedPath, LineNumber, ColumnNumber,
                   !NvrExecutablePath.IsEmpty());

#if PLATFORM_WINDOWS
  return LaunchWindowsNvim(NvimExecutablePath, Args);
#elif PLATFORM_LINUX
  return LaunchLinuxNvim(NvimExecutablePath, Args);
#else
  return false;
#endif
}

#undef LOCTEXT_NAMESPACE
