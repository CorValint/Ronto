# Ronto

Drop-in image downgrader. Drop one or many images, pick a quality level on a 10-step slider
(each level has a funny name), press OK. Desktop app (C++ / Qt 6) for Windows and Linux, plus an Android app.
This is just my hobby project. I vibe coded it for my family members, for downgrading images in an easy, user friendly way, to send them easily via email.
I'm not a professional programmer, so please don't expect professional work, this project is largely made with the help of Claude.

BTW "Ronto" comes from the Hungarian word rontó, meaning "spoiler", "ruiner", or "corruptor". It literally describes what the app does: it intentionally degrades and ruins image quality.

Needless to say, I'm fed up with AI slop, like the majority of my generation, therefore no AI was used in the project for generating "artwork", the icon is made by me, and is based on the OG Windows XP wallpaper.

## Features
* 10 levels, from "Potato mode" (720p, heavy compression) to "Barely ruined" (original size, light compression).
  Images are never upscaled and never get bigger: if the result would be larger than the original, the original is kept.
* Per-image size estimate at the selected level, and a total.
* Many images at once, each handled on its own (own format, own estimate); the list stays after saving,
  so you can convert again at another level.
* Desktop: one save dialog per image, or "Save all to the same folder".
* Android: share images to Ronto from the gallery, save to `Pictures/Ronto` or any folder you pick, share the result.
* Windows: right-click entry "Convert with Ronto" (on Windows 11 under "Show more options").
  Linux: entries for KDE Dolphin, Nemo (Cinnamon) and PCManFM/LXQt, and "Open with" everywhere.
* Language and light/dark theme follow the system by default; both can be overridden.
  Languages: English, Hungarian, German, French, Spanish, Italian, Portuguese, Polish.
* Command line: `ronto --convert in.jpg out.jpg 3`

## Building
* **Linux packages (.deb, .rpm):** `./build-linux.sh` (Debian/Ubuntu host) -> `dist/`
* **Everything (Windows installer, Android APK, Linux packages):** push to GitHub and tag a release:
  `git tag v1.0.0 && git push --tags`. The workflow in `.github/workflows/build.yml` builds
  `Ronto-<version>-setup.exe`, `Ronto.apk`, the `.deb` and the `.rpm` and attaches them to the release.
* **Development:** `cmake -S . -B build && cmake --build build && ./build/ronto`

## Layout
* `src/` – desktop app (Qt Widgets). `converter.*` does the image work, `i18n.*` loads the translations.
* `i18n/strings.json` – all UI texts, shared by the desktop and Android apps. Add a language here.
* `android-app/` – Android app (Capacitor web UI + a small native plugin in `android-src/`).
* `packaging/` – Windows installer (NSIS) and Linux desktop/file-manager integration files.
* `resources/` – icons.

## Adding a language
Add an entry to `i18n/strings.json` (copy the `en` block, keep the keys) and, for the Windows
right-click label, a `LangString` line in `packaging/windows/ronto.nsi`.
