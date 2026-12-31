# ModernWM

ModernWM is a foundation-free, pure-C23 Wayland tiling compositor (wlroots 0.20) targeting Fedora 44 and 45 (Linux kernel >= 7.1.0), built with zero GNOME, KDE/Qt, or MATE core dependencies.

## Architecture (`src/`)

- `src/common/` — Pure-C23 shared modules (unit & mutation tested): atomic I/O & JSON utilities (`modernwm-common.c`), PNG/JPEG/BMP/PNM image loader (`modernwm-img.c`), 7-mode geometry solver & atomic transaction coalescing (`mwm_layout.c`), keybind parser & shell-free argv tokenizer (`mwm_keybind.c`), `SO_PEERCRED`-verified JSON IPC protocol (`mwm_ipc_proto.c`), sysfs + logind backlight controller (`mwm_backlight.c`), sd-bus MPRIS2 media controller (`mwm_mpris.c`), Night Light Kelvin-to-RGB gamma LUT engine (`mwm_night_light.c`), notification history & DND store (`mwm_notify_history.c`), and Landlock/namespace sandbox policy engine (`mwm_sandbox_policy.c`).
- `src/compositor/` — Modular 9-unit wlroots compositor (`mwm_main.c`, `mwm_session.c`, `mwm_config.c`, `mwm_tiling.c`, `mwm_shell.c`, `mwm_input.c`, `mwm_output.c`, `mwm_ipc.c`, `mwm_metrics.c`) + PangoCairo renderer (`modernwm-render.c`), including the built-in status bar and graphical application launcher.
- `src/mmenu/` — Wayland layer-shell system menu (`mmenu`).
- `src/mlock/` — Native `ext-session-lock-v1` + PAM screen locker (`mlock`).
- `src/mnotify/` — Native Wayland + sd-bus notification daemon, Notification Center drawer, DND, & `--send` CLI (`mnotify`).
- `src/mshot/` — Native `wlr-screencopy-unstable-v1` full-screen & interactive region screenshot tool (`mshot`).
- `src/mclip/` — Native `wlr-data-control-unstable-v1` clipboard daemon & history manager (`mclip`).
- `src/mtrash/` — FreeDesktop XDG Trash utility (`mtrash`).
- `src/msandbox/` — Zero-dependency Linux namespaces + Landlock LSM workspace sandbox runner (`msandbox`).
- `src/waykey/` — Unified Polkit authentication agent + Secret Service daemon (`waykeyd`), CLI (`waykey`), and PAM auto-unlock module (`pam_waykey.so`).
- `src/mwm-config/` — Native Wayland GUI configurator (`mwm-config-cli`).

## Build, Test & Install (Fedora 44 / 45 via `dnf` + `make`)

```bash
bash ./packaging/install.sh
```

Or step-by-step:

```bash
make deps
make native
make test
make mutate
sudo make install
```
