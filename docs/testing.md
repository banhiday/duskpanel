# 0.2.0 validation

The Qt tests exercise the UI, profile storage, schedule boundaries, simulated login restore, external display selection, DDC/CI readback, failure handling and rollback.

| Platform | Qt | Result |
| --- | --- | --- |
| Omarchy ARM64 | 6.12.1 | 16 passed |
| Debian 13 amd64 under QEMU, Skylake-Client | 6.8.2 | 16 passed |
| Debian 13 amd64 under QEMU, EPYC | 6.8.2 | 16 passed |

The two QEMU runs used CPU emulation with an offscreen display. Some CPU features were unavailable under TCG. These runs exercise the x86-64 build and simulated display commands. Physical Intel and AMD graphics hardware, external DDC/CI monitors, full reboot, wake and panel flicker measurements remain unverified.

## Manual checks for testers

1. Note the original settings. Try a modest change, let it expire, and compare the restored brightness and color.
2. Keep a custom profile and log in again. Confirm the selected connector and the display state.
3. Pick two close transition times and visibly distinct profiles. Check both switches with the main window closed and repeat across suspend.
4. With DDC/CI enabled on an external monitor, verify that changing hardware brightness affects only that monitor. Check readback after reverting. Test disconnect and refresh.
5. Check the sun menu and right-click launch on the live shell. Confirm each preset opens a reversible preview.
