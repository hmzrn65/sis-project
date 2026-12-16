# Olası Sorular ve Yanıtlar

Sunum sonrası soru-cevap için hazırlanmıştır. Yanıtlar 20–40 saniyede
söylenecek şekilde kısa tutulmuştur; parantez içindekiler kanıt/komuttur.

---

## Mimari

**1. Neden iki konteyner?**
Görev tanımı iki konteyner istiyor: resmî PostgreSQL imajı ve kendi
uygulamam. Ayrıca sorumlulukları ayırıyor: veritabanı yaşam döngüsü ile
uygulama yaşam döngüsü bağımsız; veritabanını yükseltmek uygulamayı
etkilemiyor.

**2. Neden `docker-compose` kullanmadınız?**
Görev tanımında açıkça yasak. Bu yüzden orkestrasyonu Bash ile yazdım:
`start.sh`, `stop.sh`, `reset.sh`, `status.sh`, `push.sh`. Bu ayrıca her adımı
görünür ve denetlenebilir kılıyor.

**3. Uygulama konteyneri neden `sleep infinity` çalıştırıyor?**
Konteyner uzun ömürlü bir çalıştırma ortamı. Her CLI komutu `docker exec` ile
içeride çalışıyor; böylece her komutta konteyner açma maliyeti yok ve
`start.sh` doğal olarak idempotent kalıyor. Uygulama bir sunucu değil, komut
satırı aracı olduğu için bu model uygun.

**4. Veritabanı portu neden host'a açılmıyor?**
Güvenlik ve izolasyon. `sis-db` yalnızca `sis-net` ağında görünür; erişim
uygulama konteyneri üzerinden olur. Host'tan bağlanmak gerekirse
`docker exec -it sis-db psql ...` kullanılabilir.

**5. Named volume ile bind mount arasındaki fark ne, neden volume seçtiniz?**
Named volume'u Docker yönetir; host yoluna bağımlı değildir, taşınabilir ve
izin sorunları çıkarmaz. Bind mount host'taki bir dizini doğrudan bağlar.
Kalıcı veritabanı verisi için volume daha uygun. `reset.sh` volume'ü siler,
`stop.sh` silmez.

**6. Verinin gerçekten kalıcı olduğunu nasıl kanıtlarsınız?**
`stop.sh` iki konteyneri de siler, volume kalır. `start.sh` sonrası
`./sis get --id 1001` aynı kaydı döndürür. Bunu hem canlı demoda hem CI'daki
`end-to-end` işinde yapıyoruz.

## C++ ve veri katmanı

**7. Transaction'ları nerede kullanıyorsunuz?**
Her yazma ve okuma işlemi `pqxx::work` içinde. `add`, `update`, `delete`,
`ensure_schema`, hatta `list` ve `count`. `pqxx::work` yıkıcısı, `commit()`
çağrılmadan kapsamdan çıkılırsa işlemi geri alır; yani istisna durumunda
rollback otomatik.

**8. SQL injection'a karşı ne yaptınız?**
Tüm sorgular `exec_params` ile parametreli: `$1, $2, ...`. Kullanıcı girdisi
hiçbir zaman SQL metnine eklenmiyor. Şema dışında dinamik SQL yok.

**9. Aynı e-posta iki kez eklenirse ne olur?**
Veritabanında `UNIQUE` kısıtı var; libpqxx `unique_violation` fırlatır,
bunu `ConflictError`'a çevirip çıkış kodu **5** ile dönüyoruz. Uygulama
doğrulaması bunu engelleyemez çünkü kontrol ile ekleme arasında yarış olabilir;
bu yüzden kısıt veritabanında da var.

**10. Şema nasıl oluşuyor? Ayrı migration aracı var mı?**
`db/schema.sql` CMake tarafından derleme sırasında binary'ye gömülüyor
(`configure_file` + raw string). `Database::ensure_schema()` her komutta bu
SQL'i çalıştırıyor; `CREATE TABLE IF NOT EXISTS` sayesinde idempotent. Küçük
bir proje için migration aracı gereksiz; ileride `user_version` tabanlı bir
migration eklenebilir.

**11. Neden `BIGINT` kullandınız?**
Öğrenci numaraları 2 milyarı aşabilir ve ileride farklı bir id şeması
kullanılabilir. `BIGINT` güvenli üst sınır sağlıyor, maliyeti yok.

**12. E-postayı neden küçük harfe çeviriyorsunuz?**
Tekrar eden kayıtları önlemek için normalizasyon. Teknik olarak yerel kısım
büyük/küçük harfe duyarlı olabilir, ama pratikte tüm sağlayıcılar duyarsız
davranıyor; `UNIQUE` kısıtıyla birlikte tutarlılık sağlıyor.

**13. Doğrulama hem C++ hem SQL'de neden tekrar ediyor?**
C++ tarafı kullanıcıya anında ve anlaşılır hata veriyor; SQL kısıtları ise
uygulama hatası veya başka bir istemci durumunda bile verinin bozulmasını
engelliyor. Son savunma hattı veritabanı.

## Hata yönetimi ve loglama

**14. Çıkış kodları neden bu kadar önemli?**
Otomasyonun temeli. `0` başarı, `2` kullanım/doğrulama, `3` bulunamadı,
`4` veritabanı, `5` çakışma, `1` beklenmeyen. Bir script `3` ile `4`'ü
ayırt edebilir: kayıt yoksa ekle, veritabanı yoksa bekle.

**15. Loglar nereye gidiyor?**
Varsayılan olarak `stderr`'e, UTC ISO 8601 zaman damgasıyla:
`2026-12-04T11:50:00Z [INFO] student added id=1001`. `SIS_LOG_FILE`
verilirse aynı satırlar dosyaya da yazılıyor. Seviye `SIS_LOG_LEVEL` ile
ayarlanıyor. `stdout` yalnızca veri için ayrıldı, böylece `./sis list | grep`
gibi kullanımlar bozulmuyor.

**16. Hata mesajları neden İngilizce?**
Kod, dokümantasyon, commit mesajları ve sınıf sunumu İngilizce; Türkçe PDF
anlama ve çalışma nüshasıdır. Karışık dil kullanmamak için hata mesajlarını da
İngilizce tuttum.

## Test ve CI

**17. Unit ve entegrasyon testleri arasındaki fark?**
Unit testler veritabanı gerektirmez, her ortamda çalışır (19 doğrulama testi).
Entegrasyon testleri gerçek PostgreSQL'e bağlanır ve SQL'i, kısıtları,
transaction rollback'ini doğrular (11 test). `SIS_INTEGRATION=1` yoksa
entegrasyon testleri atlanır, böylece `ctest` her yerde çalışabilir.

**18. Rollback'i gerçekten test ediyor musunuz?**
Evet: `failed_insert_rolls_back` testi önce bir kayıt ekliyor, satır sayısını
alıyor, aynı e-postayla ikinci kayıt deniyor, `ConflictError` bekliyor ve
satır sayısının değişmediğini doğruluyor.

**19. CI'da PostgreSQL nasıl ayağa kalkıyor?**
GitHub Actions `services:` bloğu ile `postgres:16-alpine` başlatılıyor;
`pg_isready` health check'i hazır olana kadar bekleniyor. Testler
`PGHOST=127.0.0.1` ile bağlanıyor. Ayrıca imaj derleme ve uçtan uca
orkestrasyon işleri var.

**20. CI gerçekten değerlendiricinin yaptığını mı yapıyor?**
`end-to-end` işi: `start.sh` iki kez, CRUD, `stop.sh` sonrası kalıcılık,
`reset.sh`. Yani kabul testinin aynısı. Son çalışma yeşil.

## Ortam ve sürümler

**21. Neden Ubuntu 22.04 taban imajı?**
Geliştirme ortamıyla aynı libpqxx sürümünü (6.4.5) kullanmak için. Böylece
"benim makinemde çalışıyordu" durumu ortadan kalkıyor. İmaj iki aşamalı:
derleme araçları son imaja girmiyor.

**22. libpqxx 6.4 ile 7.x arasında ne fark var?**
7.x'te `pqxx::connection` bir sınıf; 6.4'te `using connection =
basic_connection_base<connect_direct>` alias'ı. Bu yüzden header'da forward
declaration yapmak derlemeyi bozuyordu; `<pqxx/connection>` include ederek
çözdüm. Kullandığımız `exec_params`, `work`, `unique_violation` iki sürümde de
var.

**23. `postgres:latest` denediniz mi?**
Evet. 18.x'te `PGDATA` varsayılanı değiştiği için volume yolu sorun
çıkarabiliyor; `PGDATA=/var/lib/postgresql/data/pgdata` vererek hem 16 hem 18
ile çalışmasını sağladım. `POSTGRES_IMAGE=postgres:latest ./scripts/start.sh`
ile test edildi.

**24. İmaj boyutu ne kadar?**
Çok aşamalı derleme sayesinde son imaj yalnızca `sis` binary'si, `libpqxx-6.4`
ve `libpq5` içeriyor; derleme araçları yok. (Boyutu `docker images` ile
gösterebilirsiniz.)

## Süreç

**25. GitHub sürecini nasıl yürüttünüz?**
`main` ← `develop` ← `feature/*`. Her özellik için issue açtım, feature
branch'inde commit'ledim, PR açtım, kendi PR'ıma review yorumu yazdım ve
merge ettim. Wiki'de haftalık notlar, Projects board'da TODO/In Progress/Done
akışı var.

**26. Neden her şey tek commit değil?**
İnceleme ve geri alma kolaylığı. Ayrıca görev tanımı anlamlı commit geçmişi
istiyor; her commit tek bir konuyu kapsıyor.

**27. En çok zorlandığınız kısım?**
libpqxx sürüm farkı ve `postgres:latest` volume yolu. İkisi de test sırasında
ortaya çıktı; nedenini anlayıp düzelttim ve wiki'ye yazdım.

**28. Tekrar yapsanız neyi farklı yapardınız?**
Baştan itibaren CI'ı eklerdim; böylece her PR'da derleme doğrulanırdı. Bir de
`.env` yüklemesini `source` yerine ayrıştırıcı ile yapardım — nitekim bunu
proje sırasında düzelttim.

**29. Projenin en güçlü yanı?**
Uçtan uca otomasyon: tek komutla ayağa kalkan, kendi şemasını kuran, test
edilen ve CI'da değerlendiricinin adımlarını tekrarlayan bir yığın.

**30. En zayıf yanı?**
Tek kullanıcılı komut satırı aracı; eşzamanlı yazma için bağlantı havuzu ve
daha gelişmiş hata yönetimi gerekir. Ayrıca kimlik doğrulama yok; bu bir
ders projesi kapsamı.
