\## Hafta 7 – UART Telemetri Uygulaması



Kart, sıcaklık, ışık, potansiyometre, üç eksenli ivme ve buton durumunu yaklaşık saniyede bir UART üzerinden PC’ye gönderir. C# Windows Forms uygulaması ölçümleri gösterir ve potansiyometre ile ışık değerlerinin son 60 ölçümünü grafikte çizer.



\### Çalıştırma



1\. Kartı USB ile bilgisayara bağlayın. `firmware` projesini Eclipse’te derleyip karta yükleyin.

2\. `pc\_gui/Week7Telemetry/Week7Telemetry.sln` dosyasını Visual Studio’da açıp F5’e basın.

3\. Eclipse’in seri terminali açıksa kapatın. PC uygulamasında \*\*Yenile\*\* düğmesine basın, kartın COM portunu seçin ve \*\*Bağlan\*\* düğmesine basın. Testte COM9 ve 115200 baud kullanıldı.



\### UART ve taşma takibi



Gönderim (TX) ve alım (RX) için ayrı, statik ring buffer kullanılır. Her `$LOG` satırı bir ölçüm içerir. Kart her 10 ölçümde bir `$STAT` satırı gönderir. Örneğin `$STAT,TX\_OVF:0,RX\_OVF:0`, o ana kadar iki tamponun da taşma kaydetmediğini gösterir.



\### Test sonuçları



\- Saleae kaydında ardışık `$LOG` başlangıçları yaklaşık 1,001 saniye aralıkla görüldü.

\- USB kablosu çıkarıldığında uygulama açık kaldı. Kart yeniden bağlanıp port seçildiğinde veriler tekrar geldi.

\- Hata ayıklayıcıda bir satır `BOZUK` olarak değiştirildi. Uygulama bu satırı atlayıp sonraki geçerli ölçümü işledi.



\[Canlı telemetri](docs/gui\_canli\_telemetri.png) · \[Taşma sayaçları](docs/gui\_overflow.png) · \[Saleae ölçümü](docs/saleae\_uart\_1hz.png) · \[Demo videosu](docs/demo.mp4)

