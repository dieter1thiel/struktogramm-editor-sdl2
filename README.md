# Struktogramm-Editor 1.0

Release-Stand: 23.12.2026

## Was ist das?

Ein Editor für Struktogramme (Nassi-Shneiderman-Diagramme), geschrieben in C mit SDL2. Ursprünglich in den 1980er-Jahren in Kat-Ce ST Pascal (hardwarenahe Pascal-Variante für den Atari ST) entwickelt, jetzt portiert auf Linux-PC und Android.

## Funktionen (Stand 1.0)

- Erstellen und Bearbeiten von Struktogrammen mit Verarbeitung, Unterprogramm, Bedingung, Alternativen, Parallelen und Schleifen
- A4-Seitenlayout, 20 Reihen, Scrollen mit Y-Offset
- Sichern und Laden von Projekten als `.dat`-Dateien
- Export als BMP-Druckbild und als SVG (Vektorgrafik)
- Touch-Bedienung auf Android-Tablets, Maus-/Tastaturbedienung auf dem PC
- Deutschsprachige Menüführung

## Android-Installation (Sideload)

Die App ist **nicht im Play Store**. Installation per APK:

1. `app-release.apk` (ca. 15,6 MB) auf das Gerät kopieren
2. Datei im Dateimanager antippen, „Unbekannte Quellen" erlauben
3. Bei einem Update über eine ältere Version: einfach neu installieren

Voraussetzungen: Android 7 (API 24) oder neuer. Die App fragt beim ersten Start nach dem Zugriff auf alle Dateien (manuell zu bestätigen).

Projektdateien und Exporte liegen unter `/storage/emulated/0/Struktogramm/` und sind über jeden Dateimanager erreichbar.

## Ordnerinhalte dieses Archivs

- `struktogramm-1.0-android/` – Android-Projekt (Quellcode, Gradle-Bau, signierte APK als `app-release.apk`)
- `struktogramm-1.0-touch/` – PC-Version (C-Quellcode, Makefile) inklusive `probe1.dat`–`probe4.dat` (Referenzdaten für Regressionstests) und `linear21.dat` (Testprojekt)

## Selbst bauen

**PC (Linux):** SDL2 und SDL2\_ttf installieren, dann im Ordner `struktogramm-1.0-touch`: `make`

**Android:** Android Studio oder SDK + NDK nötig, im Ordner `struktogramm-1.0-android`: `./gradlew assembleRelease`. Signierung über Keystore `struktogramm-release.keystore` (liegt nicht in diesem Archiv, separat gesichert).

## Wichtige Hinweise

- Der Signatur-Keystore ist **unverzichtbar**: Ohne ihn können installierte Apps keine Updates erhalten. Gut aufbewahren!
- Fehlerkorrekturen gehören in die Arbeitsverzeichnisse, nicht in dieses Archiv. Fixes führen zu Version 1.1 mit eigenem Ordner.
- Zertifikat-Fingerprint (SHA-256): `2dfcc838bfeed3eac3c3b3a29dc3ef0af0c2903df75a7cfabce9799f92ed49a5`

---

*Dieter Thiel, Konradsreuth, Dezember 2026*