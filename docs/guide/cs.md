[English](../../README.md)

<p align="center"><img src="../nowcaption-icon.svg" width="96" alt=""></p>

# NowCaption pro OBS

Živé titulky pro vaše streamy a videa, vytvářené přímo ve vašem počítači vlastními modely rozpoznávání řeči
NowCaption. Přidejte NowCaption k mikrofonu, ke zvuku plochy, ke hře nebo k jakémukoli jinému zdroji zvuku v OBS Studiu
a to, co zazní, se objeví jako titulky ve vašem streamu: na Twitchi, YouTube, Kicku, Facebooku, Instagramu a na každé
další platformě, kde streamujete nebo kam nahráváte videa. Titulky i soubory titulků, které se ukládají vedle vašich
nahrávek, můžete volně používat na svých vlastních kanálech.

NowCaption pro OBS funguje ve Windows, macOS a Linuxu, s OBS Studiem 31 nebo novějším.

## Co umí

- **Titulky z jakéhokoli zdroje zvuku.** Filtr NowCaption poslouchá jeden zdroj zvuku: váš mikrofon, hovor s hostem,
  zvuk plochy, hru, video ve zdroji Média. Zvuk nikdy neopustí váš počítač.
- **Titulky na obrazovce, ve vašem stylu.** Přidejte do scény zdroj *Titulky NowCaption* a upravte jeho vzhled:
  jakékoli nainstalované písmo, velikost a tloušťka, barvy textu (bílá, žlutá, limetková, azurová a další, nebo
  vlastní), obrys, jemný vržený stín, podkladový rámeček (barva, krytí, odsazení, zaoblené rohy, nebo žádný, nebo
  přizpůsobený textu), zarovnání, šířka, řádky, řádkování, VELKÁ PÍSMENA, slova, která se plynule objevují, jak
  zaznívají, řádky, které plynule vyjíždějí nahoru, a jak dlouho titulky zůstanou po skončení řeči. Každý zdroj titulků
  má svůj vlastní vzhled, takže každá scéna může mít svůj. Když nestreamujete ani nenahráváte, zobrazuje ukázku, abyste
  mohli vzhled ladit naživo.
- **Nebo do textového zdroje.** Máte už zdroj Text (GDI+) nebo Text (FreeType 2) upravený tak, jak se vám líbí? Filtr
  může titulky zapisovat místo toho do něj (nastavte mu písmo, které obsahuje písmena daného jazyka: čínština tam
  potřebuje čínské písmo, zatímco zdroj Titulky NowCaption si ho najde sám). Pro perštinu a další jazyky psané zprava
  doleva použijte zdroj Titulky NowCaption: textové zdroje OBS dostanou text pro ně upravený, ale nejlépe ho vykreslí
  právě tento zdroj.
- **Titulky přímo ve streamu.** Může také posílat titulky přímo ve streamu, pro platformy, kde si diváci
  mohou titulky zapnout v přehrávači (CC).
- **Soubory titulků.** Každá nahrávka dostane vedle sebe soubor titulků `.srt`, připravený k nahrání spolu s videem.
- **Opravy slov a filtr vulgarismů.** Opravte jména a slova, která model řeči slyší špatně, například
  obstudio → OBS Studio, nebo určete, jak se slovo píše, například OBS; a pokud chcete, vulgarismy
  maskujte, skryjte nebo odstraňte.
- **30 jazyků.** Angličtina a dále arabština (العربية), bulharština (Български), čínština (普通话), chorvatština
  (Hrvatski), čeština, dánština (Dansk), nizozemština (Nederlands), finština (Suomi), francouzština (Français), němčina
  (Deutsch), řečtina (Ελληνικά), hebrejština (עברית), hindština (हिन्दी), maďarština (Magyar), indonéština (Bahasa
  Indonesia), italština (Italiano), japonština (日本語), litevština (Lietuvių), perština (فارسی), polština (Polski),
  portugalština (Português), rumunština (Română), ruština (Русский), slovenština (Slovenčina), španělština (Español),
  švédština (Svenska), turečtina (Türkçe), ukrajinština (Українська) a vietnamština (Tiếng Việt). Každý jazyk se stáhne
  jednou, když si ho vyberete (asi 120 MB; čínština 166 MB), a zůstane ve vašem počítači.
- **Šetrný k počítači.** Model rozpoznávání řeči běží na jednom vlákně procesoru vedle vaší hry a enkodéru; pro titulky
  se nepoužívá žádná grafická karta.

Brzy: živý **překlad** titulků. Až budou hotové všechny jazyky, bude NowCaption překládat titulky do jiného jazyka
v reálném čase, jak se budou objevovat.

## Ochrana soukromí

- **Váš zvuk zůstává ve vašem počítači.** Řeč se rozpoznává ve vašem vlastním počítači, offline. Zvuk se nikdy
  nenahrává na internet, plugin ho nezaznamenává a nikam se neodesílá.
- **Titulkuje se jen to, co může slyšet vaše publikum:** nic, když je zdroj ztlumený nebo stažený na nulu, když není
  stisknutá klávesa push-to-talk, když je zdroj vypnutý nebo když není součástí vašeho streamu ani nahrávky.
- **Žádný účet, žádné sledování.** Žádné přihlašování, žádná analytika, žádná telemetrie, žádná hlášení o pádech,
  žádné kontroly aktualizací.
- **Online jen tehdy, když kliknete.** Plugin se připojí k internetu jen tehdy, když stisknete **Stáhnout**
  (angličtinu nebo jiný jazyk) nebo **Zkontrolovat nové jazyky**. Jazyky pocházejí z vlastních vydání NowCaption na
  GitHubu a Hugging Face, přes HTTPS, a každý soubor se před použitím ověří podle svého otisku SHA-256. Jediné, co
  plugin odesílá, je jeho název a verze (například `NowCaption-OBS/0.1.0`), jako při každém stahování.
- **Titulky jdou jen tam, kam je pošlete:** do vaší scény, do textového zdroje, který vyberete, do souboru `.srt`
  vedle vašich vlastních nahrávek a, pokud to zapnete, jako titulky ve streamu, které putují s vaším streamem na
  platformu, kde streamujete.
- Jakmile je jazyk stažený, funguje úplně bez internetu.

## Jak ho používat

1. V OBS klikněte ve Směšovači zvuku pravým tlačítkem na svůj mikrofon (nebo jakýkoli zdroj zvuku), zvolte
   **Filtry**, stiskněte **+** a vyberte **NowCaption**.
2. Zvolte **Mluvený jazyk** a při prvním použití stiskněte **Stáhnout**.
3. Přidejte do scény zdroj **Titulky NowCaption**, v poli **Titulky ze zdroje** vyberte stejný zdroj zvuku a upravte
   vzhled. (Zdroj za vás umí NowCaption pro zdroj zvuku i zapnout.)

Volitelně v nastavení filtru: textový zdroj, do kterého se titulky zapisují, titulky posílané ve streamu a soubory
titulků vedle vašich nahrávek (ve výchozím stavu zapnuto).

## Instalace

Stáhněte si balíček pro svůj systém ze stránky Releases a nainstalujte ho jako jakýkoli jiný plugin pro OBS:

- **Windows:** rozbalte do `C:\ProgramData\obs-studio\plugins\`. U přenosné verze OBS (`obs64.exe --portable`)
  zkopírujte `nowcaption-obs\bin\64bit\*` do její složky `obs-plugins\64bit\` a `nowcaption-obs\data\*` do
  `data\obs-plugins\nowcaption-obs\`.
- **macOS:** otevřete `.pkg` (nainstaluje se jen pro vašeho uživatele, do
  `~/Library/Application Support/obs-studio/plugins`). Pokud ho macOS neotevře, protože nemůže ověřit vývojáře,
  otevřete **Nastavení systému → Soukromí a zabezpečení** a stiskněte **Přesto otevřít**. Při prvním spuštění OBS se
  macOS může zeptat i na virtuální kameru OBS: ta patří OBS, ne NowCaption.
- **Linux** (64bitové počítače, glibc 2.38 nebo novější):
  - **Ubuntu 24.04 nebo novější, Linux Mint 22, Pop!_OS 24.04 a Zorin OS 18:** nainstalujte `.deb`
    (`sudo apt install ./nowcaption-obs-*-x86_64-linux-gnu.deb`). V Ubuntu 24.04 a systémech na něm založených je
    vlastní OBS systému příliš staré (30.0): nejprve nainstalujte OBS z vlastního PPA projektu OBS
    (`sudo add-apt-repository ppa:obsproject/obs-studio` a `sudo apt install obs-studio`).
  - **Jakákoli jiná distribuce s vlastním OBS** (Fedora, Arch Linux, CachyOS, EndeavourOS, Manjaro, openSUSE, NixOS
    a další): rozbalte `nowcaption-obs-*-user-folder.tar.xz` do `~/.config/obs-studio/plugins/`
    (`mkdir -p ~/.config/obs-studio/plugins && tar -xJf nowcaption-obs-*-user-folder.tar.xz -C ~/.config/obs-studio/plugins/`).
  - **OBS z Flathubu** (Bazzite, SteamOS nebo jakákoli distribuce): rozbalte stejný balíček místo toho do vlastní
    složky Flatpaku, `~/.var/app/com.obsproject.Studio/config/obs-studio/plugins/`.
  - **Nepodporováno:** Ubuntu 22.04 a Debian 12 (systém je příliš starý). Vlastní OBS Debianu 13 (30.2) je také
    příliš staré: v Debianu 13 použijte OBS z Flathubu.
  - Seznam otestovaných distribucí je v [anglickém README](../../README.md#tested-distributions).

Rozpoznávání řeči (sherpa-onnx a ONNX Runtime) je zabudované přímo v pluginu, takže funguje i vedle jiných pluginů,
které si přinášejí vlastní ONNX Runtime (vyzkoušeno vedle jiného pluginu pro titulky, který to dělá:
[TEST-RESULTS.md](../TEST-RESULTS.md)).

Plugin nic nestahuje, dokud nestisknete Stáhnout (nebo Zkontrolovat nové jazyky). Angličtina pochází z repozitáře
NowCaption na Hugging Face (`huggingface.co/Techlm77/nowcaption-models`), ostatní jazyky z vydání NowCaption na
GitHubu. Odkud pochází důvěra: otisky SHA-256 angličtiny jsou zabudované v pluginu; otisky SHA-256 ostatních jazyků
jsou v seznamu jazyků, který je součástí pluginu a aktualizuje se přes HTTPS z vydání NowCaption na GitHubu, když
stisknete Zkontrolovat nové jazyky. Každý soubor se před použitím ověří podle svého otisku SHA-256 a soubor, který
nesouhlasí, se nenainstaluje. (Pokud ve Windows brána firewall zabrání systému ověřit, zda byl certifikát webu
odvolán, stahování přesto pokračuje, jako ve webovém prohlížeči: certifikát, o kterém je známo, že byl odvolán, je
i tak odmítnut.)

NowCaption™ je ochranná známka Techlm77.
