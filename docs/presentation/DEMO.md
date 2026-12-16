# Demo Senaryosu

Toplam süre: **5–6 dakika**. Amaç: iki konteynerli yapının, CRUD'ın, kalıcılığın
ve hata yönetiminin çalıştığını göstermek.

> İpucu: Terminal yazı boyutunu büyütün, komutları tek tek yazın ve her komuttan
> sonra bir cümleyle ne olduğunu söyleyin. Çıktıları hızlı geçmeyin.

---

## 0. Ön hazırlık (sunumdan 10 dakika önce)

```bash
cd ~/sis-project
./scripts/start.sh
./scripts/status.sh
```

`status.sh` şu satırı göstermeli: `All services are healthy.`

Demo verisini yükleyin (sunum sırasında tekrar eklenecekse bu adımı atlayın):

```bash
./sis add --id 1001 --name Ali    --surname Yilmaz --dept CSE --email ali@school.edu
./sis add --id 1002 --name Ayse   --surname Demir  --dept EEE --email ayse@school.edu
./sis add --id 1003 --name Mehmet --surname Kaya   --dept CSE --email mehmet@school.edu
```

Yedek olarak bu dosyadaki çıktıların ekran görüntüsünü alın.

> Önceki provadan kalan kayıt olabilir; temiz başlamak için `./sis delete --id 2001`
> (veya `./scripts/reset.sh --force && ./scripts/start.sh`) ile sıfırlayın.

---

## 1. Durum raporu (30 sn)

```bash
./scripts/status.sh
```

Beklenen:

```
SIS status
==========
  network  sis-net              present
  volume   sis-db-data          present
  db       sis-db               running (health: healthy)
  app      sis-app              running (hmzrn/sis-project-app:v1.0)
  database sis                  accepting connections
  schema   students             ready, 3 row(s)

All services are healthy.
```

**Anlatım:** "İki konteyner, özel ağ ve named volume yerinde. Veritabanı
portu host'a açık değil; erişim yalnızca uygulama konteyneri üzerinden."

---

## 2. İdempotanlık (40 sn)

```bash
./scripts/start.sh
```

Beklenen (özet):

```
==> Network sis-net already exists
==> Database container sis-db is already running
==> PostgreSQL is ready
==> Application image hmzrn/sis-project-app:v1.0 already exists
==> Application container sis-app is already running
==> SIS is ready. Try: ./sis list
```

**Anlatım:** "İkinci çalıştırma hiçbir şeyi yeniden oluşturmuyor; her adım önce
mevcut durumu kontrol ediyor. Değerlendirme de bunu istiyor."

---

## 3. Kayıt ekleme (40 sn)

```bash
./sis add --id 2001 --name Zeynep --surname Arslan --dept AI --email zeynep@school.edu
```

Beklenen:

```
Student added: 2001
2026-12-04T11:50:00Z [INFO] student added id=2001
```

**Anlatım:** "Ekleme tek bir transaction içinde. Aynı id veya e-posta ile
tekrar denersem 5 koduyla çakışma hatası alırım."

İsteğe bağlı olarak çakışmayı gösterin:

```bash
./sis add --id 2001 --name Baska --surname Kisi --dept AI --email other@school.edu
echo $?
```

Beklenen: `error: student id or email already exists` ve `5`.

---

## 4. Listeleme ve filtre (30 sn)

```bash
./sis list
./sis list --dept CSE
```

Beklenen:

```
ID      NAME              SURNAME           DEPARTMENT    EMAIL
----------------------------------------------------------------------------------------
1001    Ali               Yilmaz            CSE           ali@school.edu
1002    Ayse              Demir             EEE           ayse@school.edu
1003    Mehmet            Kaya              CSE           mehmet@school.edu
2001    Zeynep            Arslan            AI            zeynep@school.edu
```

**Anlatım:** "Bölüm filtresi indeksli kolonda çalışıyor; `department` için
ayrı bir index var."

---

## 5. Güncelleme (40 sn)

```bash
./sis get --id 2001
./sis update --id 2001 --dept CSE --email zeynep.arslan@school.edu
./sis get --id 2001
```

Beklenen:

```
Student updated: 2001
ID:         2001
Name:       Zeynep
Surname:    Arslan
Department: CSE
Email:      zeynep.arslan@school.edu
```

**Anlatım:** "Yalnızca verdiğim alanlar değişiyor; diğerleri korunuyor.
Güncelleme de tek transaction ve `RETURNING id` ile satırın gerçekten
değiştiğini doğruluyor."

---

## 6. Silme ve doğrulama (30 sn)

```bash
./sis delete --id 2001
./sis get --id 2001; echo "exit=$?"
```

Beklenen:

```
Student deleted: 2001
2026-12-04T11:52:00Z [INFO] student deleted id=2001
error: student not found: 2001
exit=3
```

**Anlatım:** "Kaydı sildim; silme de tek transaction ve etkilenen satır
`RETURNING id` ile doğrulanıyor. Az önce eklediğim 2001'i şimdi `get` ile
istediğimde kayıt yok; program çökmüyor, anlamlı hata ve çıkış kodu veriyor.
CRUD döngüsü böylece tamamlandı: ekle, listele, güncelle, oku, sil."

---

## 7. Hata yolları (40 sn)

```bash
./sis get --id 9999; echo "exit=$?"
./sis add --id 2002 --name X --surname Y --dept CSE --email bozuk-eposta; echo "exit=$?"
```

Beklenen:

```
error: student not found: 9999
exit=3
error: invalid email address
exit=2
```

**Anlatım:** "Çıkış kodları kategorilere ayrılmış: 2 doğrulama, 3 bulunamadı,
4 veritabanı, 5 çakışma. Scriptler bu kodlara göre dallanabilir."

---

## 8. Kalıcılık (60 sn)

```bash
./scripts/stop.sh
./scripts/status.sh; echo "status exit=$?"
./scripts/start.sh
./sis get --id 1001
```

Beklenen:

```
==> Removed container sis-app
==> Removed container sis-db
==> Volume sis-db-data was kept (use ./scripts/reset.sh to delete it)
...
ID:         1001
Name:       Ali
...
```

**Anlatım:** "Konteynerleri sildim ama named volume kaldı; yeniden başlatınca
veri yerinde. `reset.sh` volume'ü de siler, o yüzden onay istiyor."

`reset.sh`'i göstermek isterseniz **son adımda** yapın:

```bash
./scripts/reset.sh --force
./scripts/start.sh
```

---

## 9. Kapanış (20 sn)

```bash
./sis --version
docker ps --format 'table {{.Names}}\t{{.Image}}\t{{.Status}}'
```

**Anlatım:** "Uygulama imajı Docker Hub'da herkese açık; `docker pull
hmzrn/sis-project-app:v1.0` ile alınabilir. CI'daki end-to-end işi bu adımların
aynısını her push'ta çalıştırıyor."

---

## Yedek plan

| Sorun | Yapılacak |
|---|---|
| Docker açılmıyor | `sudo systemctl start docker`, sonra `./scripts/status.sh` |
| Veritabanı "unhealthy" | `docker logs sis-db`, gerekirse `./scripts/reset.sh --force && ./scripts/start.sh` |
| İmaj kaybolmuş | `./scripts/start.sh` yeniden derler (3–5 dk); sunumda beklememek için önceden derleyin |
| Terminal çıktısı bozuk | `docs/presentation/DEMO.md` ekran görüntülerini gösterin |
| İnternet yok | Demo tamamen yerel; GitHub ve Docker Hub sayfalarını önceden açın |

## Sunum sırasında söylenmemesi gerekenler

- "Bu kodu yapay zekâ yazdı" — proje sizin; kararları ve nedenlerini anlatın.
- Özür dilemek yerine çözümü anlatın: "Şu hatayı aldım, nedeni buydu, şöyle çözdüm."
- Test sayılarını yanlış hatırlıyorsanız `ctest` çıktısını gösterin.
