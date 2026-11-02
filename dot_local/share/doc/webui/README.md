# WebUI launcher

`webui` opens an existing HTTP/HTTPS service in a Qt WebEngine window using
Chromium's rendering engine. It does not start the service. Arch dependencies:

```sh
sudo pacman -S --needed gcc pkgconf qt6-webengine qt6-wayland
webui http://localhost:8188
webui --name comfyui --title ComfyUI http://localhost:8188
webui --disable-gpu --name comfyui http://localhost:8188
webui --ephemeral --width 1000 --height 700 http://localhost:3000
```

The shell entry point compiles the small C++ application on first use, then
executes the cached binary. Source, Qt version, and compiler version changes
trigger a rebuild. Source lives in `~/.local/share/webui/qt/main.cpp`; binaries
live in `$XDG_CACHE_HOME/webui/qt/bin` (default `~/.cache/webui/qt/bin`).
No build output is stored in the chezmoi repository.

Each invocation owns its windows and stays in the foreground. There is no
single-instance forwarding. Launch directly from kitty to test swallowing;
a compositor keybinding has no launching terminal to swallow. Close through
Hyprland's normal close binding. No browser menu or close shortcuts are added.
Page keyboard and right-click events remain available; only the native context
menu is hidden. Normal web editing shortcuts follow Chromium's behavior.
Page popups open additional windows in the same process. Fullscreen requests
change the native window's fullscreen state. Failed connections show a retry
screen. Camera/microphone and other permission requests are denied; there is
no native API bridge, download manager, or external-browser link routing.
HTTPS certificate errors are not bypassed.

On Wayland, the launcher selects Qt's native Wayland backend unless
`QT_QPA_PLATFORM` is already set. To compare XWayland, launch with
`QT_QPA_PLATFORM=xcb webui URL`. GPU acceleration uses Qt WebEngine's defaults;
`--disable-gpu` adds Chromium's `--disable-gpu` flag. Other engine flags can be
passed through `QTWEBENGINE_CHROMIUM_FLAGS`. The launcher does not disable the
Chromium sandbox.

The Wayland app ID is `local.webui.NAME`, with hyphens replaced by underscores.
Without `--name`, NAME is a stable hash of the URL scheme, hostname and port.
Inspect actual app IDs and PIDs using `hyprctl clients`. Use the same hostname
spelling consistently: localhost and 127.0.0.1 produce different profiles.

Cookies and site data persist under `$XDG_DATA_HOME/webui/qt/NAME` (default
`~/.local/share/webui/qt/NAME`); caches use `$XDG_CACHE_HOME/webui/qt/NAME`.
These profiles are separate from the GTK version's WebKit profiles.
`--ephemeral` avoids persistent browsing data. If a profile is already in use,
a second invocation opens an ephemeral session and prints a notice. This avoids
sharing Chromium's disk profile between independent processes. Use another
`--name` for a separate persistent profile. Named profiles are not a security
boundary; normal web origin rules still apply.

The original GTK4 launcher is available as `webui-gtk` for comparison. It needs
`python-gobject`, `gtk4`, and `webkitgtk-6.0`; it accepts the same options except
`--disable-gpu` and keeps its original profile locations.

For a manual comparison, launch each engine from kitty and verify swallowing,
Ctrl+W, custom right-click menus, file selection, clipboard, canvas/WebGL,
popups, and fullscreen. Compare Qt with and without `--disable-gpu` using the
same page. Real application performance is not established by smoke tests.
