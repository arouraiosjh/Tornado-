

https://github.com/user-attachments/assets/ece3cc98-201d-4eff-bbd8-ed07961e4606

# KWin 6 Tornado Minimize Effect

Custom 3D tornado funnel minimize/unminimize effect for KDE Plasma 6.8+ (KWin 6), implemented as a native C++ OffscreenEffect plugin with a KCM configuration module.

## Features
- 3D tornado funnel geometry with spiral twist and spine motion toward the dock/task icon.
- Minimize and unminimize support using OffscreenEffect, EffectWindowVisibleRef, and KWin grab roles.
- State guards to avoid interference during maximization or window state changes.
- KCM configuration support for duration, rotations, and swirl amplitude.
- Packaging script (build_deb.sh) producing both a .deb package and a source .zip archive.

## Build & Install
```bash
cd ~/kwin6_effect_tornado_cpp
chmod +x build_deb.sh
./build_deb.sh
sudo apt install --reinstall -y ./kwin6-effect-tornado-minimize_1.0.0_amd64.deb
kbuildsycoca6 --noincremental
```
Log out and log back in after installing so KWin loads the updated effect.
