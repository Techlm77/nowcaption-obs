[English](../../README.md)

<p align="center"><img src="../nowcaption-icon.svg" width="96" alt=""></p>

# NowCaption til OBS

Live-undertekster til dine streams og videoer, lavet på din egen computer af NowCaption med dens egne talemodeller.
Føj NowCaption til en mikrofon, din computerlyd, et spil eller en hvilken som helst anden lydkilde i OBS Studio, så
vises det, der bliver sagt, som undertekster i din stream: på Twitch, YouTube, Kick, Facebook, Instagram og alle andre
platforme, du streamer eller uploader til. Underteksterne og de undertekstfiler, der gemmes ved siden af dine
optagelser, er frie at bruge på dine egne kanaler.

NowCaption til OBS virker på Windows, macOS og Linux, med OBS Studio 31 eller nyere.

## Hvad den kan

- **Undertekster fra enhver lydkilde.** NowCaption-filteret lytter til én lydkilde: din mikrofon, et opkald med en
  gæst, computerlyden, et spil, en video i en mediekilde. Lyden forlader aldrig din computer.
- **Undertekster på skærmen, i din stil.** Føj en *NowCaption-undertekster*-kilde til en scene, og giv den dit eget
  udseende: enhver installeret skrifttype, størrelse og vægt, tekstfarver (hvid, gul, limegrøn, cyan og flere, eller
  din egen), en kontur, en blød skygge, en baggrundsboks (farve, gennemsigtighed, indvendig margen, afrundede hjørner,
  eller ingen boks, eller tilpasset teksten), justering, bredde, linjer, linjeafstand, STORE BOGSTAVER, ord, der toner
  frem, mens de bliver sagt, linjer, der glider op, og hvor længe underteksterne bliver stående, efter at talen er
  stoppet. Hver undertekstkilde har sit eget udseende, så hver scene kan have sit eget. Når du ikke streamer eller
  optager, viser den et eksempel, så du kan style den live.
- **Eller i en tekstkilde.** Har du allerede en Tekst (GDI+)- eller Tekst (FreeType 2)-kilde, der er stylet, som du
  kan lide den? Filteret kan i stedet skrive underteksterne ind i den (giv den en skrifttype, der har sprogets
  bogstaver: kinesisk kræver en kinesisk skrifttype der, mens NowCaption-undertekster-kilden selv finder en). Til
  persisk og andre sprog, der skrives fra højre mod venstre, skal du bruge NowCaption-undertekster-kilden: OBS'
  tekstkilder får teksten gjort klar til dem, men den kilde tegner den bedst.
- **Undertekster i selve streamen.** Filteret kan også sende underteksterne med i selve streamen til
  platforme, hvor seerne kan slå undertekster til i deres afspiller (CC).
- **Undertekstfiler.** Hver optagelse får en `.srt`-undertekstfil ved siden af sig, klar til at blive uploadet sammen
  med videoen.
- **Ordrettelser og bandeordsfilter.** Ret navne og ord, som talemodellen hører forkert, f.eks. obstudio →
  OBS Studio, eller bestem, hvordan et ord staves, f.eks. OBS; og hvis du vil, kan bandeord maskeres, skjules
  eller fjernes.
- **30 sprog.** Engelsk samt arabisk (العربية), bulgarsk (Български), kinesisk (普通话), kroatisk (Hrvatski), tjekkisk
  (Čeština), dansk, nederlandsk (Nederlands), finsk (Suomi), fransk (Français), tysk (Deutsch), græsk (Ελληνικά),
  hebraisk (עברית), hindi (हिन्दी), ungarsk (Magyar), indonesisk (Bahasa Indonesia), italiensk (Italiano), japansk
  (日本語), litauisk (Lietuvių), persisk (فارسی), polsk (Polski), portugisisk (Português), rumænsk (Română), russisk
  (Русский), slovakisk (Slovenčina), spansk (Español), svensk (Svenska), tyrkisk (Türkçe), ukrainsk (Українська) og
  vietnamesisk (Tiếng Việt). Hvert sprog downloades én gang, når du vælger det (ca. 120 MB; kinesisk 166 MB), og gemmes
  på din computer.
- **Let for din computer.** Talemodellen kører på én CPU-tråd ved siden af dit spil og din encoder; der bruges intet
  grafikkort til underteksterne.

På vej: live-**oversættelse** af underteksterne. Når alle sprogene er færdige, vil NowCaption oversætte underteksterne
til et andet sprog i realtid, efterhånden som de vises.

## Privatliv

- **Din lyd bliver på din computer.** Tale genkendes på din egen computer, offline. Lyd bliver aldrig uploadet,
  optaget af pluginnet eller sendt nogen steder hen.
- **Kun det, dit publikum kan høre, bliver tekstet:** intet, mens kildens lyd er slået fra eller skruet ned på nul,
  mens push-to-talk-tasten ikke er trykket ned, eller mens kilden er slukket eller ikke er med i din stream eller
  optagelse.
- **Ingen konto, ingen sporing.** Intet login, ingen analyse, ingen telemetri, ingen nedbrudsrapporter, intet tjek for
  opdateringer.
- **Kun online, når du klikker.** Pluginnet går kun online, når du trykker på **Download** (engelsk eller et andet
  sprog) eller **Søg efter nye sprog**. Sprogene kommer fra de udgivelser, NowCaption selv har lagt på GitHub og
  Hugging Face, over HTTPS, og hver fil kontrolleres mod sin SHA-256, før den bruges. Det eneste, pluginnet sender, er
  dets navn og version (f.eks. `NowCaption-OBS/0.1.0`), som enhver download gør.
- **Underteksterne går kun derhen, hvor du sender dem:** din scene, en tekstkilde, du vælger, en `.srt`-fil ved siden
  af dine egne optagelser og, hvis du slår det til, stream-underteksterne, der følger med din stream til den platform,
  du streamer til.
- Når et sprog først er downloadet, virker det helt uden internet.

## Sådan bruger du det

1. Højreklik i OBS på din mikrofon (eller en anden lydkilde) i Lydmixer, vælg **Filtre**, tryk på **+**, og vælg
   **NowCaption**.
2. Vælg **Talt sprog**, og tryk på **Download** første gang, du bruger det.
3. Føj en **NowCaption-undertekster**-kilde til din scene, vælg den samme lydkilde under **Undertekster fra**, og giv
   den dit eget udseende. (Kilden kan også slå NowCaption til for en lydkilde for dig.)

Valgfrit i filterets indstillinger: en tekstkilde, som underteksterne skrives ind i, undertekster sendt med i
streamen og undertekstfiler ved siden af dine optagelser (slået til som standard).

## Installation

Download pakken til dit system fra siden Releases, og installer den som ethvert andet OBS-plugin:

- **Windows:** pak ud i `C:\ProgramData\obs-studio\plugins\`. Til en portabel OBS (`obs64.exe --portable`)
  kopierer du `nowcaption-obs\bin\64bit\*` til dens mappe `obs-plugins\64bit\` og `nowcaption-obs\data\*` til
  `data\obs-plugins\nowcaption-obs\`.
- **macOS:** åbn `.pkg`-filen (den installerer kun for din bruger, i
  `~/Library/Application Support/obs-studio/plugins`). Hvis macOS ikke vil åbne den, fordi udvikleren ikke kan
  kontrolleres, så åbn **Systemindstillinger → Anonymitet og sikkerhed**, og tryk på **Åbn alligevel**. Første gang
  OBS starter, spørger macOS måske også om OBS' eget virtuelle kamera: det hører til OBS, ikke til NowCaption.
- **Linux** (64-bit pc'er med glibc 2.38 eller nyere):
  - **Ubuntu 24.04 eller nyere, Linux Mint 22, Pop!_OS 24.04 og Zorin OS 18:** installer `.deb`-pakken
    (`sudo apt install ./nowcaption-obs-*-x86_64-linux-gnu.deb`). På Ubuntu 24.04 og systemer baseret på det er
    systemets egen OBS for gammel (30.0): installer først OBS fra OBS' egen PPA
    (`sudo add-apt-repository ppa:obsproject/obs-studio` og `sudo apt install obs-studio`).
  - **Enhver anden distribution med sin egen OBS** (Fedora, Arch Linux, CachyOS, EndeavourOS, Manjaro, openSUSE,
    NixOS og andre): udpak `nowcaption-obs-*-user-folder.tar.xz` til `~/.config/obs-studio/plugins/`
    (`mkdir -p ~/.config/obs-studio/plugins && tar -xJf nowcaption-obs-*-user-folder.tar.xz -C ~/.config/obs-studio/plugins/`).
  - **OBS fra Flathub** (Bazzite, SteamOS eller enhver distribution): udpak i stedet den samme pakke i Flatpakkens
    egen mappe, `~/.var/app/com.obsproject.Studio/config/obs-studio/plugins/`.
  - **Understøttes ikke:** Ubuntu 22.04 og Debian 12 (systemet er for gammelt). Debian 13's egen OBS (30.2) er også
    for gammel: brug OBS fra Flathub på Debian 13.
  - Listen over testede distributioner står i den [engelske README](../../README.md#tested-distributions).

Talegenkendelsen (sherpa-onnx og ONNX Runtime) er bygget ind i pluginnet, så det virker sammen med andre plugins, der
har deres egen ONNX Runtime med (testet sammen med et andet undertekst-plugin, der gør det:
[TEST-RESULTS.md](../TEST-RESULTS.md)).

Pluginnet downloader intet, før du trykker på Download (eller Søg efter nye sprog). Engelsk kommer fra
NowCaption-repositoriet på Hugging Face (`huggingface.co/Techlm77/nowcaption-models`), de andre sprog fra
NowCaption-udgivelserne på GitHub. Hvor tilliden kommer fra: SHA-256-værdierne for engelsk er bygget ind i pluginnet;
de andre sprogs SHA-256-værdier står i listen over sprog, som følger med pluginnet og opdateres over HTTPS fra
NowCaption-udgivelserne på GitHub, når du trykker på Søg efter nye sprog. Hver fil kontrolleres mod sin SHA-256, før
den bruges, og en fil, der ikke stemmer, bliver ikke installeret. (Hvis en firewall på Windows forhindrer Windows i at
kontrollere, om et websteds certifikat er blevet tilbagekaldt, fortsætter downloaden alligevel, som i en webbrowser:
et certifikat, der vides at være tilbagekaldt, afvises stadig.)

NowCaption™ er et varemærke tilhørende Techlm77.
