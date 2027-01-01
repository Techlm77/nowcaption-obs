[English](../../README.md)

<p align="center"><img src="../nowcaption-icon.svg" width="96" alt=""></p>

# NowCaption OBS-hez

Élő feliratok a streamjeihez és videóihoz, amelyeket a NowCaption saját beszédfelismerő modelljei készítenek az Ön
saját számítógépén. Adja hozzá a NowCaption szűrőt egy mikrofonhoz, az asztali hanghoz, egy játékhoz vagy bármely más
hangforráshoz az OBS Studióban, és az elhangzottak feliratként jelennek meg a streamjében: a Twitchen, a YouTube-on, a
Kicken, a Facebookon, az Instagramon és minden más platformon, ahol streamel, vagy ahová feltölt. A feliratokat és a
felvételei mellé mentett feliratfájlokat szabadon használhatja a saját csatornáin.

A NowCaption OBS-hez Windows, macOS és Linux rendszeren működik, OBS Studio 31 vagy újabb verzióval.

## Mit tud

- **Feliratok bármely hangforrásból.** A NowCaption szűrő egyetlen hangforrást figyel: a mikrofonját, egy vendég
  hívását, az asztali hangot, egy játékot, egy Média forrásban lévő videót. A hang soha nem hagyja el a számítógépét.
- **Feliratok a képen, az Ön stílusában.** Adjon hozzá egy jelenethez egy *NowCaption feliratok* forrást, és alakítsa
  ki a megjelenését: bármely telepített betűtípus, méret és vastagság, szövegszínek (fehér, sárga, limezöld, cián és még
  több, vagy saját szín), körvonal, lágy vetett árnyék, háttérdoboz (szín, áttetszőség, belső margó, lekerekített
  sarkok, vagy doboz nélkül, vagy a szöveghez igazítva), igazítás, szélesség, sorok, sorköz, NAGYBETŰK, kimondásuk
  közben előtűnő szavak, felfelé csúszó sorok, és hogy a feliratok mennyi ideig maradnak a beszéd vége után. Minden
  feliratforrásnak saját megjelenése van, így minden jelenetnek lehet sajátja. Amíg nem streamel és nem vesz fel,
  mintaszöveget mutat, így élőben alakíthatja a megjelenését.
- **Vagy egy szövegforrásba.** Van már kedvére formázott Szöveg (GDI+) vagy Szöveg (FreeType 2) forrása? A szűrő a
  feliratokat abba is beírhatja (adjon neki olyan betűtípust, amely tartalmazza a nyelv betűit: a kínaihoz ott kínai
  betűtípus kell, míg a NowCaption feliratok forrás magától talál egyet). A perzsához és a többi jobbról balra írt
  nyelvhez használja a NowCaption feliratok forrást: az OBS szövegforrásai a nekik előkészített szöveget kapják, de
  ez a forrás rajzolja meg a legjobban.
- **Feliratok a streamben.** A szűrő a feliratokat magában a streamben is elküldheti azoknak a
  platformoknak, ahol a nézők a lejátszóban bekapcsolhatják a feliratot (CC).
- **Feliratfájlok.** Minden felvétel mellé `.srt` feliratfájl kerül, amelyet rögtön feltölthet a videóval együtt.
- **Szójavítások és trágárságszűrő.** Javítsa a beszédmodell által rosszul hallott neveket és szavakat, például
  obstudio → OBS Studio, vagy adja meg egy szó írásmódját, például OBS; és ha szeretné, a trágár szavakat
  kitakarja, elrejti vagy eltávolítja.
- **30 nyelv.** Angol, valamint arab (العربية), bolgár (Български), kínai (普通话), horvát (Hrvatski), cseh (Čeština), dán
  (Dansk), holland (Nederlands), finn (Suomi), francia (Français), német (Deutsch), görög (Ελληνικά), héber (עברית),
  hindi (हिन्दी), magyar, indonéz (Bahasa Indonesia), olasz (Italiano), japán (日本語), litván (Lietuvių), perzsa (فارسی),
  lengyel (Polski), portugál (Português), román (Română), orosz (Русский), szlovák (Slovenčina), spanyol (Español),
  svéd (Svenska), török (Türkçe), ukrán (Українська) és vietnámi (Tiếng Việt). Minden nyelv egyszer töltődik le, amikor
  kiválasztja (kb. 120 MB; a kínai 166 MB), és a számítógépén marad.
- **Kíméli a számítógépét.** A beszédfelismerő modell egyetlen CPU-szálon fut a játéka és a kódolója mellett; a
  feliratokhoz nem használ videokártyát.

Hamarosan: a feliratok élő **fordítása**. Amint minden nyelv elkészül, a NowCaption valós időben, megjelenésük közben
fordítja le a feliratokat egy másik nyelvre.

## Adatvédelem

- **A hang a számítógépén marad.** A beszédfelismerés az Ön saját számítógépén történik, offline. A hang soha nem kerül
  feltöltésre vagy elküldésre sehová, és a bővítmény nem is rögzíti.
- **Csak az kerül feliratra, amit a közönsége is hallhat:** semmi, amíg a forrás el van némítva vagy nullára van
  halkítva, amíg a push-to-talk gomb nincs lenyomva, illetve amíg a forrás ki van kapcsolva, vagy nem része a
  streamjének vagy a felvételének.
- **Nincs fiók, nincs követés.** Nincs bejelentkezés, nincs analitika, nincs telemetria, nincsenek hibajelentések,
  nincs frissítéskeresés.
- **Csak akkor online, ha Ön kattint.** A bővítmény csak akkor kapcsolódik az internethez, amikor megnyomja a
  **… letöltése** gombot (angol vagy más nyelv esetén) vagy az **Új nyelvek keresése** gombot. A nyelvek a NowCaption
  saját kiadásaiból érkeznek a GitHubról és a Hugging Face-ről, HTTPS-en keresztül, és használat előtt minden fájlt a
  SHA-256 értéke alapján ellenőriz. Az egyetlen, amit elküld, a neve és a verziója (például `NowCaption-OBS/0.1.0`),
  ahogy minden letöltés.
- **A feliratok csak oda kerülnek, ahová Ön küldi őket:** a jelenetébe, egy Ön által választott szövegforrásba, egy
  `.srt` fájlba a saját felvételei mellé, és ha bekapcsolja, a streamfeliratokba, amelyek a streamjével együtt jutnak
  el arra a platformra, ahol streamel.
- Ha egy nyelv már le van töltve, egyáltalán nincs szüksége internetre.

## Használat

1. Az OBS Hangkeverőjében kattintson a jobb gombbal a mikrofonjára (vagy bármely hangforrásra), válassza a
   **Szűrők** lehetőséget, nyomja meg a **+** gombot, és válassza a **NowCaption** elemet.
2. Válassza ki a **Beszélt nyelv** értékét, és az első használatkor nyomja meg a **… letöltése** gombot.
3. Adjon hozzá egy **NowCaption feliratok** forrást a jelenetéhez, a **Feliratok forrása** mezőben válassza ki
   ugyanazt a hangforrást, és alakítsa ki a megjelenését. (A forrás Ön helyett be is tudja kapcsolni a NowCaption
   szűrőt egy hangforráson.)

Választható, a szűrő beállításaiban: egy szövegforrás, amelybe a feliratok íródnak, a streamben küldött feliratok és
feliratfájlok a felvételei mellett (alapértelmezés szerint bekapcsolva).

## Telepítés

Töltse le a rendszerének megfelelő csomagot a Releases oldalról, és telepítse úgy, mint bármely OBS-bővítményt:

- **Windows:** csomagolja ki ide: `C:\ProgramData\obs-studio\plugins\`. Hordozható OBS esetén
  (`obs64.exe --portable`) másolja a `nowcaption-obs\bin\64bit\*` tartalmát annak `obs-plugins\64bit\` mappájába, a
  `nowcaption-obs\data\*` tartalmát pedig ide: `data\obs-plugins\nowcaption-obs\`.
- **macOS:** nyissa meg a `.pkg` fájlt (csak az Ön felhasználójának telepít, ide:
  `~/Library/Application Support/obs-studio/plugins`). Ha a macOS nem nyitja meg, mert nem tudja ellenőrizni a
  fejlesztőt, nyissa meg a **Rendszerbeállítások → Adatvédelem és biztonság** panelt, és kattintson a
  **Megnyitás mindenképp** gombra. Az OBS első indításakor a macOS az OBS saját virtuális kamerájáról is kérdezhet: az
  az OBS része, nem a NowCaption bővítményé.
- **Linux** (64 bites gépek, glibc 2.38 vagy újabb):
  - **Ubuntu 24.04 vagy újabb, Linux Mint 22, Pop!_OS 24.04 és Zorin OS 18:** telepítse a `.deb` csomagot
    (`sudo apt install ./nowcaption-obs-*-x86_64-linux-gnu.deb`). Az Ubuntu 24.04-en és az erre épülő rendszereken
    a rendszer saját OBS-e túl régi (30.0): először telepítse az OBS-t az OBS saját PPA-jából
    (`sudo add-apt-repository ppa:obsproject/obs-studio`, majd `sudo apt install obs-studio`).
  - **Bármely más disztribúció saját OBS-sel** (Fedora, Arch Linux, CachyOS, EndeavourOS, Manjaro, openSUSE, NixOS
    és mások): csomagolja ki a `nowcaption-obs-*-user-folder.tar.xz` fájlt ide: `~/.config/obs-studio/plugins/`
    (`mkdir -p ~/.config/obs-studio/plugins && tar -xJf nowcaption-obs-*-user-folder.tar.xz -C ~/.config/obs-studio/plugins/`).
  - **OBS a Flathubról** (Bazzite, SteamOS vagy bármely disztribúció): ehelyett a Flatpak saját mappájába
    csomagolja ki ugyanazt a csomagot: `~/.var/app/com.obsproject.Studio/config/obs-studio/plugins/`.
  - **Nem támogatott:** Ubuntu 22.04 és Debian 12 (a rendszer túl régi). A Debian 13 saját OBS-e (30.2) szintén túl
    régi: Debian 13-on használja a Flathubról telepített OBS-t.
  - A tesztelt disztribúciók listája az [angol README-ben](../../README.md#tested-distributions) található.

A beszédfelismerő motor (sherpa-onnx és ONNX Runtime) be van építve a bővítménybe, így olyan bővítmények mellett is
működik, amelyek saját ONNX Runtime-ot hoznak magukkal (kipróbálva egy másik, ilyen feliratozó bővítmény mellett:
[TEST-RESULTS.md](../TEST-RESULTS.md)).

A bővítmény semmit sem tölt le, amíg meg nem nyomja a … letöltése gombot (vagy az Új nyelvek keresése gombot). Az angol
nyelv a NowCaption Hugging Face-tárolójából érkezik (`huggingface.co/Techlm77/nowcaption-models`), a többi nyelv a
NowCaption GitHub-kiadásaiból. Honnan ered a bizalom: az angol nyelv SHA-256 értékei be vannak építve a bővítménybe; a
többi nyelv SHA-256 értékei a nyelvlistában vannak, amely a bővítménnyel együtt érkezik, és HTTPS-en keresztül frissül
a NowCaption GitHub-kiadásaiból, amikor megnyomja az Új nyelvek keresése gombot. Használat előtt minden fájlt a SHA-256
értéke alapján ellenőriz, és az a fájl, amely nem egyezik, nem települ. (Windowson, ha egy tűzfal megakadályozza, hogy
a Windows ellenőrizze, visszavonták-e egy webhely tanúsítványát, a letöltés ettől még folytatódik, ahogy egy
webböngészőben is: az ismerten visszavont tanúsítványt továbbra is elutasítja.)

A NowCaption™ a Techlm77 védjegye.
