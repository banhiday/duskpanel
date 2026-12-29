![Dusk Panel previewing the Reading profile](docs/duskpanel.png)

# Dusk Panel

A small Qt Quick display controller for laptops running Omarchy and Hyprland.
Choose Day, Reading, Evening or Gaming, or tune the three controls independently.
The header shows the panel setting, software dimming amount and color temperature
in that order. Sliders show the proposed values.

- **Panel brightness** adjusts the internal backlight device through brightnessctl.
- **Software dimming** reduces the output of Hyprsunset across all displays.
  For example, 40% dimming sets the software multiplier to 60%.
- **Color temperature** ranges from 2500 K to neutral (6500 K).
  This affects all displays too.

To try software dimming, increase panel brightness gradually and adjust dimming
to taste. The two percentages do not predict measured luminance. Dusk Panel
does not measure PWM, implement ASUS firmware features or guarantee flicker
reduction. Software dimming may reduce shadow detail.

## Profiles and scheduling

Use **My profiles** to name and save the proposed slider values, load them later,
replace an existing name, or delete it. Up to 32 custom profiles are stored in
`~/.config/duskpanel/profiles.json`. A 15-second preview still requires **Keep**.
The last kept settings and their output are saved separately.

Use **Schedule** to set two local 24-hour times and profiles. The default times
are 07:00 and 20:00. Switching is off until you enable it and save. With automatic
switching on, closing the window keeps the scheduler running. The schedule takes
priority over login restore. It applies at login, on wake and at each boundary.
Manual changes last until the next event. Saving a schedule does not immediately
change the display. Deleting a scheduled profile returns that slot to its default.

Select the target output before saving a schedule. Refresh after plugging in a
monitor. External hardware brightness needs Omarchy's
`omarchy-brightness-display-ddc`, ddcutil, I²C permissions and DDC/CI enabled
on the display. Brightness changes target one connector. Software controls
affect all connected displays. If the scheduled connector is unavailable the
app skips that change. External brightness is expressed in whole percentages.

## Try it

Run in a Hyprland session with a writable laptop backlight or compatible DDC/CI display, Hyprsunset,
hyprctl, brightnessctl, procps-ng and a systemd user session. Building requires
CMake 3.21+, a C++17 compiler and Qt 6 (Base, Declarative, SVG and Wayland).
Use an up-to-date Omarchy system.

```sh
bin/test
cmake --install build --prefix "$HOME/.local"
"$HOME/.local/bin/duskpanel"
```

Ensure `~/.local/bin` is on the launcher PATH. Dusk Panel follows the Omarchy
theme. The app and its quick menu use English.

When upgrading, replace the previous quick menu directory with a fresh copy
to avoid keeping old translation files. Reinstall the desktop entry and reopen
Dusk Panel to use the updated launcher.

## Optional Omarchy integration

Add this line once to `~/.config/hypr/autostart.lua` to restore kept settings or
start the scheduler at login. Remove it to disable startup.

```lua
o.exec_on_start("sleep 4 && uwsm-app -- duskpanel --login")
```

With Dusk Panel on your PATH, install the quick menu from the source directory.

```sh
mkdir -p ~/.config/omarchy/plugins
cp -r plugin/duskpanel.quick ~/.config/omarchy/plugins/
omarchy plugin validate ~/.config/omarchy/plugins/duskpanel.quick
omarchy bar put duskpanel.quick --section right
```

Left-click the sun to preview a preset. Right-click it to open the full window.
The menu invokes `duskpanel --profile 1` through `4` on your current selection.
The application handles additional invocations through a user-only local socket.

## Controls

| Key | Action |
| --- | --- |
| 1 to 4 | Choose a profile |
| Tab, arrows | Focus controls and adjust sliders |
| Space | Preview changes |
| Enter | Keep the preview |
| Esc | Revert a preview or close help |
| ? | Toggle shortcuts |
| P / S | My profiles / Schedule |
| Q | Close window |

Refresh reads the current values, including changes made with keyboard brightness
keys. Reset discards pending edits. A preview lasts 15 seconds. Closing normally
during a preview also requests a rollback. A forced exit, failed device command
or system crash can prevent rollback. Kept values can be restored at login.
The app starts Hyprsunset on demand and leaves it running. Existing scheduled
profiles and Omarchy's Nightlight control can change the result. The binary never edits startup files. Avoid changing settings elsewhere during a preview.

Hyprsunset reports the scheduled profile separately from manual adjustments.
The app treats a 6000 K reading with an identity profile as neutral, so a manual
6000 K override can appear as 6500 K. For a manual recovery, adjust hardware
brightness using the laptop keys. To remove the software filter with Hyprsunset
running, use these commands.

```sh
hyprctl hyprsunset gamma 100
hyprctl hyprsunset temperature 6500
hyprctl hyprsunset identity
```

## Development

On Debian 13 also install qt6-svg-plugins to display the application icon.
Run bin/test for the offscreen UI, theme, translation and simulated device tests.
No real brightness or color changes are made by the test suite. For a preview
with simulated settings run the following command.

```sh
QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software OMARCHY_LOOK_KEYS='2 Space' OMARCHY_LOOK_SCREENSHOT=/tmp/duskpanel.png ./build/duskpanel
```

MIT license. Independent community project.
