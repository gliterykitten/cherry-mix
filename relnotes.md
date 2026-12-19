Cherry 1.1.0 lives in your tray and makes your clean voice the default mic for every app.

## Install

Download **Cherry-1.1.0-x86_64.AppImage** below, then:

```bash
chmod +x Cherry-1.1.0-x86_64.AppImage
```

```bash
./Cherry-1.1.0-x86_64.AppImage --install-menu-entry
```

Already have Cherry? Quit it, delete the old AppImage and run the two lines above. Your settings stay.

## What's new

- **Cherry Microphone is your default input.** Discord, OBS, browsers and games use your processed voice without picking a device. It's kept across reboots, and apps go back to your real mic while Cherry isn't running. You can turn it off under Audio → Audio Devices.
- **Tray icon** with Show Cherry, Hide Cherry, Start with System and Quit Cherry.
- **Closing hides.** The close button (or Super+Q on Hyprland) hides Cherry and your audio keeps running. Open Cherry again from the app menu, or click the tray icon, to get the window back. Quit from the tray or with Ctrl+Q.
- **Comes back on its own** if PipeWire or WirePlumber restarts.
- The virtual mic that was called Chat Mic is now Cherry Microphone.

## Good to know

- The tray icon needs a bar with a system tray, like waybar's `tray` module.
- On Hyprland without uwsm, "Start with System" may not run at login. Add `exec-once` with the AppImage and `--minimized` to your Hyprland config instead.

Found a bug or have an idea? [Open an issue](https://github.com/gliterykitten/cherry-mix/issues).
