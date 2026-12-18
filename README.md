# RG-NosSDK

Własny mod klienta NosTale: nowe okna w stylu gry, czytanie i wysyłanie pakietów, przeciąganie przedmiotów do własnych okien, zmiany wyglądu mapy.
Działa **bez zewnętrznych programów** (bez NosBoost i bez injectora): klient sam wczytuje plik `EWSF.EWS` przy starcie.

Repo łączy i **naprawia** trzy otwarte projekty (wszystkie na licencji MIT):

| Skąd | Co bierzemy |
|---|---|
| [NosTaleSDK](https://github.com/ApourtArtt/NosTaleSDK) (ApourtArtt) | pakiety, mgła, serwer i kanał. Poprawione pod nowego klienta, szczegóły w [docs/POPRAWKI.md](docs/POPRAWKI.md) |
| [NosSDK](https://github.com/bazizyon/NosSDK_-NosBoost-) (bazizyon) | aktualne układy okien i obiektów gry |
| [NosBoost-ModKit](https://github.com/bazizyon/NosBoost-ModKit) (bazizyon) | gotowe kontrolki: suwak, lista, pole tekstowe, okno z zakładkami |
| [nlohmann/json](https://github.com/nlohmann/json) 3.11.3 | czytanie plików okien |
| [NosBoost-ControllerSupport](https://github.com/bazizyon/NosBoost-ControllerSupport) (bazizyon) | wzorce funkcji gry: kamera, zaznaczanie, chodzenie, stop, rozmowa z NPC |

Sprawdzone na kliencie **0.9.3.3263** (NostaleClientX.exe), grudzień 2026.

## Co jest w środku

**Okna z plików JSON.** Wrzucasz plik do `C:\Nostale\RGWindows\`, a okno pojawia się w grze i odświeża samo po każdej zmianie pliku.
Okna projektuje się myszką w **RG Widget Studio** (`tools/studio/index.html`), które zapisuje gotowy plik.
Format: [docs/OKNA-JSON.md](docs/OKNA-JSON.md). Gotowe przykłady w `examples/RGWindows`:

| Plik | Klawisz | Co pokazuje |
|---|---|---|
| `statystyki.json` | F5 | obrażenia, DPS, krytyki, zabite potwory, EXP i złoto na godzinę (widoczne od startu) |
| `raport.json` | F4 | raport z rajdu: czas, rekord, podium obrażeń, najmocniejszy cios, Twój wynik; pokazuje się sam po zabiciu bossa |
| `pakiety.json` | F6 | podgląd pakietów na żywo z filtrem i pauzą |
| `sterowanie.json` | F2 | kamera (obrót, kąt, zoom, dalsze oddalenie), najbliższy potwór, rozmowa z NPC, idź na pole, stop, obiekty na mapie |
| `inspektor.json` | F3 | klasa, położenie i ścieżka elementu gry pod myszką |
| `pokaz.json` | F9 | wszystkie kontrolki, ulepszanie z losowaniem, dane na żywo, mgła |
| `ulepszanie.json` | F7 | okno ulepszania karty ze slotem, paskami szans i licznikiem |
| `sesja.json` | F8 | godzina, złoto, poziom, EXP, mapa |
| `serwer_demo.json` | F11 | okno, które wysyła pakiet na serwer i reaguje na jego odpowiedź |

Klawisze F działają też w samej grze, więc jeśli któryś koliduje, zmień go w Studiu.

Starsze, wbudowane okno **RG.LAB Demo** (F10, domyślnie wyłączone w `RGMod.ini`) ma cztery zakładki:

1. **Kontrolki**: pole wyboru, suwak z paskiem postępu, lista rozwijana, pole tekstowe, komunikat w grze.
2. **Ulepszanie**: przykładowe okno ulepszania karty z paskami szans, przyciskami x1/x5/x10 i licznikiem (symulacja, nic nie idzie na serwer) oraz slot, do którego przeciąga się przedmiot z plecaka.
3. **Pakiety**: złoto, poziom, ostatni drop i podgląd pakietów na żywo; podsunięcie grze własnego pakietu.
4. **Świat**: numer mapy, pozycja, serwer i kanał, kolor mgły.

Okno pokazuje się po wejściu na postać. Da się je przesuwać, a **F10** je chowa i pokazuje.

## Instalacja

1. Pobierz `EWSF.EWS` i `RGMod.ini` z zakładki **Releases** albo z najnowszego buildu w **Actions**, a do tego folder `examples/RGWindows`.
2. W folderze gry (np. `C:\Nostale`) zrób kopię oryginalnego `EWSF.EWS`, np. jako `EWSF_ORYGINAL.EWS`.
3. Wrzuć oba pliki do folderu gry, nadpisując `EWSF.EWS`, a folder `RGWindows` obok nich.
4. Uruchom grę. Co się dzieje, mod zapisuje w pliku `RGMod.log` w folderze gry.

Powrót do oryginału: usuń `EWSF.EWS` i zmień nazwę `EWSF_ORYGINAL.EWS` z powrotem na `EWSF.EWS`.

> Mod działa wewnątrz gry. Używaj go tylko tam, gdzie jest to dozwolone, np. na prywatnym serwerze za zgodą właściciela.
> Na oficjalnych serwerach Gameforge modyfikowanie klienta jest zabronione regulaminem.

## Ustawienia: `RGMod.ini`

Każdą funkcję można wyłączyć (0) bez przebudowy. Zmiany działają po ponownym uruchomieniu gry.

| Klucz | Co robi |
|---|---|
| `window` | wbudowane okno RG.LAB Demo (domyślnie 0) |
| `packets` | czytanie i wysyłanie pakietów |
| `map` | kolor mgły |
| `servchan` | numer serwera i kanału |
| `items` | przeciąganie przedmiotów do okna demo |
| `windows` | okna z plików `RGWindows\*.json` |
| `early` | okno już na ekranie logowania (tylko do testów) |

## Budowanie

Wymaga Windows, Visual Studio 2022 (C++) i CMake. Build musi być **32-bitowy**.

```bat
cmake -S . -B build -A Win32
cmake --build build --config Release
```

Wynik: `build\Release\EWSF.EWS`. Każdy push na GitHub buduje się sam w **Actions**, a tag `v*` (np. `v0.1.0`) tworzy wydanie w **Releases**.

## Budowa repo

```
src/loader/   start moda, pamięć gry, diagnostyka, praca na wątku gry
src/windows/  okna z plików JSON (RGWindows)
src/features/ statystyki z pakietów, rajd, podgląd pakietów, inspektor (Tracker)
src/game/     wywołania funkcji gry: kamera, cel, chodzenie, NPC (GameApi)
src/demo/     wbudowane okno RG.LAB Demo i wspólne narzędzia (Shared.h)
tools/studio/ RG Widget Studio: edytor okien (jedna strona HTML)
examples/     gotowe okna JSON
src/core/     pakiety, mgła, serwer (z NosTaleSDK, poprawione)
third_party/  NosSDK (jedna poprawka w TList.h), WidgetKit, nlohmann/json (MIT)
config/       domyślne RGMod.ini
docs/         POPRAWKI.md, KLIENT-3263.md
```

## Co dalej

- filtr dropu i paski HP nad potworami
- przeróbki istniejących okien gry (dolny pasek, bazar)
- skrzydła, aury, tekstury, własne obrazki PNG w oknach
- ładowanie modów z folderu `mods`
- połączenie z RGBot

Lista zmian: [CHANGELOG.md](CHANGELOG.md).
