<a href="#get-started"><picture><source media="(max-width: 600px)" srcset="assets/readme/hero-mobile.svg"><img src="assets/readme/hero.svg" alt="Claude Switcher. Every Claude account, open at once on Windows. Get started" width="100%"></picture></a>

<p align="center">
  <b>Work, personal, client: one window each, no more signing out.</b><br>
  Every profile keeps its own sign-in, settings and MCP servers.
</p>

<p align="center">
  <img src="assets/readme/card-tray.svg" alt="Launch from the tray: open or focus any account in two clicks" width="49%">
  <img src="assets/readme/card-keys.svg" alt="Hands on the keyboard: Ctrl+1 to Ctrl+9 open, Ctrl+N adds" width="49%">
  <img src="assets/readme/card-shortcuts.svg" alt="A shortcut per account, on the desktop or in the Start menu" width="49%">
  <img src="assets/readme/card-order.svg" alt="Told apart at a glance: a colour, a letter and the order you want" width="49%">
</p>

## Get started

You need Windows 11 x64, [Claude Desktop](https://claude.ai/download), [Visual Studio 2026](https://visualstudio.microsoft.com/) with **Desktop development with C++** and the **Windows App SDK C++** component, and [Inno Setup 6](https://jrsoftware.org/isdl.php). Then, in PowerShell, from this folder:

```powershell
powershell -ExecutionPolicy Bypass -File .\tools\Build-Installer.ps1
```

It builds the app, runs the tests and leaves the installer in `installer\Output`. The installer is unsigned, so SmartScreen warns once.

> [!IMPORTANT]
> Sign in to a new profile with the **code Claude emails you**. Sign-in links and Google sign-in always open in your Default Claude window.

## Good to know

- **How it works:** Starts the Claude Desktop you already have with a separate data folder per profile.
- **Your data:** Stays on your PC, in `%USERPROFILE%\ClaudeProfiles`. The app sends nothing.
- **Your current account:** The Default card. Never moved, never changed.
- **Deleting a profile:** Sends its folder to the Recycle Bin, and is refused while Claude is running in it.
- **Tray menu:** Turn on **Close to tray** in Settings, then right-click the icon.
- **From Windows search:** Type `Claude Switcher` to open any account from its actions, or right-click its taskbar button.
- **Which Claude is which:** Hover a Claude icon in the tray to see its profile name. Claude Switcher has to be running to set it.

<div align="center">
  <sub>Found a bug? <a href="https://github.com/ezbg/claude-switcher/issues">Open an issue</a>.</sub>
</div>
