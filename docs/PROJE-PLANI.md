# Sistem Programlama Dönem Projesi — Uygulama Planı

> **Proje:** Docker konteynerlerinde çalışan, PostgreSQL'e bağlanan C++ CLI Öğrenci Bilgi Sistemi (SIS)
> **Teslim:** 18 Aralık 2026 · **Sunum:** 22–29 Aralık 2026
> **Çalışma biçimi:** Windows'ta kod + Git; Ubuntu VirtualBox VM'de Docker/build/test.
> Bu belge canlı bir plandır; her hafta sonu güncellenip GitHub Wiki'ye taşınacaktır.
>
> **Uygulama notu (4 Aralık 2026):** Plan proje başında hazırlandı. GitHub hesabı
> `hmzrn65`, Docker Hub hesabı `hmzrn` olarak kullanıldı; güncel durum README ve
> `docs/weekly/` notlarındadır.

---

## 0. Kısa Özet

Yapacağımız sistem iki Docker konteynerinden oluşur:

1. **`sis-db`** — resmî PostgreSQL imajı, named volume ile kalıcı veri.
2. **`sis-app`** — kendi `Dockerfile`'ımızla derlenen C++ CLI uygulaması; aynı özel bridge network üzerinden DB'ye bağlanır.

Kullanıcı komutları host'taki `./sis` wrapper'ı ile çalışır:

```bash
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis list
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis delete --id 1001
```

Konteynerleri **Docker Compose olmadan**, Bash script'leriyle yöneteceğiz:

```text
scripts/start.sh   → network + volume + DB + image build + app container + şema kontrolü
scripts/stop.sh    → app/db container'larını ve network'ü kaldırır (volume kalır)
scripts/reset.sh   → stop + volume'ü de siler (tam temiz başlangıç)
scripts/status.sh  → container/network/volume/image durumunu gösterir
scripts/push.sh    → app image'ini Docker Hub'a push eder
```

**Neden bu mimari?** `start.sh`'nin “uygulama container'ını çalıştırır” şartını karşılar; her CLI komutunda yeni container açma maliyeti olmaz; DB host'a port açmadan yalnızca özel ağdan erişilir; volume sayesinde `stop.sh` sonrası veri korunur.

---

## 1. Değerlendirme Haritası

| # | Kriter | Puan | Hocanın kontrolü | Bizim kanıtımız |
|---|---|---:|---|---|
| 1 | GitHub etkinliği ve süreç yönetimi | 20 | Insights + PR/Issue listesi | 20+ commit, 8+ issue, 6+ PR, 5+ review, 10+ wiki, 15+ board |
| 2 | Bash + Docker orchestration | 15 | `start.sh` iki kez, `stop.sh`/`reset.sh`, `shellcheck` | Idempotent script'ler, temiz shellcheck, volume/network testi |
| 3 | C++ uygulaması | 25 | Canlı CRUD + test komutu | 4 CRUD, transaction, 10+ test, anlamlı hata mesajları |
| 4 | CI/CD + Docker Hub + dokümantasyon | 10 | Actions yeşil + public image + 3 doküman | `ci.yml`, `v1.0` image, README/INSTALL/MANUAL |
| 5 | Sunum ve canlı demo | 30 | `start.sh` + bir CRUD döngüsü + Q&A | Slaytlar, demo script, prova, Q&A hazırlığı |

**Kritik eşikler:**
- 18 Aralık'tan sonra teslim → **max 50 puan**.
- Sunuma katılmamak → **0 puan**.
- `docker-compose.yml` bulunması → Bash/Docker kriterinden **0**.
- Docker Hub imajı **public** olmalı ve link **README.md**'de olmalı.

---

## 2. Mimari

### 2.1 Bileşenler

```text
Windows (yazma + Git)
   │  git push
   ▼
GitHub (public repo)
   │  git clone / git pull
   ▼
Ubuntu VM (VirtualBox)
   └── Docker network: sis-net (private bridge)
        ├── sis-db   postgres:16-alpine
        │     └── volume: sis-db-data  → /var/lib/postgresql/data
        └── sis-app  hmzrn/sis-project-app:v1.0
              └── ./sis ...  →  docker exec -i sis-app sis ...
```

- **Network:** Kullanıcı tanımlı bridge (`sis-net`). Docker'ın gömülü DNS'i sayesinde app, DB'ye `sis-db:5432` adresiyle bağlanır.
- **Volume:** `sis-db-data`. `stop.sh` volume'ü silmez; `reset.sh` siler.
- **DB portu host'a açılmaz.** Sadece `sis-app` erişir. Gerekirse hata ayıklama için geçici `-p 5432:5432` eklenebilir; varsayılan değil.
- **App container:** `sleep infinity` ile ayakta tutulur; CLI komutları `docker exec` ile çalışır. Böylece `start.sh` uygulama container'ını çalıştırır ve her komut hızlıdır.

### 2.2 Container yaşam döngüsü

`start.sh` adımları:

1. `.env` dosyasını yükle; zorunlu değişkenleri doğrula.
2. `sis-net` yoksa oluştur; varsa yeniden kullan.
3. `sis-db-data` volume'ü yoksa oluştur.
4. `sis-db` yoksa `docker run`; varsa `docker start`. (İkinci çalıştırmada aynı DB'yi kullanır.)
5. `docker exec sis-db pg_isready ...` ile en fazla 30 sn bekle.
6. `docker build` ile app image'ini derle (Docker cache sayesinde hızlı).
7. `sis-app` varsa kaldır, güncel image ile yeniden çalıştır (`sleep infinity`).
8. `docker exec sis-app sis init` ile şemayı idempotent şekilde oluştur/doğrula.
9. Durumu yazdır: container'lar, network, volume, image.

`stop.sh`: app + db container'larını durdurup kaldırır, `sis-net`'i kaldırır; **volume korunur**.
`reset.sh`: `stop.sh` + `sis-db-data` volume'ünü kaldırır; tam temiz başlangıç.
`status.sh`: `docker ps -a`, network, volume ve image bilgisini gösterir; hiçbir şey yoksa da hata vermez.
`push.sh`: image'i `v1.0` ve `latest` etiketleriyle Docker Hub'a gönderir.

### 2.3 Neden bu kararlar?

| Karar | Neden | Alternatif / not |
|---|---|---|
| Kalıcı `sis-app` + `docker exec` | `start.sh` app container'ını çalıştırır; komutlar hızlı; demo sırasında container açma gecikmesi yok | Her komutta `docker run --rm` daha yavaş; start.sh'nin “app çalıştırma” şartı zayıflar |
| DB'yi host'a açmamak | Saldırı yüzeyi küçük; özel ağ izolasyonu gösterilir | Debug için geçici port publish edilebilir |
| `postgres:16-alpine` | Sürüm sabit → tekrarlanabilir build; küçük image | Yönergede `postgres:latest` yazıyor; `.env`'de `POSTGRES_IMAGE` ile değiştirilebilir yapacağız |
| Named volume | `stop.sh` sonrası veri kalır; `reset.sh` temizler | Bind mount host'a bağımlı, taşınabilir değil |
| Şemayı app'in `init` komutu oluşturur | `CREATE TABLE IF NOT EXISTS` → start tekrar çalışabilir; tek kaynak `db/schema.sql` | Sadece `docker-entrypoint-initdb.d` kullanmak volume ilk oluştuğunda çalışır, sonradan değişiklikleri uygulamaz |
| Parametreli sorgular (`exec_params` / `pqxx::params`) | SQL injection'ı engeller; tip güvenliği | String birleştirme **yasak** |
| Multi-stage Docker | Runtime image'da derleyici yok; daha küçük ve güvenli | Tek stage daha basit ama büyük |
| `set -Eeuo pipefail` + `ERR` trap | Hata anında satır numarası; sessiz hata yok | `set -e` tek başına bazı hataları kaçırır |
| CI'da Postgres service | Gerçek DB ile integration test; mock yok | Sadece unit test CI'da yetersiz |

### 2.4 Veri modeli

```sql
CREATE TABLE IF NOT EXISTS students (
    id          BIGINT PRIMARY KEY,
    name        VARCHAR(100) NOT NULL,
    surname     VARCHAR(100) NOT NULL,
    department  VARCHAR(100) NOT NULL,
    email       VARCHAR(254) NOT NULL UNIQUE,
    created_at  TIMESTAMPTZ NOT NULL DEFAULT now(),
    updated_at  TIMESTAMPTZ NOT NULL DEFAULT now()
);

CREATE INDEX IF NOT EXISTS idx_students_department
    ON students (department);
```

- E-posta uygulama tarafında küçük harfe çevrilir; DB'de `UNIQUE`.
- `updated_at` her update'te `now()` yapılır.
- ID kullanıcı tarafından verilir (yönergedeki `--id 1001` örneği); pozitif tam sayı olmalı.
- Şema hem `db/schema.sql` hem de C++ binary'ye gömülü olacak (CMake `configure_file` ile tek kaynak).

### 2.5 CLI sözleşmesi

| Komut | Zorunlu | İsteğe bağlı | Çıktı |
|---|---|---|---|
| `sis add` | `--id`, `--name`, `--surname`, `--dept`, `--email` | — | `Student added: 1001` |
| `sis list` | — | `--dept CSE` | Tablo |
| `sis get` | `--id` | — | Öğrenci detayı |
| `sis update` | `--id` | en az bir alan (`--name`, `--surname`, `--dept`, `--email`) | `Student updated: 1001` |
| `sis delete` | `--id` | — | `Student deleted: 1001` |
| `sis init` | — | — | `Database schema ready.` |
| `sis --version` | — | — | `sis 1.0.0` |
| `sis help [komut]` | — | — | Yardım |

**Exit code'lar:**

| Kod | Anlam |
|---:|---|
| 0 | Başarılı |
| 2 | Kullanım / doğrulama hatası |
| 3 | Kayıt bulunamadı |
| 4 | Veritabanı / bağlantı hatası |
| 5 | Çakışma (duplicate ID veya e-posta) |
| 1 | Beklenmeyen hata |

### 2.6 Hata ve log stratejisi

- `SisError` tabanlı hiyerarşi: `UsageError`, `ValidationError`, `NotFoundError`, `DatabaseError`, `ConflictError`.
- `main`/`App` yakalar; kullanıcıya `error: ...` yazar; uygun exit code döner.
- `Logger`: UTC ISO-8601 zaman damgası, seviye (`DEBUG/INFO/WARN/ERROR`), mesaj. Varsayılan `stderr`; `SIS_LOG_FILE` verilirse dosyaya da yazar.
- Docker logları: `docker logs sis-app`, `docker logs sis-db`.
- Şifre asla loglanmaz.

---

## 3. Repo Yapısı

```text
sis-project/
├── .github/
│   ├── workflows/ci.yml
│   ├── ISSUE_TEMPLATE/bug_report.md
│   ├── ISSUE_TEMPLATE/feature_request.md
│   └── pull_request_template.md
├── cmake/
│   └── schema_sql.hpp.in
├── db/
│   └── schema.sql
├── docs/
│   ├── PROJE-PLANI.md
│   ├── presentation.md
│   ├── demo-script.md
│   ├── qa.md
│   └── weekly/
│       ├── week1.md
│       ├── week2.md
│       └── week3.md
├── include/sis/
│   ├── app.hpp
│   ├── cli.hpp
│   ├── database.hpp
│   ├── errors.hpp
│   ├── logger.hpp
│   ├── student.hpp
│   └── validation.hpp
├── scripts/
│   ├── check-env.sh
│   ├── start.sh
│   ├── stop.sh
│   ├── reset.sh
│   ├── status.sh
│   └── push.sh
├── src/
│   ├── app.cpp
│   ├── cli.cpp
│   ├── database.cpp
│   ├── logger.cpp
│   ├── main.cpp
│   └── validation.cpp
├── tests/
│   ├── test_framework.hpp
│   ├── test_validation.cpp
│   └── test_database.cpp
├── .dockerignore
├── .env.example
├── .gitattributes
├── .gitignore
├── CMakeLists.txt
├── Dockerfile
├── INSTALL.md
├── LICENSE
├── MANUAL.md
├── README.md
└── sis
```

> `scripts/check-env.sh` bizim ek teşhis aracımız; yönergedeki zorunlu beş script'e ek olarak durabilir.

---

## 4. 17 Günlük Plan (1–18 Aralık 2026)

> Her gün 2–3 saat hedef. Yetişemezsek 8 ve 17 Aralık buffer günleri.
> Kural: **her gün en az 1 anlamlı commit**; iş bitince PR; PR merge edilmeden yeni işe başlamamak.

| Tarih | Odak | Somut çıktı | GitHub activity |
|---|---|---|---|
| **1 Ara (bugün)** | Ortam + iskelet | VM check; repo; README/LICENSE/.gitignore; `.env.example`; klasör yapısı; issue/PR planı | 5+ commit, 3 issue, 2 PR |
| **2 Ara** | Week 1 check-in | Repo düzeni; branch protection; Project board; Week 1 wiki notu | Wiki + board |
| **3 Ara** | Dockerfile | Multi-stage build; `docker build` başarılı; `--version` smoke test | 3+ commit, PR |
| **4 Ara** | start.sh | Network/volume/DB/pg_isready/image/app/init; ilk çalıştırma | 4+ commit, issue #4 |
| **5 Ara** | Idempotency + stop/status | `start.sh` iki kez; `stop.sh`; `status.sh`; shellcheck | PR + review |
| **6 Ara** | reset.sh + kalıcılık | `stop → start` veri kalır; `reset → start` temiz DB | PR + test notu |
| **7 Ara** | Docker Hub | Docker Hub hesabı (okul e-postası); `push.sh`; public image; README linki | PR + wiki |
| **8 Ara** | Week 2 buffer | Tüm scriptlerin shellcheck temizliği; uçtan uca test; eksik düzeltme | Commit + board |
| **9 Ara** | Week 2 check-in | Docker/Bash tamam; Week 2 wiki; check-in gönderimi | Wiki + issue kapatma |
| **10 Ara** | C++ çekirdek | CMake; `Student`; validation; logger; unit test iskeleti | PR + 4 commit |
| **11 Ara** | DB katmanı | `schema.sql`; `Database`; `add/get/list`; integration testler | PR + issue |
| **12 Ara** | update/delete + transaction | `update/delete`; hata eşleme; rollback testi | PR + review |
| **13 Ara** | CLI + logging | Tüm komutlar; help; exit code'lar; log çıktısı; manuel test | PR + 3 commit |
| **14 Ara** | Testler + CI | 10+ test; `ci.yml`; shellcheck + build + Postgres service + Docker build | PR + issue |
| **15 Ara** | CI yeşil + doküman | Actions green; README/INSTALL/MANUAL; Docker Hub final image | PR + wiki |
| **16 Ara** | Release + sunum | `v1.0` tag; release notes; slaytlar; demo script; Q&A | PR + release |
| **17 Ara** | Genel prova | Temiz clone → start → CRUD → stop → reset; zip; yedek plan | Son commit'ler |
| **18 Ara** | Teslim | Blackboard zip + repo URL + Docker Hub linki; son kontrol | Release doğrulama |
| **22–29 Ara** | Sunum | Slayt + canlı demo + Q&A | — |

### Günlük "bitti" tanımı
- Kod çalışıyor ve commit'lendi.
- İlgili issue kapatıldı veya PR bağlandı.
- README/wiki'de kısa not var.
- Ertesi günün ilk işi yazıldı (board).

---

## 5. GitHub Süreci (20 puan)

### 5.1 Branch ve PR akışı

```text
main        → sadece release PR'ı ile güncellenir (korumalı)
develop     → günlük entegrasyon (korumalı)
feature/*   → her iş için kısa ömürlü branch
```

Akış:
1. Issue aç (`gh issue create` veya web).
2. `git switch develop && git pull`
3. `git switch -c feature/kisa-ad`
4. Küçük commit'ler (Conventional Commits).
5. `git push -u origin feature/kisa-ad`
6. PR aç → `develop`; self-review checklist'ini doldur.
7. CI yeşilse merge (squash veya merge commit).
8. Issue'yu kapat; board'u `Done`'a taşı.

**Doğrudan `main`/`develop`'a push yasak.** İlk repo kurulumu istisnadır; sonrasında branch protection açılır.

### 5.2 Issue listesi (12 adet — minimum 8)

| # | Başlık | Kabul kriteri |
|---:|---|---|
| 1 | Development environment and VM readiness | Ubuntu'da Docker, CMake, g++, libpqxx, shellcheck çalışıyor |
| 2 | Repository skeleton and initial documentation | Klasörler, README, LICENSE, .gitignore, .env.example |
| 3 | Dockerfile for C++ application | Multi-stage build; `docker run --rm image --version` |
| 4 | Idempotent start.sh with network/volume/DB readiness | İki kez çalışır; `pg_isready` bekler; app ayağa kalkar |
| 5 | stop.sh and status.sh | Container/network temizliği; durum çıktısı |
| 6 | reset.sh and data persistence test | `stop→start` veri korur; `reset` volume'ü siler |
| 7 | push.sh and public Docker Hub image | `v1.0` + `latest` public; README linki |
| 8 | C++ validation and logging layer | Geçersiz ID/e-posta/boş alan reddedilir; log yazılır |
| 9 | PostgreSQL schema and libpqxx CRUD | add/get/list/update/delete çalışır |
| 10 | Transactions and error handling tests | Rollback kanıtı; duplicate/not-found hataları |
| 11 | GitHub Actions CI with PostgreSQL service | Build + unit + integration + Docker build yeşil |
| 12 | Documentation, release v1.0 and presentation | README/INSTALL/MANUAL; tag; slayt/demo |

### 5.3 PR listesi (10 adet — minimum 6)

| # | Branch → hedef | İçerik |
|---:|---|---|
| 1 | `feature/repo-skeleton` → `develop` | README, LICENSE, .gitignore, klasörler |
| 2 | `feature/bash-skeleton` → `develop` | Script iskeletleri + `.env.example` |
| 3 | `feature/dockerfile` → `develop` | Dockerfile + build doğrulaması |
| 4 | `feature/start-orchestration` → `develop` | start.sh tam sürüm |
| 5 | `feature/stop-status-reset` → `develop` | stop/status/reset + shellcheck |
| 6 | `feature/push-dockerhub` → `develop` | push.sh + image |
| 7 | `feature/cpp-core` → `develop` | CMake, validation, logger, student |
| 8 | `feature/cpp-crud` → `develop` | Database + CLI + transaction |
| 9 | `feature/tests-ci` → `develop` | Testler + ci.yml |
| 10 | `feature/docs-release` → `develop` | Dokümanlar + release |
| 11 | `develop` → `main` | `v1.0` release PR'ı |

> 11 PR, minimum 6'yı rahatça karşılar. Her PR'da en az bir self-review yorumu olacak.

### 5.4 Commit planı (25+)

Örnek commit mesajları (gerçek işe göre uyarlanacak):

```text
chore: initialize repository structure
docs: add project overview and architecture
chore: add gitignore, gitattributes and env example
docs: add license and installation skeleton
feat(scripts): add initial start/stop skeletons
feat(docker): add multi-stage C++ application image
feat(scripts): create network and volume idempotently
feat(scripts): wait for PostgreSQL with pg_isready
feat(scripts): run application container on private network
feat(scripts): add stop and status scripts
feat(scripts): add reset script with volume cleanup
test(scripts): verify start is idempotent
feat(scripts): add Docker Hub push script
docs: document Docker Hub image and usage
feat(cpp): add CMake build and project skeleton
feat(cpp): add student model and input validation
feat(cpp): add timestamped logger
feat(db): add schema and libpqxx connection layer
feat(db): implement add and get operations
feat(db): implement list with department filter
feat(db): implement update with transaction
feat(db): implement delete with not-found handling
feat(cli): add argument parser and help output
feat(cli): map errors to meaningful exit codes
test(cpp): add validation unit tests
test(db): add integration tests with cleanup
test(db): verify transaction rollback on duplicate
ci: add GitHub Actions build and test pipeline
ci: add PostgreSQL service for integration tests
docs: add README, INSTALL and MANUAL
docs: add presentation outline and demo script
chore: release v1.0
```

**Kural:** Her commit tek bir mantıksal değişiklik; `fix`, `docs`, `test`, `ci` ayrı. “Son dakika tek dev commit” yapmıyoruz.

### 5.5 Wiki (10+ düzenleme)

1. `Home`
2. `Architecture`
3. `Docker-Network-and-Volume`
4. `Bash-Orchestration`
5. `Database-Schema`
6. `CLI-Usage`
7. `Testing`
8. `CI-CD`
9. `Troubleshooting`
10. `Weekly-1`
11. `Weekly-2`
12. `Weekly-3`
13. `Presentation`

Her hafta sonu ilgili weekly sayfası güncellenir; bu hem 10+ wiki edit hem de “weekly progress note” şartını karşılar.

### 5.6 Project board

Kolonlar: **Backlog → Ready → In Progress → Review → Done**

- 12 issue kartı.
- Her gün en az 1 kart hareketi (15+ update).
- Milestone'lar: `Week 1`, `Week 2`, `Week 3`, `v1.0`.
- Labels: `docker`, `bash`, `cpp`, `db`, `test`, `ci`, `docs`, `bug`.

### 5.7 Self-review checklist (her PR'da)

```markdown
- [ ] Kod build ediliyor ve ilgili testler geçiyor.
- [ ] shellcheck scripts/*.sh temiz.
- [ ] Yeni davranış için test eklendi/güncellendi.
- [ ] Hata mesajları anlamlı; exit code doğru.
- [ ] README/wiki etkilenen yerler güncellendi.
- [ ] `.env`, şifre veya build çıktısı commit'lenmedi.
- [ ] Commit mesajları Conventional Commits formatında.
```

### 5.8 Koruma ve release

- GitHub → Settings → Branches: `main` ve `develop` için “Require a pull request before merging”; en az 1 onay (self-review yorumu sayılmaz ama süreç kanıtı olur).
- `v1.0` annotated tag + GitHub Release notları.
- README'ye Docker Hub linki: `https://hub.docker.com/r/hmzrn/sis-project-app`.

---

## 6. Test Planı

### 6.1 Unit testler (DB gerekmez)

`tests/test_validation.cpp` — en az 12 kontrol:

1. Geçerli ID kabul edilir.
2. `0` ve negatif ID reddedilir.
3. Numerik olmayan ID reddedilir (CLI).
4. Geçerli ad kabul edilir.
5. Boş/whitespace ad reddedilir.
6. 100 karakterden uzun ad reddedilir.
7. Kontrol karakteri içeren ad reddedilir.
8. Geçerli e-posta kabul edilir.
9. `@` olmayan e-posta reddedilir.
10. Domain'de nokta olmayan e-posta reddedilir.
11. Boşluk içeren e-posta reddedilir.
12. E-posta küçük harfe normalize edilir.
13. Boş department reddedilir.
14. Baş/son boşluklar trim edilir.

### 6.2 Integration testler (gerçek PostgreSQL)

`tests/test_database.cpp` — `SIS_INTEGRATION=1` iken çalışır; yoksa “skip” eder.

1. Şema oluşturma idempotent (iki kez `ensure_schema`).
2. `add` + `get` doğru veri.
3. `list` tüm kayıtlar.
4. `list --dept` filtresi.
5. `update` alanları değiştirir.
6. `update` olmayan ID → not found.
7. `delete` kaydı siler.
8. `delete` olmayan ID → not found.
9. Duplicate ID → conflict.
10. Duplicate e-posta → conflict.
11. Başarısız insert sonrası `count` değişmez (transaction rollback).
12. Testler `900001+` ID aralığı kullanır ve sonunda temizler.

### 6.3 Manuel kabul testleri (rubric provası)

```bash
./scripts/start.sh          # 1. kez
./scripts/start.sh          # 2. kez → hata yok
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis list
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis get --id 1001
./sis delete --id 1001
./sis list                  # boş
./scripts/stop.sh
./scripts/start.sh          # volume sayesinde veri kalıcı mı? (silmeden önce ekle)
./scripts/reset.sh
./scripts/start.sh          # temiz DB
shellcheck scripts/*.sh sis
```

### 6.4 CI işleri

`.github/workflows/ci.yml`:
- **lint**: `shellcheck scripts/*.sh sis`
- **build-test**: Ubuntu + `libpqxx-dev` + CMake; unit testler; Postgres service ile integration testler.
- **docker**: `docker build`; `docker run --rm image --version`.
- **smoke (opsiyonel ama güçlü)**: `start.sh` iki kez + bir CRUD döngüsü + `stop.sh`. Bu, rubric'deki orchestration kontrolünün aynısıdır.

CI, `main` ve `develop`'a push ile PR'larda çalışır; concurrency ile eski run'lar iptal edilir.

---

## 7. VM ve Geliştirme Ortamı

### 7.1 Mevcut durum

- VirtualBox **7.2.20** kurulu.
- VM adı: **`CENG303-Ubuntu`** (Ubuntu 64-bit, 6 GB RAM, 4 CPU).
- VM kapalı; NAT + SSH port yönlendirmesi var: `127.0.0.1:2222 → guest:22`.
- Windows'ta Git var; WSL/Docker/CMake/g++ yok. **Docker ve derleyici VM içinde olacak.**

### 7.2 Önce VM'i doğrula

VM'i başlat, Ubuntu'ya gir, proje klasörünü aç ve şunu çalıştır:

```bash
bash scripts/check-env.sh
```

Çıktıyı bana gönder. Script şunları kontrol eder: Ubuntu sürümü, RAM/disk, Git, Docker, CMake, g++, make, shellcheck, libpqxx, Docker daemon, internet, Guest Additions.

### 7.3 VM'de kurulacaklar

Ubuntu 22.04/24.04 için:

```bash
sudo apt update
sudo apt install -y git build-essential cmake libpqxx-dev shellcheck curl ca-certificates

# Docker (Ubuntu resmi repo — basit yol)
sudo apt install -y docker.io
sudo systemctl enable --now docker
sudo usermod -aG docker "$USER"
newgrp docker          # veya oturumu kapat/aç
docker run hello-world
```

Docker'ın resmi reposundan güncel sürüm istenirse:

```bash
sudo install -m 0755 -d /etc/apt/keyrings
curl -fsSL https://download.docker.com/linux/ubuntu/gpg | \
  sudo gpg --dearmor -o /etc/apt/keyrings/docker.gpg
sudo chmod a+r /etc/apt/keyrings/docker.gpg
echo "deb [arch=$(dpkg --print-architecture) signed-by=/etc/apt/keyrings/docker.gpg] \
https://download.docker.com/linux/ubuntu $(. /etc/os-release && echo "$VERSION_CODENAME") stable" | \
  sudo tee /etc/apt/sources.list.d/docker.list > /dev/null
sudo apt update
sudo apt install -y docker-ce docker-ce-cli containerd.io
sudo usermod -aG docker "$USER"
newgrp docker
docker run hello-world
```

> **Not:** `docker-compose-plugin` **kurulmayacak**; projede Compose yasak.

### 7.4 Windows ↔ VM iş akışı

En temiz yol **Git üzerinden**:

1. Windows'ta kodu yaz, commit et, GitHub'a push et.
2. VM'de ilk kez: `git clone https://github.com/<github-user>/sis-project.git`
3. Sonraki güncellemeler: `cd ~/sis-project && git pull`
4. VM'de build/test/run.
5. VM'de değişiklik yapman gerekirse: commit + push (SSH key/PAT gerekir) veya değişikliği Windows'a kopyala.

Alternatif: VM'de SSH sunucusu varsa Windows'tan `scp -P 2222 -r ...` ile kopyalamak. Ama Git akışı hem yedek hem GitHub activity için daha iyi.

### 7.5 Doğrulama

VM'de sırasıyla:

```bash
git --version
docker run --rm hello-world
cmake --version
g++ --version
pkg-config --modversion libpqxx
shellcheck --version
```

Hepsi çalışıyorsa ortam hazır.

---

## 8. Riskler ve Önlemler

| Risk | Olasılık | Etki | Önlem |
|---|---|---|---|
| VM'de Docker yok / daemon çalışmıyor | Yüksek | Yüksek | `check-env.sh`; `docker.io` kur; `usermod -aG docker`; VM'i yeniden başlat |
| VM diski yetersiz | Orta | Yüksek | `df -h`; apt cache temizliği; en az 15–20 GB boş alan |
| libpqxx sürüm uyumsuzluğu | Orta | Orta | Ubuntu 22.04+; CMake'te `pkg-config` fallback; API'yi 7.x'e göre yaz |
| CRLF satır sonu Bash script'lerini bozar | Orta | Yüksek | `.gitattributes` (`*.sh text eol=lf`); gerekirse `dos2unix` |
| `start.sh` ikinci çalıştırmada patlar | Orta | Yüksek | `docker inspect` kontrolleri; `CREATE IF NOT EXISTS`; iki kez test |
| Docker Hub image public değil | Düşük | Yüksek | Repo settings → public; README'de link; `docker pull` ile doğrula |
| GitHub activity son güne kalır | Yüksek | Yüksek | Günlük commit; her iş issue/PR; 8 ve 17 Aralık buffer |
| CI'da Postgres service hazır değil | Orta | Orta | `pg_isready` health check; `services.options` |
| Sunumda demo bozulur | Orta | Çok yüksek | Önceden prova; yedek ekran görüntüleri/video; `reset.sh` ile temiz başlangıç |
| Zaman yetmez | Orta | Yüksek | MVP sırası: Docker/Bash → CRUD → testler → CI → docs → süslemeler |

---

## 9. Definition of Done (Teslim Kontrol Listesi)

### Teknik
- [ ] `./scripts/start.sh` temiz VM'de çalışıyor.
- [ ] Aynı script ikinci kez hatasız çalışıyor (idempotent).
- [ ] `./sis add/list/get/update/delete` çalışıyor.
- [ ] `./scripts/stop.sh` container'ları ve network'ü kaldırıyor; volume kalıyor.
- [ ] `stop → start` sonrası veri duruyor.
- [ ] `./scripts/reset.sh` volume'ü siliyor; `start` temiz DB kuruyor.
- [ ] `./scripts/status.sh` anlamlı çıktı veriyor.
- [ ] `shellcheck scripts/*.sh sis` temiz.
- [ ] `ctest` / test komutu tüm testleri geçiyor.
- [ ] Transaction rollback testi kanıtlı.
- [ ] `docker-compose.yml` **yok**.

### GitHub / CI
- [ ] 20+ anlamlı commit.
- [ ] 8+ issue (açılıp kapanmış).
- [ ] 6+ PR (merge edilmiş).
- [ ] 5+ review/self-review yorumu.
- [ ] 10+ wiki düzenlemesi.
- [ ] 15+ project board hareketi.
- [ ] `main`, `develop`, `feature/*` branch düzeni.
- [ ] GitHub Actions son run **yeşil**.
- [ ] `v1.0` tag + release.

### Docker Hub / Doküman
- [ ] Public `sis-project-app:v1.0` ve `latest`.
- [ ] README'de Docker Hub linki.
- [ ] README.md, INSTALL.md, MANUAL.md eksiksiz.
- [ ] `.env.example` var; gerçek `.env` commit'lenmemiş.
- [ ] LICENSE ve `.gitignore` var.

### Teslim / Sunum
- [ ] Zip adı: `OGRENCI_NO - AD - SOYAD.zip`.
- [ ] Blackboard'a 18 Aralık'a kadar yüklendi.
- [ ] Sunum slaytları + demo script + Q&A hazır.
- [ ] Demo provası yapıldı; yedek plan var.
- [ ] 22–29 Aralık sunumuna katılım.

---

## 10. Sunum Planı (30 Puan)

### 10.1 Slayt akışı (10–12 slayt)

1. **Başlık** — proje adı, ad-soyad, öğrenci no, ders.
2. **Problem ve hedef** — neden SIS? Hangi gereksinimler?
3. **Mimari** — iki container, `sis-net`, volume, `./sis` wrapper.
4. **Docker kararları** — neden Compose yok, neden bridge network, neden named volume.
5. **Bash orchestration** — `start.sh` akışı; idempotency; `pg_isready`.
6. **C++ katmanları** — CLI → validation → App → Database → libpqxx.
7. **Transaction ve hata yönetimi** — `pqxx::work`, commit/rollback, exit code'lar.
8. **Testler** — unit + integration; rollback kanıtı.
9. **CI/CD + Docker Hub** — Actions job'ları, image tag'leri.
10. **Canlı demo** — komutlar (ayrı demo script).
11. **Zorluklar ve öğrendiklerim** — karşılaştığın 2–3 gerçek sorun + çözüm.
12. **Q&A** — teşekkür.

### 10.2 Demo script (5–7 dk)

```bash
./scripts/status.sh
./scripts/start.sh
./scripts/start.sh                 # idempotent
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis add --id 1002 --name Ayse --surname Demir --dept EEE --email ayse@school.edu
./sis list
./sis get --id 1001
./sis update --id 1001 --dept AI --email ali.yilmaz@school.edu
./sis list --dept AI
./sis delete --id 1002
./sis list
docker exec sis-app sis_unit_tests
docker exec sis-app env SIS_INTEGRATION=1 sis_integration_tests
./scripts/stop.sh
./scripts/start.sh                 # veri kalıcı
./sis list
./scripts/reset.sh
./scripts/start.sh                 # temiz
```

> Demo öncesi `./scripts/reset.sh` ile temiz başla; slaytta/terminalde yedek çıktı bulundur.

### 10.3 Q&A hazırlığı

- Neden Docker Compose kullanmadın? → Ödev kısıtı; script'lerle network/volume/readiness yönetimini göstermek.
- Neden app container'ı kalıcı? → `start.sh` app'i çalıştırır; CLI hızlı; `docker exec` ile komut.
- App DB'yi nasıl buluyor? → Kullanıcı tanımlı bridge network + Docker DNS (`sis-db`).
- Neden volume? → `stop` sonrası veri kalıcılığı; `reset` temiz başlangıç.
- Idempotency nasıl sağlandı? → `docker inspect` kontrolleri, `CREATE IF NOT EXISTS`, app container'ı yeniden oluşturma.
- Transaction nerede? → `pqxx::work`; hata durumunda commit yok → otomatik rollback.
- SQL injection nasıl engellendi? → `exec_params` / `pqxx::params`.
- Testler DB'yi nasıl kirletmiyor? → 900001+ ID aralığı + cleanup; integration testler `SIS_INTEGRATION=1` ile.
- CI'da DB nasıl? → GitHub Actions `services: postgres` + health check.
- Image neden multi-stage? → Runtime'da derleyici yok, küçük ve güvenli.
- Hata olursa? → Anlamlı mesaj + exit code; `docker logs`.
- Veri yedeği? → `docker exec sis-db pg_dump ...`.

---

## 11. Sonraki Adım

1. **VM'i aç**, proje klasörüne gir, `bash scripts/check-env.sh` çalıştır, çıktıyı gönder.
2. Şu bilgileri paylaş:
   - GitHub kullanıcı adı
   - Docker Hub kullanıcı adı: `hmzrn` (hesap açıldı)
   - Ad, soyad, öğrenci numarası (README/LICENSE/zip için)
   - Ubuntu sürümü (script çıktısında olacak)
3. Eksik paketleri VM'e kuralım; `docker run hello-world` doğrulansın.
4. Repo iskeletini oluşturup Week 1 issue/PR/commit'lerini başlatalım.
5. Her gün 1 commit + 1 board hareketi kuralını uygulayalım.

> **Not:** Bu plan, yönergedeki minimumları garanti edecek şekilde tasarlandı; ancak GitHub aktivitesi ve sunum bizzat senin yapman gereken kısımlar. Kodun her satırını birlikte açıklayacağız; sunumda “neden böyle yaptım” sorusuna rahat cevap vereceksin.
