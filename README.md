# Tower of Hanoi - C++ Win32

Bu proje, Windows için yazılmış basit bir `Tower of Hanoi` görsel oyunu içerir.

## Özellikler
- Win32 API ile pencere tabanlı arayüz
- Fareyle kaynak kule seçme ve hedef kuleye tıklayarak taşıma
- Hamle sayısı gösterimi
- `R` tuşuyla yeniden başlatma
- `3`, `4`, `5`, `6` tuşlarıyla disk sayısını değiştirme

## Derleme

### Visual Studio / MSVC
`Developer Command Prompt` açıp aşağıdaki komutu çalıştırın:

```
cl /EHsc TowerOfHanoi.cpp user32.lib gdi32.lib
```

### MinGW

```
g++ TowerOfHanoi.cpp -municode -lgdi32 -o TowerOfHanoi.exe
```

## Çalıştırma

Üretilen `TowerOfHanoi.exe` dosyasını çalıştırın.