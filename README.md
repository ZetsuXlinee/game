# ZERO ISLE (nama kerja)

Developer: **KizzuRyuichi** · versi 0.1.0

Battle royale 50 pemain — tahap 1: simulasi inti deterministik, headless,
plus client debug SDL2 opsional.

## Status tahap 1

Sudah ada di kode:

- Simulasi fixed-tick 30 Hz, deterministik dari seed.
- 50 pemain, mode Solo / Duo / Trio / Squad (`--team-size 1..4`).
- Peta 4000 x 4000 m dengan 24 POI prosedural.
- Badai zona 6 fase (tunggu -> menyusut), damage per detik meningkat.
- Loot: 5 senjata (AR, SMG, Sniper, Shotgun, Melee), 4 tipe amunisi,
  helm, vest (pengurangan damage 20/30/40%), medkit, attachment
  (extended mag, scope, foregrip).
- Kendaraan: mobil, motor, perahu (kinematika sederhana, masuk/keluar).
- Bot AI: looting, rotasi ke zona, pemilihan target, tembak, reload,
  heal, pakai kendaraan.
- Kondisi menang: tim terakhir yang bertahan (Booyah).
- Protocol snapshot biner (encode/decode) untuk lapisan jaringan nanti.
- Tes terisolasi: RNG, zona, damage armor, protocol, match Solo,
  Duo/Trio/Squad, determinisme.

Belum ada (tahap berikutnya, jangan dianggap selesai):

- Render 3D, kamera, animasi, aset (model/tekstur/audio).
- Input pemain manusia (saat ini pemain 0 pun dijalankan bot).
- Jaringan riil klien-server, prediksi, rekonsiliasi.
- Voice chat (butuh codec Opus + transport seperti WebRTC).
- Downed/revive, headshot (helm belum berefek), granat, item konsumabel lain.
- Menu, HUD, matchmaking, akun.
- Balancing angka senjata/zona masih placeholder, belum dikalibrasi.

## Arsitektur

- `src/core`   : math, RNG xoshiro256**, config, tipe dasar.
- `src/sim`    : aturan game murni. Tidak tahu renderer, tidak tahu OS.
- `src/net`    : serialisasi snapshot.
- `src/app`    : runner headless (`islezero_sim`) dan client debug (`islezero_client`).
- `tests`      : tes tanpa dependensi.

Lapisan `sim` tidak menyentuh SDL/D3D, jadi seluruh aturan game bisa
diuji tanpa jendela dan tanpa game berjalan. Ini yang membuat proyek
ramah pengembangan bertahap dengan code assist: modul kecil, seed
deterministik, tes headless.

## Build (Windows, MSVC x64)

Butuh CMake >= 3.24, Visual Studio 2022, dan vcpkg (untuk client SDL2).
