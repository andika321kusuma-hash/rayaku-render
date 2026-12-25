# Rayaku Render 0.1 (SketchUp 2025, Windows)

## Cara pakai (tanpa compiler di laptop)
1. Buat akun github.com, lalu New repository.
2. Ekstrak ZIP ini. Di repo: Add file > Upload files, seret semua isinya (termasuk folder .github), Commit.
   Jika .github tidak ikut: Add file > Create new file, beri nama .github/workflows/build.yml, tempel isinya.
3. Buka tab Actions > Build Rayaku. Tunggu centang hijau, lalu unduh artifact "Rayaku-plugin".
4. Ekstrak sampai dapat rayaku.rbz.
5. SketchUp: Extensions > Extension Manager > Install Extension > pilih rayaku.rbz.
6. Extensions > Rayaku Render > Render.

## Sudah ada
Path tracing (pantulan cahaya), matahari, langit, kaca transparan sederhana, pratinjau bertahap, simpan BMP.

## Belum ada
Tekstur, pantulan/roughness, lampu buatan, HDRI, denoiser, GPU, live sync.
