# NvimSourceCodeAccess

A lightweight Unreal Engine source code accessor plugin that lets the Unreal Editor open C++ files in Neovim on Linux.

It is intended as a simple replacement for the built-in editor integrations when you want Unreal's **"Open C++ Class"** and related actions to target Neovim instead of CLion, VS Code, Rider, etc.

## What it does

Adds Nvim as an alterative under source code editors in unreal.

When Unreal asks to open a source file, the plugin does this:

1. Checks for a running Neovim server at:

   `/tmp/nvim-ue`

2. If that server exists, it uses `nvr` to open the requested file in the existing Neovim session.

3. If no server exists, it launches a new terminal and starts:

   `nvim --listen /tmp/nvim-ue <file>`

This gives you:

- reuse of an already-running Neovim session
- automatic startup of Neovim if none is already running
- support for Unreal Editor actions like opening a C++ class from inside the editor

## Platform

Currently intended for:

- Linux
- Unreal Engine 5.7

## Dependencies

### Required

- `nvim` available on `PATH`

### Recommended

- `nvr` available on `PATH`

`nvr` is what allows the plugin to reuse an already-running Neovim session. Without it, the plugin can still launch a fresh Neovim instance, but it will not reopen files inside the existing session.

### Terminal fallback

The plugin will try these terminals, in this order, when it needs to start a fresh Neovim instance:

- `kitty`
- `foot`
- `wezterm`
- `alacritty`
- `gnome-terminal`
- `konsole`
- `xterm`

At least one of those should exist on the system.

## How it works

The plugin registers a custom Unreal **Source Code Accessor** named:

- `Nvim`

Inside Unreal Editor, you can select it as your source code editor in:

**Edit -> Editor Preferences -> Source Code -> Source Code Editor**

Once selected, Unreal will use this plugin when opening source files from the editor UI.

## Server behavior

The plugin uses a fixed Neovim server socket path:

`/tmp/nvim-ue`

That means:

- the first file opened from Unreal starts Neovim with `--listen /tmp/nvim-ue`
- later file opens reuse that session through `nvr --servername /tmp/nvim-ue`

If you close that Neovim instance, the next file opened from Unreal will start a new one.

## Notes

- This plugin is not project-path specific.
- It does not hardcode a username, home directory, Unreal project path, or engine path.
- The only hardcoded runtime value is the Neovim server path: `/tmp/nvim-ue`.
- It is currently Linux-specific.

## Limitations

- Reuse of an existing Neovim session depends on `nvr`.
- The plugin assumes `nvim` and terminal executables are discoverable through `PATH`.
- The terminal fallback order is static.
- The Neovim server path is currently hardcoded instead of configurable.

## Installation layout

Typical project plugin layout:

```text
Plugins/NvimSourceCodeAccess/
├── NvimSourceCodeAccess.uplugin
└── Source/
    └── NvimSourceCodeAccess/
        ├── NvimSourceCodeAccess.Build.cs
        ├── Public/
        │   └── NvimSourceCodeAccessor.h
        └── Private/
            ├── NvimSourceCodeAccessor.cpp
            └── NvimSourceCodeAccessModule.cpp
