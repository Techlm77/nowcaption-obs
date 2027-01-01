[English](../../README.md)

<p align="center"><img src="../nowcaption-icon.svg" width="96" alt=""></p>

# NowCaption voor OBS

Live ondertiteling voor uw streams en video's, gemaakt op uw eigen computer door de eigen spraakmodellen van
NowCaption. Voeg NowCaption toe aan een microfoon, uw desktop-audio, een game of een andere audiobron in OBS Studio, en
wat er gezegd wordt, verschijnt als ondertiteling in uw stream: op Twitch, YouTube, Kick, Facebook, Instagram en elk
ander platform waarop u streamt of waarnaar u uploadt. De ondertiteling, en de ondertitelbestanden die naast uw
opnames worden opgeslagen, mag u vrij gebruiken op uw eigen kanalen.

NowCaption voor OBS werkt op Windows, macOS en Linux, met OBS Studio 31 of nieuwer.

## Wat het doet

- **Ondertiteling van elke audiobron.** Het NowCaption-filter luistert naar één audiobron: uw microfoon, het gesprek
  met een gast, desktop-audio, een game, een video in een mediabron. Het geluid verlaat uw computer nooit.
- **Ondertiteling in beeld, in uw stijl.** Voeg een bron *NowCaption-ondertiteling* toe aan een scène en geef die een
  eigen stijl: elk geïnstalleerd lettertype, grootte en dikte, tekstkleuren (wit, geel, limoengroen, cyaan en meer, of uw
  eigen kleur), een omlijning, een zachte slagschaduw, een achtergrondvak (kleur, dekking, opvulling, afgeronde
  hoeken, of geen vak, of passend om de tekst), uitlijning, breedte, regels, regelafstand, HOOFDLETTERS, woorden die
  infaden terwijl ze worden uitgesproken, regels die omhoog glijden, en hoe lang de ondertiteling blijft staan als er
  niet meer wordt gesproken. Elke ondertitelingsbron heeft een eigen uiterlijk, zodat elke scène een eigen stijl kan
  hebben. Zolang u niet streamt of opneemt, toont de bron een voorbeeld, zodat u de stijl live kunt aanpassen.
- **Of in een tekstbron.** Hebt u al een bron Tekst (GDI+) of Tekst (FreeType 2) die precies zo is opgemaakt als u
  wilt? Het filter kan de ondertiteling dan daarin schrijven (geef die bron een lettertype met de letters van de taal:
  Chinees heeft daar een Chinees lettertype nodig, terwijl de bron NowCaption-ondertiteling er zelf een vindt).
  Gebruik voor Perzisch en andere talen die van rechts naar links worden geschreven de bron NowCaption-ondertiteling:
  de tekstbronnen van OBS krijgen de tekst voor hen voorbereid, maar deze bron tekent hem het best.
- **Ondertiteling in de stream.** Het kan de ondertiteling ook in de stream zelf meesturen, voor platforms
  waarop kijkers ondertiteling in hun speler kunnen inschakelen (CC).
- **Ondertitelbestanden.** Elke opname krijgt er een `.srt`-ondertitelbestand naast, klaar om met de video te uploaden.
- **Woordcorrecties en scheldwoordenfilter.** Verbeter namen en woorden die het spraakmodel verkeerd verstaat,
  bijvoorbeeld obstudio → OBS Studio, of leg vast hoe een woord geschreven wordt, zoals OBS; en laat scheldwoorden
  desgewenst maskeren, verbergen of weglaten.
- **30 talen.** Engels, en Arabisch (العربية), Bulgaars (Български), Chinees (普通话), Kroatisch (Hrvatski), Tsjechisch
  (Čeština), Deens (Dansk), Nederlands, Fins (Suomi), Frans (Français), Duits (Deutsch), Grieks (Ελληνικά), Hebreeuws
  (עברית), Hindi (हिन्दी), Hongaars (Magyar), Indonesisch (Bahasa Indonesia), Italiaans (Italiano), Japans (日本語),
  Litouws (Lietuvių), Perzisch (فارسی), Pools (Polski), Portugees (Português), Roemeens (Română), Russisch (Русский),
  Slowaaks (Slovenčina), Spaans (Español), Zweeds (Svenska), Turks (Türkçe), Oekraïens (Українська) en Vietnamees (Tiếng
  Việt). Elke taal wordt één keer gedownload, wanneer u die kiest (ongeveer 120 MB; Chinees 166 MB), en blijft op uw
  computer staan.
- **Licht voor uw computer.** Het spraakmodel draait op één CPU-thread, naast uw game en uw encoder; voor de
  ondertiteling wordt geen videokaart gebruikt.

Binnenkort: live **vertaling** van de ondertiteling. Zodra alle talen klaar zijn, vertaalt NowCaption de ondertiteling
in realtime naar een andere taal, terwijl die verschijnt.

## Privacy

- **Uw geluid blijft op uw computer.** Spraak wordt op uw eigen computer herkend, offline. Audio wordt nooit
  geüpload, door de plug-in opgenomen of ergens naartoe gestuurd.
- **Alleen wat uw publiek kan horen, wordt ondertiteld:** niets zolang de bron gedempt is of het volume op nul staat,
  zolang de push-to-talk-toets niet is ingedrukt, of zolang de bron uit staat of geen deel uitmaakt van uw stream of
  opname.
- **Geen account, geen tracking.** Geen aanmelding, geen analytics, geen telemetrie, geen crashrapporten, geen
  controles op updates.
- **Alleen online als u klikt.** De plug-in gaat alleen online wanneer u op **… downloaden** drukt (voor Engels of een
  andere taal) of op **Zoeken naar nieuwe talen**. Talen komen van de eigen releases van NowCaption op GitHub en
  Hugging Face, via HTTPS, en elk bestand wordt vóór gebruik gecontroleerd aan de hand van zijn SHA-256. Het enige wat
  de plug-in meestuurt, is zijn naam en versie (zoals `NowCaption-OBS/0.1.0`), zoals bij elke download.
- **Ondertiteling gaat alleen naar waar u die naartoe stuurt:** uw scène, een tekstbron die u kiest, een
  `.srt`-bestand naast uw eigen opnames en, als u dat inschakelt, de streamondertiteling die met uw stream meegaat naar
  het platform waarop u streamt.
- Is een taal eenmaal gedownload, dan werkt die helemaal zonder internet.

## Zo gebruikt u het

1. Klik in OBS in de Audiomixer met de rechtermuisknop op uw microfoon (of een andere audiobron), kies **Filters**,
   druk op **+** en kies **NowCaption**.
2. Kies de **Gesproken taal** en druk de eerste keer op **… downloaden**.
3. Voeg een bron **NowCaption-ondertiteling** toe aan uw scène, kies dezelfde audiobron bij **Ondertiteling van** en
   pas de stijl aan. (De bron kan NowCaption ook voor u inschakelen voor een audiobron.)

Optioneel, in de instellingen van het filter: een tekstbron om de ondertiteling in te schrijven, ondertiteling die in
de stream wordt meegestuurd, en ondertitelbestanden naast uw opnames (standaard aan).

## Installeren

Download het pakket voor uw systeem van de pagina Releases en installeer het zoals elke OBS-plug-in:

- **Windows:** pak het uit in `C:\ProgramData\obs-studio\plugins\`. Voor een draagbare OBS
  (`obs64.exe --portable`) kopieert u `nowcaption-obs\bin\64bit\*` naar de map `obs-plugins\64bit\` daarvan en
  `nowcaption-obs\data\*` naar `data\obs-plugins\nowcaption-obs\`.
- **macOS:** open de `.pkg` (die installeert alleen voor uw gebruiker, in
  `~/Library/Application Support/obs-studio/plugins`). Als macOS het pakket niet wil openen omdat de ontwikkelaar niet
  gecontroleerd kan worden, open dan **Systeeminstellingen → Privacy en beveiliging** en klik op **Open toch**. De
  eerste keer dat OBS start, kan macOS ook vragen naar de virtuele camera van OBS: die is van OBS, niet van NowCaption.
- **Linux** (64-bit pc's met glibc 2.38 of nieuwer):
  - **Ubuntu 24.04 of nieuwer, Linux Mint 22, Pop!_OS 24.04 en Zorin OS 18:** installeer het `.deb`-pakket
    (`sudo apt install ./nowcaption-obs-*-x86_64-linux-gnu.deb`). Op Ubuntu 24.04 en systemen die daarop gebaseerd
    zijn, is de eigen OBS van het systeem te oud (30.0): installeer eerst OBS uit de eigen PPA van OBS
    (`sudo add-apt-repository ppa:obsproject/obs-studio` en `sudo apt install obs-studio`).
  - **Elke andere distributie met een eigen OBS** (Fedora, Arch Linux, CachyOS, EndeavourOS, Manjaro, openSUSE,
    NixOS en andere): pak `nowcaption-obs-*-user-folder.tar.xz` uit in `~/.config/obs-studio/plugins/`
    (`mkdir -p ~/.config/obs-studio/plugins && tar -xJf nowcaption-obs-*-user-folder.tar.xz -C ~/.config/obs-studio/plugins/`).
  - **OBS van Flathub** (Bazzite, SteamOS of elke distributie): pak hetzelfde pakket in plaats daarvan uit in de
    eigen map van de Flatpak, `~/.var/app/com.obsproject.Studio/config/obs-studio/plugins/`.
  - **Niet ondersteund:** Ubuntu 22.04 en Debian 12 (het systeem is te oud). De eigen OBS van Debian 13 (30.2) is
    ook te oud: gebruik op Debian 13 OBS van Flathub.
  - De geteste distributies staan in de [Engelse README](../../README.md#tested-distributions).

De spraakherkenning (sherpa-onnx en ONNX Runtime) is in de plug-in ingebouwd, dus die werkt naast andere plug-ins die
hun eigen ONNX Runtime meebrengen (getest naast een andere ondertitelingsplug-in die dat doet:
[TEST-RESULTS.md](../TEST-RESULTS.md)).

De plug-in downloadt niets totdat u op … downloaden drukt (of op Zoeken naar nieuwe talen). Engels komt uit de
Hugging Face-repository van NowCaption (`huggingface.co/Techlm77/nowcaption-models`), de andere talen uit de
GitHub-releases van NowCaption. Waar het vertrouwen vandaan komt: de SHA-256-waarden van Engels zijn in de plug-in
ingebouwd; die van de andere talen staan in de lijst met talen, die met de plug-in wordt meegeleverd en via HTTPS wordt
bijgewerkt vanuit de GitHub-releases van NowCaption wanneer u op Zoeken naar nieuwe talen drukt. Elk bestand wordt
vóór gebruik gecontroleerd aan de hand van zijn SHA-256, en een bestand dat niet overeenkomt, wordt niet geïnstalleerd.
(Als op Windows een firewall verhindert dat Windows controleert of het certificaat van een website is ingetrokken, gaat
de download toch door, net als in een webbrowser: een certificaat waarvan bekend is dat het is ingetrokken, wordt nog
steeds geweigerd.)

NowCaption™ is een handelsmerk van Techlm77.
