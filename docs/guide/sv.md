[English](../../README.md)

<p align="center"><img src="../nowcaption-icon.svg" width="96" alt=""></p>

# NowCaption för OBS

Livetextning för dina streams och videor, skapad på din egen dator av egna talmodeller från NowCaption. Lägg till
NowCaption på en mikrofon, ditt skrivbordsljud, ett spel eller vilken annan ljudkälla som helst i OBS Studio, så visas
det som sägs som textning i din stream: på Twitch, YouTube, Kick, Facebook, Instagram och alla andra plattformar som
du streamar eller laddar upp till. Textningen, och de undertextfiler som sparas bredvid dina inspelningar, är fria att
använda i dina egna kanaler.

NowCaption för OBS fungerar på Windows, macOS och Linux, med OBS Studio 31 eller senare.

## Vad den gör

- **Textning från vilken ljudkälla som helst.** NowCaption-filtret lyssnar på en ljudkälla: din mikrofon, ett samtal
  med en gäst, skrivbordsljudet, ett spel, en video i en mediakälla. Ljudet lämnar aldrig din dator.
- **Textning på skärmen, i din stil.** Lägg till en källa av typen *NowCaption-textning* i en scen och ge den din
  stil: valfritt installerat typsnitt, storlek och tjocklek, textfärger (vit, gul, limegrön, cyan med flera, eller en
  egen), en kontur, en mjuk skugga, en bakgrundsruta (färg, opacitet, utfyllnad, rundade hörn, eller ingen alls,
  eller anpassad efter texten), justering, bredd, rader, radavstånd, VERSALER, ord som tonas in när de sägs, rader
  som glider uppåt, och hur länge textningen ligger kvar efter att talet tystnat. Varje textningskälla har sitt eget
  utseende, så varje scen kan ha sitt. När du inte streamar eller spelar in visar den ett exempel, så att du kan
  ändra stilen live.
- **Eller i en textkälla.** Har du redan en Text (GDI+)- eller Text (FreeType 2)-källa med den stil du gillar? Filtret
  kan skriva textningen i den i stället (ge den ett typsnitt som har språkets tecken: kinesiska behöver ett kinesiskt
  typsnitt där, medan källan NowCaption-textning hittar ett själv). För persiska och andra språk som skrivs från höger
  till vänster, använd källan NowCaption-textning: OBS textkällor får texten förberedd för dem, men den här källan
  ritar den bäst.
- **Textning i själva streamen.** Den kan också skicka textningen i själva streamen, för plattformar där
  tittarna kan slå på textning i sin spelare (CC).
- **Undertextfiler.** Varje inspelning får en `.srt`-undertextfil bredvid sig, klar att ladda upp med videon.
- **Ordrättelser och svordomsfilter.** Rätta namn och ord som talmodellen hör fel, till exempel
  obstudio → OBS Studio, eller bestäm hur ett ord stavas, som OBS; och om du vill kan svordomar
  maskeras, döljas eller tas bort.
- **30 språk.** Engelska, samt arabiska (العربية), bulgariska (Български), kinesiska (普通话), kroatiska (Hrvatski),
  tjeckiska (Čeština), danska (Dansk), nederländska (Nederlands), finska (Suomi), franska (Français), tyska (Deutsch),
  grekiska (Ελληνικά), hebreiska (עברית), hindi (हिन्दी), ungerska (Magyar), indonesiska (Bahasa Indonesia), italienska
  (Italiano), japanska (日本語), litauiska (Lietuvių), persiska (فارسی), polska (Polski), portugisiska (Português),
  rumänska (Română), ryska (Русский), slovakiska (Slovenčina), spanska (Español), svenska (Svenska), turkiska (Türkçe),
  ukrainska (Українська) och vietnamesiska (Tiếng Việt). Varje språk laddas ned en gång, när du väljer det (cirka 120
  MB; kinesiska 166 MB), och sparas på din dator.
- **Lätt för datorn.** Talmodellen körs på en enda processortråd, bredvid ditt spel och din kodare; inget grafikkort
  används för textningen.

På gång: **översättning** av textningen i realtid. När alla språk är klara kommer NowCaption att översätta textningen
till ett annat språk i takt med att den visas, i realtid.

## Integritet

- **Ditt ljud stannar på din dator.** Talet känns igen på din egen dator, offline. Ljudet laddas aldrig upp, spelas
  aldrig in av pluginet och skickas aldrig någonstans.
- **Bara det som din publik kan höra textas:** ingenting medan källans ljud är avstängt eller neddraget till noll,
  medan push-to-talk-tangenten inte hålls ned, eller medan källan är avslagen eller inte är med i din stream eller
  inspelning.
- **Inget konto, ingen spårning.** Ingen inloggning, ingen analys, ingen telemetri, inga kraschrapporter, inga
  uppdateringskontroller.
- **Online bara när du klickar.** Pluginet går ut på nätet bara när du trycker på **Ladda ned** (engelska eller ett
  annat språk) eller **Sök efter nya språk**. Språken kommer från releaser som NowCaption själv publicerar på GitHub
  och Hugging Face, över HTTPS, och varje fil kontrolleras mot sin SHA-256 innan den används. Det enda pluginet
  skickar är sitt namn och sin version (till exempel `NowCaption-OBS/0.1.0`), som vid alla nedladdningar.
- **Textningen hamnar bara där du skickar den:** i din scen, i en textkälla som du väljer, i en `.srt`-fil bredvid
  dina egna inspelningar och, om du slår på det, i streamtextningen som följer med din stream till plattformen du
  streamar till.
- När ett språk väl är nedladdat fungerar det helt utan internet.

## Så här använder du den

1. Högerklicka i OBS på din mikrofon (eller valfri ljudkälla) i Ljudmixern, välj **Filter**, tryck på **+** och välj
   **NowCaption**.
2. Välj **Talat språk** och tryck på **Ladda ned** första gången du använder det.
3. Lägg till en källa av typen **NowCaption-textning** i din scen, välj samma ljudkälla under **Textning av** och ge
   den din stil. (Källan kan också slå på NowCaption för en ljudkälla åt dig.)

Valfritt, i filtrets inställningar: en textkälla att skriva textningen i, textning som skickas i streamen och
undertextfiler bredvid dina inspelningar (på som standard).

## Installation

Ladda ned paketet för ditt system från sidan Releases och installera det som vilket OBS-plugin som helst:

- **Windows:** packa upp i `C:\ProgramData\obs-studio\plugins\`. För en portabel OBS (`obs64.exe --portable`)
  kopierar du `nowcaption-obs\bin\64bit\*` till dess mapp `obs-plugins\64bit\` och `nowcaption-obs\data\*` till
  `data\obs-plugins\nowcaption-obs\`.
- **macOS:** öppna `.pkg`-filen (den installeras bara för din användare, i
  `~/Library/Application Support/obs-studio/plugins`). Om macOS inte vill öppna den för att utvecklaren inte kan
  kontrolleras öppnar du **Systeminställningar → Integritet och säkerhet** och trycker på **Öppna ändå**. Första
  gången OBS startar kan macOS också fråga om OBS egen virtuella kamera: den hör till OBS, inte till NowCaption.
- **Linux** (64-bitars datorer med glibc 2.38 eller nyare):
  - **Ubuntu 24.04 eller nyare, Linux Mint 22, Pop!_OS 24.04 och Zorin OS 18:** installera `.deb`-paketet
    (`sudo apt install ./nowcaption-obs-*-x86_64-linux-gnu.deb`). På Ubuntu 24.04 och system som bygger på det är
    systemets egen OBS för gammal (30.0): installera först OBS från OBS egen PPA
    (`sudo add-apt-repository ppa:obsproject/obs-studio` och `sudo apt install obs-studio`).
  - **Vilken annan distribution som helst med egen OBS** (Fedora, Arch Linux, CachyOS, EndeavourOS, Manjaro,
    openSUSE, NixOS med flera): packa upp `nowcaption-obs-*-user-folder.tar.xz` i `~/.config/obs-studio/plugins/`
    (`mkdir -p ~/.config/obs-studio/plugins && tar -xJf nowcaption-obs-*-user-folder.tar.xz -C ~/.config/obs-studio/plugins/`).
  - **OBS från Flathub** (Bazzite, SteamOS eller vilken distribution som helst): packa i stället upp samma paket i
    Flatpakens egen mapp, `~/.var/app/com.obsproject.Studio/config/obs-studio/plugins/`.
  - **Stöds inte:** Ubuntu 22.04 och Debian 12 (systemet är för gammalt). Debian 13:s egen OBS (30.2) är också för
    gammal: använd OBS från Flathub på Debian 13.
  - De testade distributionerna finns i [README på engelska](../../README.md#tested-distributions).

Taligenkänningsmotorn (sherpa-onnx och ONNX Runtime) är inbyggd i pluginet, så den fungerar bredvid andra plugin som
har med sig sin egen ONNX Runtime (testat bredvid ett annat textningsplugin som gör det:
[docs/TEST-RESULTS.md](../TEST-RESULTS.md)).

Pluginet laddar inte ned något förrän du trycker på Ladda ned (eller Sök efter nya språk). Engelska kommer från
NowCaption-förrådet på Hugging Face (`huggingface.co/Techlm77/nowcaption-models`), de andra språken från
NowCaption-releaserna på GitHub. Var förtroendet kommer ifrån: SHA-256-värdena för engelska är inbyggda i pluginet; de
andra språkens SHA-256-värden finns i språklistan, som följer med pluginet och uppdateras över HTTPS från
NowCaption-releaserna på GitHub när du trycker på Sök efter nya språk. Varje fil kontrolleras mot sin SHA-256 innan
den används, och en fil som inte stämmer installeras inte. (Om en brandvägg på Windows hindrar Windows från att
kontrollera om en webbplats certifikat har återkallats fortsätter nedladdningen ändå, som i en webbläsare: ett
certifikat som är känt som återkallat nekas fortfarande.)

---

NowCaption™ är ett varumärke som tillhör Techlm77.
