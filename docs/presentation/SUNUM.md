# Sunum — Öğrenci Bilgi Sistemi (SIS)

**CENG 303 Sistem Programlama — Dönem Projesi**
Hamza EREN — 240304304
Süre hedefi: 10–12 dakika + soru-cevap

> Bu dosya slayt slayt içerik ve konuşmacı notlarını içerir. Slaytları
> hazırlarken her `##` bloğunu bir slayt olarak alın; **Not:** satırlarını
> slayta yazmayın, sadece anlatın.

---

## Slayt 1 — Başlık

**Öğrenci Bilgi Sistemi**
Docker üzerinde çalışan C++17 komut satırı uygulaması

- CENG 303 Sistem Programlama — Dönem Projesi
- Hamza EREN — 240304304
- 18 Aralık 2026

**Not:** "Bu projede iki konteynerli, PostgreSQL destekli bir öğrenci kayıt
sistemi geliştirdim. Uygulama C++17, orkestrasyon saf Bash."

---

## Slayt 2 — Problem ve hedef

**Problem:** Öğrenci kayıtlarını tutan, güvenilir ve taşınabilir bir araç.

**Hedefler**

| Hedef | Nasıl karşılandı |
|---|---|
| Kalıcı veri | PostgreSQL + named volume |
| Taşınabilirlik | Kendi Docker imajı, tek komutla başlatma |
| Doğru veri | Uygulama doğrulaması + SQL `CHECK` kısıtları |
| Güvenilirlik | Transaction, anlamlı hata kodları, log |
| Sürdürülebilirlik | Testler, CI, dokümantasyon |

**Not:** "Proje bir CRUD aracından fazlası: veri bütünlüğü, hata yönetimi ve
süreç disiplini de değerlendiriliyor."

---

## Slayt 3 — Gereksinimler ve tasarım kararları

- İki konteyner: **resmî PostgreSQL** + **kendi C++ uygulamam**
- Özel Docker ağı, port host'a açılmaz
- Named volume ile kalıcılık
- `docker-compose.yml` **yasak** → `start.sh`, `stop.sh`, `reset.sh`, `status.sh`, `push.sh`
- `start.sh` idempotent + `pg_isready` ile bekleme
- Tüm scriptler `shellcheck` temiz

**Not:** "En kritik kısıt compose yasağıydı; bu yüzden orkestrasyonu Bash ile
yazdım ve her adımı tekrar çalıştırılabilir hale getirdim."

---

## Slayt 4 — Mimari

```
       host                        özel köprü ağı: sis-net
┌────────────────┐            ┌──────────────────────────────────┐
│  ./sis list    │ docker exec│  sis-app  (C++ imajı)            │
│  ./scripts/*.sh│ ──────────►│  /usr/local/bin/sis              │
└────────────────┘            │  PGHOST=sis-db, PGUSER=sis, ...  │
                              └───────────────┬──────────────────┘
                                              │ libpqxx / libpq
                              ┌───────────────▼──────────────────┐
                              │  sis-db  (postgres:16-alpine)    │
                              │  volume: sis-db-data             │
                              └──────────────────────────────────┘
```

- Uygulama konteyneri **uzun ömürlü**: `sleep infinity`
- Her komut `docker exec` ile içeride çalışır
- Veritabanı portu host'a **kapalı**

**Not:** "Uygulama konteynerini her komutta yeniden başlatmak yerine bir kez
ayağa kaldırıyorum; böylece CLI gecikmesi olmuyor ve start.sh doğal olarak
idempotent kalıyor."

---

## Slayt 5 — Orkestrasyon: `start.sh`

1. Ağı oluştur (varsa atla)
2. `sis-db` konteynerini oluştur/başlat (volume bağlı)
3. `pg_isready` başarılı olana kadar bekle (en fazla 60 sn)
4. İmaj yoksa derle; varsa yeniden kullan
5. `sis-app` konteynerini oluştur/başlat
6. `sis init` ile şemayı idempotent oluştur

```console
$ ./scripts/start.sh   # ikinci çalıştırma
==> Network sis-net already exists
==> Database container sis-db is already running
==> PostgreSQL is ready
==> Application image ... already exists
==> Application container sis-app is already running
```

**Not:** "Değerlendirme ikinci kez çalıştırmayı istiyor; her adım önce durumu
kontrol ettiği için ikinci çalıştırma hiçbir şeyi yeniden oluşturmuyor."

---

## Slayt 6 — C++ katmanları

| Katman | Dosya | Sorumluluk |
|---|---|---|
| Model | `student.hpp` | `Student` kaydı |
| Hatalar | `errors.hpp` | `SisError` hiyerarşisi + çıkış kodları |
| Doğrulama | `validation.cpp` | isim, bölüm, e-posta, id kuralları |
| Loglama | `logger.cpp` | UTC zaman damgalı, seviyeli log |
| Veri erişimi | `database.cpp` | libpqxx, transaction'lar |
| Arayüz | `cli.cpp` | argüman ayrıştırma, yardım |
| Uygulama | `app.cpp` | komutları katmanlara bağlar |

**Not:** "Her katman tek bir iş yapıyor; bu sayede doğrulama testlerini
veritabanı olmadan çalıştırabiliyorum."

---

## Slayt 7 — Veritabanı ve transaction'lar

```sql
CREATE TABLE IF NOT EXISTS students (
    id          BIGINT       PRIMARY KEY CHECK (id > 0),
    name        VARCHAR(100) NOT NULL CHECK (length(btrim(name)) > 0),
    surname     VARCHAR(100) NOT NULL CHECK (length(btrim(surname)) > 0),
    department  VARCHAR(100) NOT NULL CHECK (length(btrim(department)) > 0),
    email       VARCHAR(254) NOT NULL UNIQUE,
    created_at  TIMESTAMPTZ  NOT NULL DEFAULT now(),
    updated_at  TIMESTAMPTZ  NOT NULL DEFAULT now()
);
```

- `db/schema.sql` derleme sırasında **binary'ye gömülür**
- Her komut `ensure_schema()` çağırır → şema tek yerde, idempotent
- Yazma işlemleri `pqxx::work` içinde; hata olursa **rollback**

**Not:** "Şema dosyası hem tek doğruluk kaynağı hem de uygulamanın kendi
şemasını kurabilmesini sağlıyor; ayrı bir migration aracına gerek yok."

---

## Slayt 8 — Hata yönetimi

| Kod | Anlam | Örnek |
|---|---|---|
| 0 | Başarı | `list` |
| 2 | Kullanım / doğrulama | geçersiz e-posta |
| 3 | Bulunamadı | olmayan id ile `get` |
| 4 | Veritabanı | bağlantı hatası |
| 5 | Çakışma | aynı id veya e-posta |
| 1 | Beklenmeyen | yakalanmamış istisna |

```console
$ ./sis get --id 9999; echo $?
error: student not found: 9999
3
```

**Not:** "Kodlar scriptlerin ve CI'ın hatayı türüne göre dallanmasını sağlıyor;
örneğin 'bulunamadı' bir hata değil, beklenen bir sonuç olabilir."

---

## Slayt 9 — Testler

**Unit testler** (veritabanı gerekmez, her zaman çalışır)

- 19 doğrulama testi: id, isim, bölüm, e-posta, normalizasyon
- `ctest -R unit`

**Entegrasyon testleri** (gerçek PostgreSQL)

- 11 test: şema idempotency, CRUD, filtreleme, kısmi güncelleme,
  tekrar eden id/e-posta, **rollback**
- `SIS_INTEGRATION=1` ile açılır

```console
11/11 tests passed.
```

**Not:** "Entegrasyon testleri gerçek SQL'i çalıştırıyor; özellikle başarısız
insert sonrası satır sayısının değişmediğini doğrulayan rollback testi önemli."

---

## Slayt 10 — CI

`.github/workflows/ci.yml` — 4 iş:

1. **shellcheck** — tüm scriptler
2. **build-and-test** — derleme + unit + PostgreSQL servisli entegrasyon
3. **docker-image** — imaj derleme + smoke test
4. **end-to-end** — `start.sh` iki kez, CRUD, `stop.sh` sonrası kalıcılık, `reset.sh`

**Not:** "CI, değerlendiricinin yapacaklarını birebir tekrarlıyor; yani yeşil
pipeline aynı zamanda kabul testinin geçtiği anlamına geliyor."

---

## Slayt 11 — GitHub süreci

- Branch modeli: `main` ← `develop` ← `feature/*`
- Her değişiklik PR ile; `main`'e doğrudan commit yok
- Issue → branch → PR → review → merge
- Wiki: haftalık ilerleme notları
- Projects board: TODO / In Progress / Done

**Not:** "Kod kadar süreç de değerlendiriliyor; bu yüzden her özelliği ayrı
issue ve PR olarak yürüttüm."

---

## Slayt 12 — Canlı demo

1. `./scripts/status.sh` — sağlık raporu
2. `./scripts/start.sh` — ikinci kez, idempotent
3. `./sis add ...` — kayıt ekle
4. `./sis list` — listele
5. `./sis update ...` — güncelle
6. `./sis delete ...` — sil
7. `./scripts/stop.sh && ./scripts/start.sh` — veri duruyor
8. `./sis get --id 9999` — çıkış kodu 3

**Not:** Demo sırasında komutları yavaş yazın ve çıktıyı gösterin; her adımda
ne olduğunu bir cümleyle açıklayın.

---

## Slayt 13 — Karşılaşılan zorluklar

| Zorluk | Çözüm |
|---|---|
| Ubuntu 22.04'te libpqxx **6.4.5** (7.x değil) | `pqxx::connection` bir `using` alias; forward declaration kaldırıldı, `<pqxx/connection>` include edildi |
| `postgres:latest` (18+) `PGDATA` yolu değişti | `PGDATA=/var/lib/postgresql/data/pgdata` ile sabitlendi |
| `docker exec -i` betiğin stdin'ini tüketiyordu | CLI stdin okumadığı için `-i` kaldırıldı |
| `.env` dışarıdan verilen değişkeni eziyordu | `.env` artık `source` edilmiyor; yalnızca tanımsız değişkenler yükleniyor |

**Not:** "Bu dört hata da test sırasında ortaya çıktı; her biri için nedeni ve
çözümü commit mesajlarında ve wiki'de kayıtlı."

---

## Slayt 14 — Öğrenilenler

- Konteyner orkestrasyonunu araç olmadan yazmak, araçların ne yaptığını öğretiyor
- Veri bütünlüğü iki katmanda: uygulama doğrulaması + SQL kısıtları
- Anlamlı çıkış kodları, otomasyonun temeli
- Testler, kütüphane sürüm farklarını erken yakalıyor
- Dokümantasyon, teslimin parçası

**Not:** "En çok zorlandığım kısım libpqxx sürüm farkıydı; ama testler sayesinde
sorunu erken gördüm."

---

## Slayt 15 — Sorular

**Teşekkürler.**

- GitHub: `github.com/hmzrn65/sis-project`
- Docker Hub: `hub.docker.com/r/hmzrn/sis-project-app`
- İletişim: `hamza.eren@stu.fbu.edu.tr`

**Not:** Sorulara geçmeden önce repoyu ve Docker Hub sayfasını ekranda açık
bırakın; istenirse canlı gösterin.

---

## Sunum öncesi kontrol listesi

- [ ] VM açık, `./scripts/start.sh` çalıştırılmış, `./scripts/status.sh` yeşil
- [ ] Demo verisi yüklü (`./sis list` dolu)
- [ ] GitHub Actions sayfası açık ve son çalışma yeşil
- [ ] Docker Hub sayfası açık
- [ ] Terminal yazı boyutu büyütülmüş
- [ ] Yedek: `docs/presentation/DEMO.md` çıktıları ekran görüntüsü olarak
- [ ] İnternet yoksa demo tamamen yerel çalışır (imaj ve volume hazır)
