[English](../../README.md)

<p align="center"><img src="../nowcaption-icon.svg" width="96" alt=""></p>

# NowCaption dla OBS

Napisy na żywo do twoich streamów i filmów, tworzone na twoim własnym komputerze przez własne modele mowy NowCaption.
Dodaj NowCaption do mikrofonu, dźwięku z pulpitu, gry lub dowolnego innego źródła dźwięku w OBS Studio, a to, co
zostanie powiedziane, pojawi się jako napisy w twoim streamie: na Twitchu, YouTube, Kicku, Facebooku, Instagramie i na
każdej innej platformie, na której streamujesz lub publikujesz filmy. Z napisów, a także z plików napisów
zapisywanych obok twoich nagrań, możesz swobodnie korzystać na własnych kanałach.

NowCaption dla OBS działa w systemach Windows, macOS i Linux, z OBS Studio 31 lub nowszym.

## Co potrafi

- **Napisy z dowolnego źródła dźwięku.** Filtr NowCaption słucha jednego źródła dźwięku: twojego mikrofonu,
  połączenia z gościem, dźwięku z pulpitu, gry, filmu w źródle Multimedia. Dźwięk nigdy nie opuszcza twojego
  komputera.
- **Napisy na ekranie, w twoim stylu.** Dodaj do sceny źródło *Napisy NowCaption* i nadaj mu styl: dowolna
  zainstalowana czcionka, rozmiar i grubość, kolory tekstu (biały, żółty, limonkowy, cyjan i inne albo własny),
  obrys, miękki cień, prostokąt tła (kolor, krycie, marginesy, zaokrąglone rogi, bez tła albo dopasowany do tekstu),
  wyrównanie, szerokość, wiersze, interlinia, WIELKIE LITERY, słowa, które płynnie się pojawiają, gdy są
  wypowiadane, wiersze, które płynnie przesuwają się w górę, oraz czas, przez jaki napisy zostają po ustaniu mowy.
  Każde źródło napisów ma własny wygląd, więc każda scena może mieć swój. Gdy nie streamujesz ani nie nagrywasz,
  źródło pokazuje przykład, więc możesz dopracowywać styl na bieżąco.
- **Albo do źródła Tekst.** Masz już źródło Tekst (GDI+) lub Tekst (FreeType 2) ze stylem, który ci odpowiada? Filtr
  może zamiast tego wpisywać do niego napisy (ustaw w nim czcionkę, która ma litery danego języka: chiński wymaga tam
  chińskiej czcionki, a źródło Napisy NowCaption samo ją znajduje). Do perskiego i innych języków pisanych od prawej
  do lewej używaj źródła Napisy NowCaption: źródła Tekst w OBS dostają tekst przygotowany dla nich, ale najlepiej
  rysuje go właśnie to źródło.
- **Napisy w samym streamie.** Może też wysyłać napisy w samym streamie, dla platform, na których widzowie
  mogą włączyć napisy w odtwarzaczu (CC).
- **Pliki napisów.** Każde nagranie dostaje obok siebie plik napisów `.srt`, gotowy do przesłania razem z filmem.
- **Poprawki słów i filtr wulgaryzmów.** Popraw nazwy i słowa, które model mowy słyszy źle, na przykład
  obstudio → OBS Studio, albo ustal pisownię słowa, np. OBS; a jeśli chcesz, wulgaryzmy zostaną
  zamaskowane, ukryte lub usunięte.
- **30 języków.** Angielski oraz arabski (العربية), bułgarski (Български), chiński (普通话), chorwacki (Hrvatski), czeski
  (Čeština), duński (Dansk), niderlandzki (Nederlands), fiński (Suomi), francuski (Français), niemiecki (Deutsch),
  grecki (Ελληνικά), hebrajski (עברית), hindi (हिन्दी), węgierski (Magyar), indonezyjski (Bahasa Indonesia), włoski
  (Italiano), japoński (日本語), litewski (Lietuvių), perski (فارسی), polski (Polski), portugalski (Português), rumuński
  (Română), rosyjski (Русский), słowacki (Slovenčina), hiszpański (Español), szwedzki (Svenska), turecki (Türkçe),
  ukraiński (Українська) i wietnamski (Tiếng Việt). Każdy język jest pobierany raz, gdy go wybierzesz (około 120 MB;
  chiński 166 MB), i zostaje na twoim komputerze.
- **Lekki dla komputera.** Model mowy działa na jednym wątku procesora, obok twojej gry i enkodera; do napisów nie
  jest używana karta graficzna.

Wkrótce: **tłumaczenie** napisów na żywo. Gdy wszystkie języki będą gotowe, NowCaption będzie tłumaczyć napisy na inny
język w miarę ich pojawiania się, w czasie rzeczywistym.

## Prywatność

- **Twój dźwięk zostaje na twoim komputerze.** Mowa jest rozpoznawana na twoim własnym komputerze, offline. Dźwięk
  nigdy nie jest przesyłany do internetu, nagrywany przez wtyczkę ani nigdzie wysyłany.
- **Napisy powstają tylko z tego, co mogą usłyszeć twoi widzowie:** nie ma ich, gdy źródło jest wyciszone lub ściszone
  do zera, gdy klawisz „naciśnij, aby mówić” nie jest wciśnięty ani gdy źródło jest wyłączone lub nie jest częścią
  twojego streamu albo nagrania.
- **Bez konta, bez śledzenia.** Bez logowania, bez analityki, bez telemetrii, bez raportów o awariach, bez sprawdzania
  aktualizacji.
- **Online tylko po kliknięciu.** Wtyczka łączy się z siecią tylko wtedy, gdy naciśniesz **Pobierz** (angielski lub
  inny język) albo **Sprawdź nowe języki**. Języki pochodzą z wydań samego NowCaption na GitHubie i Hugging Face,
  przez HTTPS, a każdy plik przed użyciem jest sprawdzany według swojej sumy SHA-256. Jedyne, co wtyczka wysyła, to
  jej nazwa i wersja (np. `NowCaption-OBS/0.1.0`), jak przy każdym pobieraniu.
- **Napisy trafiają tylko tam, gdzie je wyślesz:** do twojej sceny, do wybranego przez ciebie źródła Tekst, do pliku
  `.srt` obok twoich nagrań oraz, jeśli to włączysz, do napisów w streamie, które razem z nim trafiają na platformę,
  na której streamujesz.
- Gdy język zostanie pobrany, działa zupełnie bez internetu.

## Jak używać

1. W OBS kliknij prawym przyciskiem myszy swój mikrofon (lub dowolne źródło dźwięku) w panelu Mikser dźwięku, wybierz
   **Filtry**, naciśnij **+** i wybierz **NowCaption**.
2. Wybierz **Język mówiony** i za pierwszym razem naciśnij **Pobierz**.
3. Dodaj do sceny źródło **Napisy NowCaption**, w polu **Napisy ze źródła** wybierz to samo źródło dźwięku i nadaj
   napisom styl. (Źródło może też samo włączyć NowCaption dla źródła dźwięku.)

Opcjonalnie, w ustawieniach filtru: źródło Tekst, do którego mają trafiać napisy, napisy wysyłane w streamie oraz
pliki napisów obok nagrań (domyślnie włączone).

## Instalacja

Pobierz pakiet dla swojego systemu ze strony Releases i zainstaluj go jak każdą wtyczkę OBS:

- **Windows:** rozpakuj do `C:\ProgramData\obs-studio\plugins\`. W przypadku przenośnej wersji OBS
  (`obs64.exe --portable`) skopiuj `nowcaption-obs\bin\64bit\*` do jej folderu `obs-plugins\64bit\`, a
  `nowcaption-obs\data\*` do `data\obs-plugins\nowcaption-obs\`.
- **macOS:** otwórz plik `.pkg` (instaluje się tylko dla twojego użytkownika, w
  `~/Library/Application Support/obs-studio/plugins`). Jeśli macOS nie chce go otworzyć, bo nie może zweryfikować
  dewelopera, otwórz **Ustawienia systemowe → Prywatność i ochrona** i naciśnij **Otwórz mimo to**. Przy pierwszym
  uruchomieniu OBS macOS może też zapytać o wirtualną kamerę OBS: należy ona do OBS, nie do NowCaption.
- **Linux** (komputery 64-bitowe, glibc 2.38 lub nowsza):
  - **Ubuntu 24.04 lub nowsze, Linux Mint 22, Pop!_OS 24.04 i Zorin OS 18:** zainstaluj pakiet `.deb`
    (`sudo apt install ./nowcaption-obs-*-x86_64-linux-gnu.deb`). W Ubuntu 24.04 i systemach na nim opartych
    systemowy OBS jest zbyt stary (30.0): najpierw zainstaluj OBS z oficjalnego PPA OBS
    (`sudo add-apt-repository ppa:obsproject/obs-studio` i `sudo apt install obs-studio`).
  - **Każda inna dystrybucja z własnym OBS** (Fedora, Arch Linux, CachyOS, EndeavourOS, Manjaro, openSUSE, NixOS i
    inne): rozpakuj `nowcaption-obs-*-user-folder.tar.xz` do `~/.config/obs-studio/plugins/`
    (`mkdir -p ~/.config/obs-studio/plugins && tar -xJf nowcaption-obs-*-user-folder.tar.xz -C ~/.config/obs-studio/plugins/`).
  - **OBS z Flathuba** (Bazzite, SteamOS lub dowolna dystrybucja): rozpakuj ten sam pakiet do własnego folderu
    Flatpaka, `~/.var/app/com.obsproject.Studio/config/obs-studio/plugins/`.
  - **Nieobsługiwane:** Ubuntu 22.04 i Debian 12 (system jest zbyt stary). Własny OBS Debiana 13 (30.2) również
    jest zbyt stary: w Debianie 13 użyj OBS z Flathuba.
  - Lista przetestowanych dystrybucji jest w [angielskim README](../../README.md#tested-distributions).

Silnik mowy (sherpa-onnx i ONNX Runtime) jest wbudowany we wtyczkę, więc działa obok innych wtyczek, które mają własny
ONNX Runtime (przetestowano obok innej wtyczki do napisów, która go ma: [docs/TEST-RESULTS.md](../TEST-RESULTS.md)).

Wtyczka niczego nie pobiera, dopóki nie naciśniesz Pobierz (lub Sprawdź nowe języki). Angielski pochodzi z
repozytorium NowCaption na Hugging Face (`huggingface.co/Techlm77/nowcaption-models`), pozostałe języki z wydań
NowCaption na GitHubie. Skąd bierze się zaufanie: sumy SHA-256 angielskiego są wbudowane we wtyczkę; sumy SHA-256
pozostałych języków znajdują się na liście języków, która jest dołączona do wtyczki i aktualizowana przez HTTPS z
wydań NowCaption na GitHubie, gdy naciśniesz Sprawdź nowe języki. Każdy plik przed użyciem jest sprawdzany według
swojej sumy SHA-256, a plik, który się nie zgadza, nie zostaje zainstalowany. (Jeśli w systemie Windows zapora
sieciowa nie pozwala Windowsowi sprawdzić, czy certyfikat strony internetowej został unieważniony, pobieranie i tak
jest kontynuowane, jak w przeglądarce internetowej: certyfikat, o którym wiadomo, że został unieważniony, nadal jest
odrzucany.)

---

NowCaption™ jest znakiem towarowym Techlm77.
