[English](../../README.md)

<p align="center"><img src="../nowcaption-icon.svg" width="96" alt=""></p>

# NowCaption pre OBS

Živé titulky pre vaše streamy a videá, vytvárané priamo vo vašom počítači vlastnými rečovými modelmi NowCaption.
Pridajte NowCaption k mikrofónu, zvuku plochy, hre alebo akémukoľvek inému zdroju zvuku v OBS Studio a to, čo zaznie,
sa zobrazí ako titulky vo vašom streame: na Twitchi, YouTube, Kicku, Facebooku, Instagrame a na každej inej
platforme, na ktorej streamujete alebo kam nahrávate videá. Titulky aj súbory titulkov, ktoré plugin ukladá vedľa
vašich nahrávok, môžete voľne používať na vlastných kanáloch.

NowCaption pre OBS funguje vo Windows, macOS a Linuxe, s OBS Studio 31 alebo novším.

## Čo robí

- **Titulky z akéhokoľvek zdroja zvuku.** Filter NowCaption počúva jeden zdroj zvuku: váš mikrofón, hovor s hosťom,
  zvuk plochy, hru, video v zdroji Médiá. Zvuk nikdy neopustí váš počítač.
- **Titulky na obrazovke, vo vašom štýle.** Pridajte do scény zdroj *Titulky NowCaption* a nastavte jeho vzhľad:
  akékoľvek nainštalované písmo, veľkosť a hrúbka, farby textu (biela, žltá, limetková, azúrová a ďalšie, alebo
  vlastná), obrys, jemný tieň, rámček pozadia (farba, krytie, odsadenie, zaoblené rohy, alebo žiadny, alebo
  prispôsobený textu), zarovnanie, šírka, riadky, riadkovanie, VEĽKÉ PÍSMENÁ, slová, ktoré sa plynulo objavujú tak,
  ako zaznievajú, riadky, ktoré plynulo kĺžu nahor, a ako dlho titulky zostanú po tom, čo reč utíchne. Každý zdroj
  titulkov má vlastný vzhľad, takže každá scéna môže mať svoj. Keď práve nestreamujete ani nenahrávate, zdroj
  zobrazuje ukážku, aby ste mohli vzhľad upravovať naživo.
- **Alebo do zdroja Text.** Už máte zdroj Text (GDI+) alebo Text (FreeType 2) upravený podľa seba? Filter môže
  namiesto toho zapisovať titulky doň (nastavte mu písmo, ktoré má písmená daného jazyka: čínština tam potrebuje
  čínske písmo, kým zdroj Titulky NowCaption si ho nájde sám). Pre perzštinu a ďalšie jazyky písané sprava
  doľava použite zdroj Titulky NowCaption: textové zdroje OBS dostanú text pripravený pre ne, ale najlepšie ho
  vykreslí práve tento zdroj.
- **Titulky priamo v streame.** Môže tiež posielať titulky priamo v streame pre platformy, ktoré divákom
  umožňujú zapnúť si titulky v prehrávači (CC).
- **Súbory titulkov.** Každá nahrávka dostane vedľa seba súbor titulkov `.srt`, pripravený na nahranie spolu s videom.
- **Opravy slov a filter vulgarizmov.** Opravte mená a slová, ktoré model reči počuje nesprávne, napríklad obstudio →
  OBS Studio, alebo určte, ako sa slovo píše, napríklad OBS; a ak chcete, vulgarizmy sa zamaskujú, skryjú alebo
  odstránia.
- **30 jazykov.** Angličtina a ďalej arabčina (العربية), bulharčina (Български), čínština (普通话), chorvátčina (Hrvatski),
  čeština (Čeština), dánčina (Dansk), holandčina (Nederlands), fínčina (Suomi), francúzština (Français), nemčina
  (Deutsch), gréčtina (Ελληνικά), hebrejčina (עברית), hindčina (हिन्दी), maďarčina (Magyar), indonézština (Bahasa
  Indonesia), taliančina (Italiano), japončina (日本語), litovčina (Lietuvių), perzština (فارسی), poľština (Polski),
  portugalčina (Português), rumunčina (Română), ruština (Русский), slovenčina (Slovenčina), španielčina (Español),
  švédčina (Svenska), turečtina (Türkçe), ukrajinčina (Українська) a vietnamčina (Tiếng Việt). Každý jazyk sa stiahne
  raz, keď si ho vyberiete (asi 120 MB; čínština 166 MB), a zostane vo vašom počítači.
- **Nenáročný na počítač.** Rečový model beží na jednom vlákne procesora, popri vašej hre a enkodéri; na titulky sa
  nepoužíva grafická karta.

Pripravujeme: živý **preklad** titulkov. Keď budú všetky jazyky hotové, NowCaption bude prekladať titulky do iného
jazyka hneď, ako sa objavia, v reálnom čase.

## Súkromie

- **Váš zvuk zostáva vo vašom počítači.** Reč sa rozpoznáva priamo vo vašom počítači, offline. Zvuk sa nikdy
  nenahráva na internet, plugin ho nezaznamenáva ani ho nikam neposiela.
- **Titulkuje sa iba to, čo môže počuť vaše publikum:** nič, keď je zdroj stlmený alebo stiahnutý na nulu, keď nie je
  stlačený kláves push-to-talk, keď je zdroj vypnutý alebo keď nie je súčasťou vášho streamu ani nahrávky.
- **Žiadny účet, žiadne sledovanie.** Žiadne prihlasovanie, žiadna analytika, žiadna telemetria, žiadne hlásenia o
  pádoch, žiadne kontroly aktualizácií.
- **Online iba po kliknutí.** Plugin sa pripojí na internet iba vtedy, keď stlačíte **Stiahnuť** (angličtinu alebo
  iný jazyk) alebo **Skontrolovať nové jazyky**. Jazyky pochádzajú z vlastných vydaní NowCaption na GitHube a Hugging
  Face, cez HTTPS, a každý súbor sa pred použitím overí podľa jeho SHA-256. Jediné, čo plugin posiela, je jeho názov
  a verzia (napríklad `NowCaption-OBS/0.1.0`), ako pri každom sťahovaní.
- **Titulky idú iba tam, kam ich pošlete:** do vašej scény, do zdroja Text, ktorý vyberiete, do súboru `.srt` vedľa
  vašich nahrávok a, ak to zapnete, do titulkov v streame, ktoré putujú spolu so streamom na platformu, na ktorú
  streamujete.
- Keď je jazyk stiahnutý, funguje úplne bez internetu.

## Ako ho používať

1. V OBS kliknite pravým tlačidlom myši na mikrofón (alebo akýkoľvek zdroj zvuku) v paneli Zvukový zmiešavač, vyberte
   **Filtre**, stlačte **+** a zvoľte **NowCaption**.
2. Vyberte **Hovorený jazyk** a pri prvom použití stlačte **Stiahnuť**.
3. Pridajte do scény zdroj **Titulky NowCaption**, v poli **Titulky zo zdroja** vyberte ten istý zdroj zvuku a
   nastavte vzhľad. (Zdroj vám môže NowCaption pre zdroj zvuku zapnúť aj sám.)

Voliteľne, v nastaveniach filtra: zdroj Text, do ktorého sa majú zapisovať titulky, titulky posielané v streame a
súbory titulkov vedľa nahrávok (predvolene zapnuté).

## Inštalácia

Stiahnite balík pre svoj systém zo stránky Releases a nainštalujte ho ako akýkoľvek plugin OBS:

- **Windows:** rozbaľte do `C:\ProgramData\obs-studio\plugins\`. Pre prenosné OBS (`obs64.exe --portable`)
  skopírujte `nowcaption-obs\bin\64bit\*` do jeho priečinka `obs-plugins\64bit\` a `nowcaption-obs\data\*` do
  `data\obs-plugins\nowcaption-obs\`.
- **macOS:** otvorte `.pkg` (nainštaluje sa iba pre vášho používateľa, do
  `~/Library/Application Support/obs-studio/plugins`). Ak ho macOS neotvorí, pretože nemôže overiť vývojára, otvorte
  **Systémové nastavenia → Súkromie a bezpečnosť** a stlačte **Napriek tomu otvoriť**. Pri prvom spustení OBS sa
  macOS môže opýtať aj na virtuálnu kameru OBS: tá patrí OBS, nie NowCaption.
- **Linux** (64-bitové počítače, glibc 2.38 alebo novšia):
  - **Ubuntu 24.04 alebo novšie, Linux Mint 22, Pop!_OS 24.04 a Zorin OS 18:** nainštalujte `.deb`
    (`sudo apt install ./nowcaption-obs-*-x86_64-linux-gnu.deb`). V Ubuntu 24.04 a systémoch na ňom založených je
    vlastné OBS systému príliš staré (30.0): najprv nainštalujte OBS z vlastného PPA projektu OBS
    (`sudo add-apt-repository ppa:obsproject/obs-studio` a `sudo apt install obs-studio`).
  - **Akákoľvek iná distribúcia s vlastným OBS** (Fedora, Arch Linux, CachyOS, EndeavourOS, Manjaro, openSUSE,
    NixOS a ďalšie): rozbaľte `nowcaption-obs-*-user-folder.tar.xz` do `~/.config/obs-studio/plugins/`
    (`mkdir -p ~/.config/obs-studio/plugins && tar -xJf nowcaption-obs-*-user-folder.tar.xz -C ~/.config/obs-studio/plugins/`).
  - **OBS z Flathubu** (Bazzite, SteamOS alebo akákoľvek distribúcia): rozbaľte rovnaký balík namiesto toho do
    vlastného priečinka Flatpaku, `~/.var/app/com.obsproject.Studio/config/obs-studio/plugins/`.
  - **Nepodporované:** Ubuntu 22.04 a Debian 12 (systém je príliš starý). Vlastné OBS Debianu 13 (30.2) je tiež
    príliš staré: v Debiane 13 použite OBS z Flathubu.
  - Zoznam otestovaných distribúcií je v [anglickom README](../../README.md#tested-distributions).

Rečový engine (sherpa-onnx a ONNX Runtime) je zabudovaný v plugine, takže funguje popri iných pluginoch, ktoré si
prinášajú vlastný ONNX Runtime (otestované popri inom plugine na titulky, ktorý to robí:
[docs/TEST-RESULTS.md](../TEST-RESULTS.md)).

Plugin nič nesťahuje, kým nestlačíte Stiahnuť (alebo Skontrolovať nové jazyky). Angličtina pochádza z repozitára
NowCaption na Hugging Face (`huggingface.co/Techlm77/nowcaption-models`), ostatné jazyky z vydaní NowCaption na
GitHube. Odkiaľ pochádza dôvera: hodnoty SHA-256 pre angličtinu sú zabudované v plugine; hodnoty SHA-256 ostatných
jazykov sú v zozname jazykov, ktorý je súčasťou pluginu a aktualizuje sa cez HTTPS z vydaní NowCaption na GitHube,
keď stlačíte Skontrolovať nové jazyky. Každý súbor sa pred použitím overí podľa jeho SHA-256 a súbor, ktorý nesedí,
sa nenainštaluje. (Ak vo Windows brána firewall zabráni systému Windows overiť, či bol certifikát webovej stránky
odvolaný, sťahovanie aj tak pokračuje, ako vo webovom prehliadači: certifikát, o ktorom je známe, že bol odvolaný, sa
naďalej odmieta.)

---

NowCaption™ je ochranná známka Techlm77.
