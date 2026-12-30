# PR #2 • Birleştirme öncesi denetim

Kapsam, CS3005 Expanded Term Projects belgesinin 1–6. sayfaları ve 17. sayfadaki değerlendirme ayrımıdır. Başlangıç 1feee5f, taban ed022c4. Codex depoyu yeniden klonladı. Bu bir insan hakem onayı değildir. Son düzeltme, satır içi CR karakterinin iki komut parçasını birleştirmesini engeller. Önceki sürümde bright + CR + ness 2 komutu uygulanıyordu. Yeni test CRLF kabulünü ve gömülü CR, NUL ve fazla uzun satırların reddini doğrular.

## Genel şartlar

| Madde | Durum ve kanıt |
|---|---|
| C konsol uygulaması, yapılar, işaretçiler ve dinamik bellek | Uygulandı. Image, Session ve Event. |
| Ayrı kaynak ve başlıklar, bağımsız sınanabilir işlemler | Uygulandı. menu, pgm, session ve çekirdek modüller. |
| Girdi, dosya ve ayırma kontrolleri, temizlik | test_pgm, test_session, test_menu ve 40 hata enjeksiyonu geçti. Bu sonuç sınanan yolları kapsar. |
| Uyarılar açık, gerekli algoritmalar C dilinde | C11, Wall, Wextra, Wpedantic, Werror ve tanımsız davranış tuzaklarıyla 11 paket geçti. |
| AI bildirimi, düzeltme örnekleri ve katkı tablosu | CONTRIBUTIONS.md. İnsan incelemesi atanmamış satırlar doğrulanmayı bekliyor. |
| Ekip katılımı, her iki öğrencinin anlayışı, canlı görev, dönem boyunca ilerleme | Git geçmişi kısmi kanıt sağlar. İki öğrencinin uygulama, test, belge katkısı ve bireysel yeterliliği teknik testten çıkarılamaz. |
| Önceden hipotez, değişkenler, karşılaştırma ve ölçüm planı | experiments/PLAN.md ve deney raporu. Plan ve ilk veriler aynı commit içinde olduğundan tarih sırası salt Git ile ispatlanamaz. |
| En az 15 normal, sınır ve hatalı girdi vakası | TESTS.md içinde 37 vaka, girdiler, beklenen ve gözlenen sonuçlar. |
| Kaynaklar, çalıştırma yönergesi, bağımlılıklar, örnekler | src, include, README.md, data/small.pgm, experiments/clean. |
| Deney ayarları ve ham veriler | experiments/runner.c, raw.csv, summary.csv, baseline.csv, canny.csv. |
| Teknik rapor ve video | report.pdf 12 sayfa. demo.mp4 17 dakika, sessiz ve otomatik. Bireysel savunma ayrı. |

## Project 1 zorunlu işlevleri

| Bölüm | Denetlenen davranış ve kanıt |
|---|---|
| 1 • Temsil | Image genişlik, yükseklik, üst sınır, dinamik piksel dizisi. Özgün ve çalışma görüntüleri ayrıdır. |
| 1 • P2 | Başlık, yorum, boşluk, pozitif boyut, 1–255, piksel aralığı, bozuk, eksik ve fazla veri, desteklenmeyen format mesajı, taşma, bellek ve yeniden açma. TESTS 01–10. |
| 2 • Oturum | Yükle, boyut/istatistik, parametreli işlemler, tek adım geri al, sıfırla, kaydet, başka dosya, çıkış. Kaydet/bırak/iptal ve başarısız işlemde koruma. TESTS 32–37. |
| 3 • Ölçek | Pozitif tamsayı ile en yakın komşu büyütme ve blok ortalamasıyla küçültme. Tam bölünmeyen boyutlar reddedilir. TESTS 11–17. |
| 3 • Geometri | 90/180/270 derece, iki eksende yansıtma ve sınırları doğrulanan kırpma. test_geometry ve test_session. |
| 4 • Ton | Negatif, ofset ve kırpma, kontrast germe, eşik, CDF eşitleme. Sabit giriş korunur veya işlem tanımına göre dönüşür. TESTS 15,18–22. |
| 4 • Analiz | Üst sınır korunur. Histogram 256 kutuya normalize edilir. CSV, min, maks, ortalama ve popülasyon sapması. TESTS 19,23–24. |
| 5 • Filtreler | Mean, median ve normalize Gaussian. 3 ve 5, sonlu pozitif sigma, kopyalı sınır, değişmeyen kaynak. test_filters. |
| 6 • Kenarlar | Sobel ve Prewitt iki yön, double büyüklük, 4 ve 3 ile ölçekleme, gri ve eşikli çıktı. test_edges. |
| 6 • Canny | Gauss, gradyan ve yön, inceltme, çift eşik, sekiz komşulu BFS. Düşük < yüksek. 4096 konumlu testte kesinti ve zincir sınandı. |
| 7 • LBP | Sol üstten saat yönünde bit 7–0, komşu ≥ merkez, kod görüntüsü, çerçeve hariç normalize 256 kutu, iki dosyada L1. Küçük uzaklık aynı nesneyi kanıtlamaz. |
| 8 • Günlük | Yükleme, parametreli işlemler, undo, reset ve kayıt TXT olarak dışa aktarılır. TESTS 34. |
| 9 • Deney | Üç kaynak, üç yoğunluk, aynı tohumlu girdi, iki filtre ve iki boyut, MSE, PSNR, sonsuzluk ve süre. Hipotez, tablo, örnekler, ayrıntı kaybı, üç Canny ayarı rapor s. 8–12. |
| 10 • Zorunlu örnekler | Dosya ve veri 01–09, sabit 18, küçük görüntü 25–26, crop 12, dört dönüş 14, çift negatif 15, elle filtre 25, LBP 27 ve histerezis 28. |

## Deney tekrarının sonucu

Temiz klondaki JPEG ve betikler ayrı bir çalışma dizinine kopyalandı. C runner -O2 ile derlendi. prepare.py, runner ve plot.py sırasıyla çalıştırıldı. Özgün experiments ağacı değiştirilmedi. Tekrar CSV dosyaları ve farklı süre grafiği [repeat](repeat/) altındadır.

- 3 temiz, 9 gürültülü, 36 filtreli ve 3 Canny PGM dosyası bayt düzeyinde aynı. Yedi PNG içinden sadece süre grafiği değişti.
- 45 görüntü çifti için piksel farklarından bağımsız MSE ve PSNR hesabı doğrulandı. PSNR toleransı 1e-10 dB. PDF sayfa 9 tablosundaki 36 değer iki ondalıkta uyumlu.
- Canny sayımları 7156, 4122, 1135. Oranlar %10,92, %6,29, %1,73.
- İki koşunun her birinde 180 zaman satırından 36 medyan kontrol edildi. Rapor özgün koşuyu anlatır. %20 portrede 3 ve 5 medyanın süreleri özgün koşuda 4,5624 ve 17,0333 ms, tekrarda 9,4656 ve 34,8871 ms. PSNR farkı aynı kaldı, 0,61 dB.
- Sürelerin eşitliği beklenmez. Her iki koşuda da en hızlı 3×3 ortalama, en yavaş 5×5 medyandır. 3×3 medyan dokuz kalite karşılaştırmasının sekizini kazanır.

## Video dizini

| Başlangıç | Gösterim |
|---|---|
| 00:00 | P2 ve temel istatistikler |
| 00:30 | Büyütme, blok ortalaması, hatalı bölen, döndürme, yansıtma, kırpma |
| 05:00 | Negatif, parlaklık, germe, eşikleme, histogram eşitleme |
| 07:30 | Tohumlu gürültü ve filtreler |
| 10:00 | Sobel, Prewitt ve üç Canny eşiği |
| 12:30 | LBP ve ikinci görüntüyle karşılaştırma |
| 13:30 | Geri alma, sıfırlama, işlem zinciri |
| 15:00 | Derleme, menü, kaydetmeden yüklemeyi iptal, dosya içeriği ve yeniden açma |
| 16:10 | CSV, geçmiş metni, hatalı parametreler ve tekrar sonuçları |

Örneklerde frames/ geçici çıktı dizinidir. Aynı komutlar için önceden oluşturun veya yazılabilir başka bir hedef seçin.
