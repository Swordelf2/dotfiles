# WebUI launcher

`webui` opens an existing HTTP/HTTPS service in a GTK4 + WebKitGTK window.
It does not start the service. Install the Arch dependencies first:

```sh
sudo pacman -S --needed python-gobject gtk4 webkitgtk-6.0
webui http://localhost:8188
webui --name comfyui --title ComfyUI http://localhost:8188
webui --ephemeral --width 1000 --height 700 http://localhost:3000
```

Each invocation remains in the foreground and owns its windows. It does not
forward requests to other instances. Launch directly from kitty for terminal
swallowing; a compositor keybinding has no launching terminal to swallow.
Close with your Hyprland close binding. There are no browser menu shortcuts,
including Ctrl+W, and page right-click events remain available. WebKit's own
context menu is hidden. Web editing shortcuts still follow engine behavior.
Page popups open additional windows in the same process, and fullscreen
requests change the native window's fullscreen state.

The Wayland app ID is `local.webui.NAME`, with hyphens replaced by underscores.
Without `--name`, NAME is a stable hash of the URL's scheme, hostname and port.
Inspect the actual ID and PID with `hyprctl clients`. Use the same hostname
spelling consistently: localhost and 127.0.0.1 produce different profiles.

Cookies and site data persist under `$XDG_DATA_HOME/webui/NAME` (default
`~/.local/share/webui/NAME`); caches use `$XDG_CACHE_HOME/webui/NAME` (default
`~/.cache/webui/NAME`). `--ephemeral` avoids persistent browsing data. Use
different names for independent profiles. Named profiles are not a security
boundary; the page remains subject to normal web origin rules.

The launcher has no native API bridge. Camera/microphone and other permission
requests use WebKit's defaults; no automatic grants are installed. There is
no download manager or external-browser link routing. HTTPS certificate errors
are not bypassed. WebKit compatibility, GPU performance, and swallowing should
be checked with the actual service on your machine.

For a manual smoke test, launch twice from separate kitty windows and verify
distinct PIDs and swallowing. In your WebUI, test Ctrl+W, its custom right-click
menu, file selection, clipboard, canvas/WebGL, popups and fullscreen. Stop the
service, reload through the page if available, and check the retry screen.
