# HORDAK RETROLAB installer and updater

This folder holds the Windows installer and the automatic updater.

- `HordakRetroLab.iss`: the Inno Setup 6 script. The Windows job in `.github/workflows/build.yml` builds it on every push that changes code, and tests a silent install and uninstall on the runner.
- `HordakUpdate.ps1`: the updater. It is installed next to the Standalone app and runs with Windows PowerShell 5.1, which every Windows 10 and 11 PC has.

## Install

Download the installer from the Windows job's artifacts: open the Actions tab, choose the latest successful run, and download `HORDAK-RETROLAB-windows-setup` at the bottom of the run page. Unzip it and run `HORDAK-RETROLAB-<version>-setup.exe`.

The installer asks for administrator rights, because the plugin goes into the system VST3 folder. Windows may warn about an unknown publisher, because the installer is not signed yet.

The installer puts:

- the VST3 plugin in `C:\Program Files\Common Files\VST3\HORDAK RETROLAB.vst3` (always);
- the Standalone app in `C:\Program Files\HORDAK RETROLAB`, with a Start menu entry (on the "Plugin and Standalone app" choice);
- the licence text, `LICENSE.txt` (AGPL-3.0), in `C:\Program Files\HORDAK RETROLAB` (always);
- the updater, with two Start menu entries: "Verificar atualizacoes do HORDAK RETROLAB" and "Configurar token de atualizacao";
- two scheduled tasks: "HORDAK RETROLAB update (logon)" and "HORDAK RETROLAB update (every 6 hours)".

The installer never closes a program. If your DAW has the plugin open, the installer reports that the files are in use: close the DAW and run it again.

## Automatic updates

The updater reads the newest successful run of the Windows job on `main`. If that run is newer than the installed build, it downloads that run's installer and installs it silently. Nothing asks first. A build's version looks like `0.2.0.123`, where `123` is the run number of the Windows job.

Set-up, once per Windows user:

1. Create a fine-grained token at GitHub > Settings > Developer settings > Fine-grained tokens:
   - Resource owner: `markybu`.
   - Repository access: only `markybu/hordak-retrolab`.
   - Repository permissions: **Actions**, set to Read-only. GitHub adds Metadata (read-only) by itself.
   - Set an expiry date. When the token expires, the updater stops and writes the refusal to its log; create a new token and save it again.
2. Start menu > "Configurar token de atualizacao". Paste the token. The window does not show it. The updater checks the token with GitHub and then stores it encrypted with Windows DPAPI, for this Windows user only, at `%LOCALAPPDATA%\HORDAK RETROLAB\github-token.dat`.

The updater checks at logon (one minute after) and every 6 hours. If the plugin or the Standalone app is open, it skips the update and tries again at the next check. "Verificar atualizacoes do HORDAK RETROLAB" runs a check now, in a window that waits for Enter.

The token is read-only and covers one repository. Do not put it in the repository, in a zip, in a message or in a screenshot.

## Log

`%LOCALAPPDATA%\HORDAK RETROLAB\updates.log` has one line for each check: nothing to do, skipped because a program is open, installed, or the error.

## Uninstall

Use Settings > Apps > HORDAK RETROLAB > Uninstall, or the "Uninstall HORDAK RETROLAB" Start menu entry. The uninstall removes the plugin, the Standalone app, the Start menu entries, the two scheduled tasks, the saved token and the updater's log. Any other file in `%LOCALAPPDATA%\HORDAK RETROLAB` is kept.

## Not done yet

- Signing: the installer is not signed, so Windows warns about the publisher.
- A public download: the repository is public now, but the builds are Actions artifacts, and downloading them needs a GitHub login with access. Public builds need a release channel, which the owner has not chosen yet. The licence is AGPL-3.0 (see `LICENSE`).
