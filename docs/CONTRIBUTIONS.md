# Katkı ve yapay zekâ kullanım beyanı

Git hesabı yükleme kaydını gösterir. Arşivin içindeki her dosyanın bireysel
yazarlığını kanıtlamaz. İnsan incelemesi doğrulanmamış satırlar beklemededir.

| İş | Katkı kaynağı | İnceleyen | Kanıt |
|---|---|---|---|
| Image, filtre, kenar, LBP, gürültü, metrik ve ilk altı test | Seray218 hesabından, önceki Codex desteğiyle | İnsan incelemesi ayrıca kaydedilmedi | 5d7c1fe, src ve tests |
| Üç JPEG | Seray Atabay yüklemesi | Bekliyor | 65a00ae |
| Deney kodu, ölçümler ve görseller | Seray218 hesabından, önceki Codex desteğiyle | Kullanıcı bağımsız tekrar bildirdi, isim verilmedi | 521495b, experiments |
| Geometri, yoğunluk, PGM, menü ve ilk üç ek testin arşiv sürümü | AysenazKarakus yüklemesi, bireysel yazarlık ayrıştırılamıyor | Codex teknik karşılaştırması | ed022c4 içindeki ZIP |
| Arşiv entegrasyonu, düzeltmeler, yeni menü ve oturum yönetimi, Makefile, test genişletmeleri | OpenAI Codex | İki öğrencinin incelemesi bekleniyor | Bu PR, src/menu.c, src/session.c, tests/test_session.c, tests/memory.c |
| Yeni belgeler, teknik rapor ve otomatik gösterim | OpenAI Codex | İki öğrencinin incelemesi bekleniyor | README, docs |
| PR #2 son denetimi, CR doğrulaması, menü regresyon testi, video eki ve tekrar ölçümleri | OpenAI Codex | Öğrenci incelemesi bekliyor | docs/AUDIT.md, tests/test_menu.c |

## AI-use statement

OpenAI Codex, önceki geliştirme oturumlarında C kodu, testler ve deney
araçlarının hazırlanmasında kullanıldı. Bu PR'daki yeni kod ve belgeleri de
Codex üretti. Bu değişiklikler Seray veya Naz'ın kişisel çalışması olarak
sayılmamalıdır. Git istemcisindeki yazar hesabı bu ayrımı tek başına göstermez.

Önceki incelemede Windows'ta INT_MAX parlaklık girdisi programı durdurdu.
Yeni kod toplamadan önce ofseti sınırlar. Testler iki uç ofseti ve geçersiz
eşikleri kontrol eder. Küçültme 2x2 blok ortalamalarıyla elle karşılaştırıldı.
Kaydetme sonrası geri alma ve sıfırlama, son kaydedilen piksellere karşı
sınandı. Derleme, hata enjeksiyonu ve test sonuçları TESTS.md içindedir.

Video gerçek C uygulamasının çalıştırıldığı 32 ayrı oturumdan elde edilen
girdi, çıktı ve konsol ölçümlerini Türkçe açıklamalarla sunar. Python,
Pillow ve FFmpeg görselleştirme için, ReportLab teknik rapor için kullanıldı.
Video sessiz ve otomatik hazırlanmıştır. Öğrencilerin canlı gösterimini veya
bireysel yeterliliklerini belgelemez. İki öğrenci de teslimden önce kodu,
deneyleri ve katkı tablosunu doğrulamalı, kendi inceleme kanıtlarını eklemelidir.
