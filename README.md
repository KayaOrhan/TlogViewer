# TlogViewer

TlogViewer, MAVLink `.tlog` uçuş kayıtlarını okuyup uçuş rotasını 2D harita üzerinde ve paket içeriklerini okunabilir liste halinde görselleştiren C++20 / Qt 6 (QML) tabanlı bir masaüstü uygulamasıdır.

## Özellikler

- Açılışta yalnızca `.tlog` dosya seçim ekranı gösterilir; geçerli bir kayıt yüklendiğinde ana ekrana geçilir.
- MAVLink v1 ve v2 paketleri arka plan iş parçacığında parse edilir, bozuk paketlerde akış otomatik yeniden senkronize olur.
- Üst kısımdaki sekmeler ile **Harita** ve **Ham Veri** görünümleri arasında geçiş yapılır.
- Alt kısımda sabit duran ortak **Timeline** çubuğu her iki görünümü aynı aktif pakete göre senkron günceller; sekmeler arası geçişte timeline konumu korunur.
- **Harita** görünümünde `GLOBAL_POSITION_INT` verilerinden çıkarılan uçuş rotası ve aktif konumdaki araç işaretçisi 2D OpenStreetMap üzerinde gösterilir.
- **Ham Veri** görünümünde tüm paketler zaman damgası, mesaj adı ve okunabilir alan değerleriyle listelenir; aktif kayıt vurgulanır ve liste otomatik olarak aktif kayda odaklanır.

## Klasör Yapısı

- `core/` — Qt bağımlılığı bulunmayan C++20 `.tlog` parser statik kütüphanesi (`tlog_core`).
- `app/` — Veriyi QML arayüzüne bağlayan `PlaybackController` ve `PacketModel` sınıfları.
- `qml/` — Qt Quick arayüz dosyaları (`Main.qml`, `FileScreen.qml`, `MapView.qml`, `RawDataView.qml`, `TimelineBar.qml`).
- `tools/tlog_dump/` — Parser çıktısını komut satırından doğrulamak için yardımcı konsol uygulaması (`tlog_dump`).
- `third_party/c_library_v2/` — MAVLink v2 C başlık kütüphanesi.

## Docker ile Derleme

Projedeki `Dockerfile`, ana makinedeki kütüphane sürümlerinden bağımsız olarak Ubuntu 24.04 üzerinde GCC 13, CMake, Ninja ve Qt 6.12.1 ortamını kurup projeyi derler.

### 1. İmajı Oluşturma

Proje kök dizininde:

```bash
docker build -t tlogviewer .
```

Bu komut derleme ortamını hazırlar ve konteyner içerisindeki `/workspace` dizininde `cmake -S . -B build && cmake --build build` komutunu çalıştırarak derlemeyi tamamlar.

### 2. Derleme Çıktısını Yerel Klasöre Alma

Derlenen çalıştırılabilir dosyaları doğrudan kendi makinenizdeki `build/` klasörüne üretmek için:

Linux / macOS:
```bash
docker run --rm -v "$(pwd):/workspace" tlogviewer
```

Windows (PowerShell):
```powershell
docker run --rm -v "${PWD}:/workspace" tlogviewer
```

Yerel `build/` klasöründe farklı bir işletim sistemine ait eski CMake önbelleği varsa temiz bir klasör adı da verebilirsiniz:

```powershell
docker run --rm -v "${PWD}:/workspace" tlogviewer sh -c "cmake -S . -B build-docker && cmake --build build-docker"
```

### 3. Executable Dosya Konumları

Derleme tamamlandığında çalıştırılabilir dosyalar şu konumlarda oluşur:

- Ana uygulama: `build/appTlogViewer` (konteyner içinde `/workspace/build/appTlogViewer`)
- CLI test aracı: `build/tools/tlog_dump` (konteyner içinde `/workspace/build/tools/tlog_dump`)

### 4. Konteyneri Açık Tutarak İnceleme ve Test

Konteynerin hemen kapanmaması ve Docker Desktop veya terminal üzerinden incelenebilmesi için arka planda açık başlatabilirsiniz:

```powershell
docker run -d --name tlogviewer-container -v "${PWD}:/data:ro" tlogviewer sleep infinity
```

Konteyner içine `bash` ile bağlanıp çıktıları kontrol etmek için:

```bash
docker exec -it tlogviewer-container bash

ls -lh /workspace/build/appTlogViewer /workspace/build/tools/tlog_dump
ldd /workspace/build/appTlogViewer | grep Qt6
/workspace/build/tools/tlog_dump /data/<dosya_adi>.tlog
```

İşlem bitince konteyneri kaldırmak için:

```bash
docker rm -f tlogviewer-container
```

## Yerel Ortamda Derleme

Sistemde C++20 uyumlu bir derleyici, CMake 3.16+ ve Qt 6.10+ (`Quick`, `QuickControls2`, `Concurrent`, `Positioning`, `Location` modülleriyle) kuruluysa:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

Windows üzerinde çalıştırılabilir dosya `build/appTlogViewer.exe`, Linux üzerinde `build/appTlogViewer` konumunda üretilir.
