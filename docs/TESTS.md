# Doğruluk ve dayanıklılık testleri

Windows, Zig 0.13.0 cc, GNU Make 4.4.1. Kaynaklar temiz bir çalışma
kopyasında aşağıdaki seçeneklerle derlendi. 11 paketin tamamı geçti.
Uyarılar hata sayıldı. Assertion kontrolleri açıktı.

```sh
make -B CC="zig cc" CFLAGS="-Werror -fsanitize=undefined -fsanitize-trap=undefined" test check-memory
```

Makefile ayrıca -std=c11 -Wall -Wextra -Wpedantic kullanır. Paket adı
tests/test_AD.c dosyasına karşılık gelir. Gerçek sonuçlar çalışan assert
kontrollerinden ve menü çıktılarından alınmıştır. G geçerli, S sınır,
H hatalı girdidir.

| No | Paket / tip | Girdi | Beklenen | Gözlenen | Durum |
|---|---|---|---|---|---|
| 01 | pgm H | no_such_file.pgm | Açma hatası | PGM_ERR_OPEN | Geçti |
| 02 | pgm H | P5 ve P22 | Biçim hatası | PGM_ERR_FORMAT | Geçti |
| 03 | pgm G | Yorum, sekme ve boş satırlı P2 | 3x2, M=10 | 0,1,2,3,4,10 | Geçti |
| 04 | pgm H | 0 veya -1 genişlik | Boyut hatası | PGM_ERR_SIZE | Geçti |
| 05 | pgm H | M=0 ve M=256 | Aralık reddi | PGM_ERR_MAX_GRAY | Geçti |
| 06 | pgm H | M=10, piksel 11 | Aralık hatası | PGM_ERR_RANGE | Geçti |
| 07 | pgm H | Eksik piksel, abc, 1.5 | Veri hatası | PGM_ERR_PIXEL | Geçti |
| 08 | pgm H | 1x1 için iki değer | Fazla veri | PGM_ERR_EXTRA | Geçti |
| 09 | pgm G | 3x2 kaydet ve geri yükle | Tüm alanlar aynı | Altı piksel ve başlık aynı | Geçti |
| 10 | image H | SIZE_MAX x 2 | Taşmadan ret | NULL | Geçti |
| 11 | geometry G | 10,20,30,40 blok, d=2 | Ortalama 25 | 1x1, 25 | Geçti |
| 12 | geometry H | 2x2 içinde (1,1) başlangıçlı 2x1 | Ret | NULL | Geçti |
| 13 | geometry S | 0 veya SIZE_MAX katsayı | Ret | NULL | Geçti |
| 14 | session G | 4x2 üzerinde dört kez 90 derece | İlk görüntü | Boyut ve sekiz değer aynı | Geçti |
| 15 | session G | 4x2 üzerinde iki negatif | İlk görüntü | Sekiz değer aynı | Geçti |
| 16 | session S | 4x2, değerler 0..7, d=2 | 2.5 ve 4.5 yukarı | 3 ve 5 | Geçti |
| 17 | session G | 2 kat büyütme | 8x4, her değer 2x2 | 32 konum aynı | Geçti |
| 18 | session S | M=10, sabit 4 | Germe ve eşitleme sabit | 4,4,4 | Geçti |
| 19 | session S | M=10, üç adet 4 | 256 kutu, 102. indekste 3 | 256 ve 3 | Geçti |
| 20 | session S | M=10, 4,6,8 eşitleme | 0,5,10 | 0,5,10 | Geçti |
| 21 | session H | M=10, eşik -1 ve 11 | Ret | NULL | Geçti |
| 22 | session S | INT_MIN ve INT_MAX ofset | Tümü 0 veya 10 | 0 ve 10 | Geçti |
| 23 | intensity G | 50,100,150,200 | Ortalama 125, sapma sqrt(3125) | Hata 1e-6 altında | Geçti |
| 24 | intensity G | Aynı örnek CSV | 256 satır, dört frekans 1 | Başlık ve tüm kutular doğru | Geçti |
| 25 | filters S | 2x2, 100,0,0,0 üzerinde mean 3 | 44,22,22,11 | 44,22,22,11 | Geçti |
| 26 | filters S | Aynı görüntü median 5 | Dört sıfır | Dört sıfır | Geçti |
| 27 | lbp G | Merkez 5, komşular 5,3,7,2,6,5,1,9 | 10101101 | 173 | Geçti |
| 28 | edges S | 4096 konum, son değer 8, zayıf 2.5, indeks 3 değeri 2.49 | Yalnız 4..4095 kalsın | Beklenen 4092 piksel | Geçti |
| 29 | edges H | Düşük eşik yüksek eşiğe eşit | Ret | NULL | Geçti |
| 30 | noise G | 100 ara tonlu piksel, %5/10/20 | 5/10/20 konum | 5/10/20 ve tekrar aynı | Geçti |
| 31 | metrics S | Özdeş görüntü | MSE 0, PSNR +sonsuz | 0 ve +sonsuz | Geçti |
| 32 | session G | Negatif, kaydet, undo | Değişmiş durum | dirty true | Geçti |
| 33 | session H | Başarısız yükleme ve d=3 | Durum ve undo korunsun | Aynı adres, undo başarılı | Geçti |
| 34 | session G | Reset, undo ve geçmiş dışa aktarımı | Yedi başarılı satır | Metin birebir eşleşti | Geçti |
| 35 | menu H | tests/menu.in içindeki sekiz hatalı komut | Görüntü aynı | Sekiz ret, MSE 0 | Geçti |
| 36 | menu G | Negatif, yüklemeyi iptal et, çıkışta kaydet | M=10, değerler 10..3 | 10 9 8 7 / 6 5 4 3 | Geçti |
| 37 | menu H | Komut içinde CR, NUL ve aşırı uzun satır | Üç ret, değişmeyen görüntü | 3 ret, 0..7, geri alma boş | Geçti |

## Bellek ve menü kontrolleri

check-memory, tests/track.h üzerinden çekirdek modüllerin malloc, calloc,
free çağrılarını izler. Önce yükleme, büyütme, eşitleme, Canny, gürültü,
LBP, kayıt, geri alma, reset ve yeniden yükleme dizisini çalıştırır. Sonra
40 ayrı çalıştırmada birer ayırma çağrısını reddeder. Her çalışmanın
sonunda izlenen canlı blok sayısı 0 oldu. Geçersiz ya da ikinci free
denetimi tetiklenmedi. Bu test sistem kütüphanelerinin içini veya tüm
olası program yollarını kapsayan bir sızıntı kanıtı değildir.

Menü deneyi için kök dizinde yeni bir test_cli.pgm hedefi kullanın.
POSIX altında `./cs3005 < tests/menu.in`, PowerShell altında
`Get-Content tests/menu.in | .\cs3005.exe` çalıştırın.
İlk sekiz ret eşik, tamsayı taşması, kesirli büyütme, negatif bölen,
NaN, negatif tohum, geçersiz kırpma ve açı içindir. İptal sonrası ortalama
6.500000 ve standart sapma 2.291288 olarak okundu.
