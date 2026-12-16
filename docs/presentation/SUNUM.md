# Sunum — Öğrenci Bilgi Sistemi (SIS)

**CENG 303 Sistem Programlama — Dönem Projesi**  
Hamza EREN — 240304304  
Süre hedefi: ~10–11 dakika + soru-cevap  
Teslim: 18 Aralık 2026 · Sunum: 22–29 Aralık 2026

Bu klasörde aynı 16 slaytlık omurgayı paylaşan iki sunum dosyası var:

| Dosya | Ne için? | Yapı |
|---|---|---|
| [`SIS-Sunum-TR.pdf`](SIS-Sunum-TR.pdf) | Türkçe çalışma ve anlama nüshası | 33 sayfa: 16 slayt + rehber + 16 konuşmacı notu |
| [`SIS-Presentation-EN.pdf`](SIS-Presentation-EN.pdf) | Sınıfta İngilizce anlatım | 33 sayfa: 16 slayt + rehber + 16 konuşmacı notu |

Her iki PDF de aynı sayfa düzenini kullanır:

- **Sayfa 1–16:** Sınıfta gösterilecek slaytlar. Her adım slaytı
  “ne yaptım / neden / sonuç” mantığıyla ilerler; sağ üstteki çubuk 10 adım
  içindeki yeri gösterir.
- **Sayfa 17:** Sunum öncesi rehber ve 60 saniyelik kontrol listesi.
- **Sayfa 18–33:** Slayt 1–16’nın konuşmacı notları. Her not sayfasında
  “Ne anlatacağım” metni, “Aklımda kalacaklar” maddeleri, “Geçiş cümlesi” ve
  boş “Kendi notlarım” alanı vardır.
- **TR PDF:** Teknik gerekçeler ayrıntılı Türkçe açıklanır.
- **EN PDF:** Sınıfta okuyacağınız doğal, birinci ağızdan İngilizce metin
  “What I say” bölümündedir; “Key facts to remember” sayıları ve komutları
  hatırlamak içindir.

> Akış soyut konu başlıkları değil, kronolojik bir “ne yaptım” anlatısıdır:
> ortam ve GitHub → veri modeli → ağ/volume/veritabanı → Bash → C++ →
> CRUD/doğrulama → testler → imaj → CI → doküman ve sürüm.

## Slayt akışı

| # | Slayt | Ne anlatıyor? | Not sayfası |
|---|---|---|---|
| 1 | Başlık — Öğrenci Bilgi Sistemi | Projenin ne olduğu, GitHub ve Docker Hub adresleri | 18 |
| 2 | Yol haritası — 10 adımda projenin tamamı | 4 faz: Kurulum, Altyapı, Uygulama, Teslim | 19 |
| 3 | Adım 1 — Ortamı doğruladım ve depoyu açtım | Ubuntu 22.04 araç sürümleri, `main`/`develop`, issue/PR akışı | 20 |
| 4 | Adım 2 — Veritabanı şemasını tek dosyada tanımladım | `db/schema.sql`, `CHECK`/`UNIQUE`, binary’ye gömülü şema | 21 |
| 5 | Adım 3 — Özel ağ, named volume ve veritabanı | `sis-net`, `postgres:16-alpine`, `sis-db-data`, kapalı port | 22 |
| 6 | Adım 4 — Beş Bash script’iyle orkestrasyon | `start.sh` 6 kontrol, idempotentlik, `stop/reset/status/push` | 23 |
| 7 | Adım 5 — C++ katmanları, wrapper ve konteyner | 6 katman, `./sis` wrapper, `sleep infinity` konteyner | 24 |
| 8 | Adım 6 (1/2) — CRUD komutları ve transaction’lar | 5 komut, `pqxx::work`, `commit`/`rollback`, parametreli SQL | 25 |
| 9 | Adım 6 (2/2) — Doğrulama, hatalar ve loglama | İki katmanlı doğrulama, çıkış kodları, UTC log | 26 |
| 10 | Adım 7 — Unit ve integration testleri | 19 unit + 11 integration test; rollback testi | 27 |
| 11 | Adım 8 — İki aşamalı imaj ve Docker Hub | Build/runtime aşamaları, `push.sh`, public imaj | 28 |
| 12 | Adım 9 — Dört işli GitHub Actions CI | shellcheck, build-and-test, docker-image, end-to-end | 29 |
| 13 | Adım 10 — Dokümantasyon, GitHub süreci ve v1.0 | README/INSTALL/MANUAL, issue→PR akışı, release | 30 |
| 14 | Dört problem ve çözümü | libpqxx 6.4.5, PG18 `PGDATA`, `docker exec -i`, CI double free | 31 |
| 15 | Canlı demo — baştan sona gösterim | `status.sh` → idempotent `start.sh` → CRUD → kalıcılık | 32 |
| 16 | Kapanış — Teşekkürler ve sorular | Özet ve iletişim; Q&A’ya geçiş | 33 |

## Zamanlama

| Bölüm | Süre |
|---|---|
| Slayt 1–2 (giriş + yol haritası) | ~1 dk |
| Slayt 3–14 (10 adım + dört problem) | ~5–6 dk |
| Slayt 15 (canlı demo) | ~4–5 dk |
| Slayt 16 (kapanış) + Q&A | ~30 sn + sorular |

Süre sıkışırsa Adım 1, 2 ve 10 kısaltılır; Adım 4–6, testler ve demo
atlanmaz.

## Canlı demo

Sunumdaki sıra `DEMO.md` ile aynıdır:

1. `./scripts/status.sh` — ağ, volume, iki konteyner, veritabanı ve şema sağlıklı.
2. `./scripts/start.sh` — ikinci çalıştırma; hiçbir şey yeniden oluşturulmuyor.
3. `./sis add --id 2001 ...` + `./sis list --dept AI` — ekleme ve filtreli listeleme.
4. `./sis update --id 2001 --dept CSE --email ...` + `./sis get --id 2001` — kısmi güncelleme.
5. `./sis delete --id 2001` + `./sis get --id 2001; echo "exit=$?"` — silme; `student not found` ve kod `3`.
6. `./scripts/stop.sh && ./scripts/start.sh` + `./sis get --id 1001` — volume sayesinde kalıcılık.
7. Süre kalırsa `./scripts/reset.sh --force && ./scripts/start.sh` — temiz kurulum.

Komutların tamamı, beklenen çıktılar ve yedek plan `DEMO.md`’dedir.

## Sunumdan önce 60 saniyelik kontrol

- [ ] VM açık; `./scripts/start.sh` ve `./scripts/status.sh` yeşil.
- [ ] Demo verisi yüklü: `./sis list` yalnızca 1001–1003 kayıtlarını gösteriyor (2001 yok).
- [ ] PDF 1–16. sayfada açık; terminal yazı boyutu büyütülmüş.
- [ ] Konuşmacı notları ikinci ekranda veya telefonda (sayfa 18–33); internet gerekmiyor.
- [ ] Yedek: `DEMO.md` çıktılarının ekran görüntüleri; sorular için `QA.md` açık.

## İlgili dosyalar

- [`DEMO.md`](DEMO.md) — uygulamalı demo adımları ve yedek plan
- [`QA.md`](QA.md) — 30 olası soru ve kısa cevap
- [`SIS-Sunum-TR.html`](SIS-Sunum-TR.html) / [`SIS-Presentation-EN.html`](SIS-Presentation-EN.html) — tarayıcıda açılan slaytlar (`slides.css` aynı klasörde olmalı)
- [`slides.css`](slides.css) — iki sunumun ortak stili
