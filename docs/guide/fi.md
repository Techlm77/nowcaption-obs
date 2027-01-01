[English](../../README.md)

<p align="center"><img src="../nowcaption-icon.svg" width="96" alt=""></p>

# NowCaption OBS:lle

Livetekstitys striimeihisi ja videoihisi, tehtynä omalla tietokoneellasi NowCaptionin omilla puhemalleilla. Lisää
NowCaption mikrofoniin, tietokoneen ääniin, peliin tai mihin tahansa muuhun OBS Studion äänilähteeseen, niin puhe
näkyy tekstityksenä striimissäsi: Twitchissä, YouTubessa, Kickissä, Facebookissa, Instagramissa ja kaikilla muilla
alustoilla, joille striimaat tai lähetät videoita. Tekstitystä ja tallenteidesi viereen tallennettuja
tekstitystiedostoja saat käyttää vapaasti omilla kanavillasi.

NowCaption OBS:lle toimii Windowsissa, macOSissa ja Linuxissa, OBS Studion versiolla 31 tai uudemmalla.

## Mitä se tekee

- **Tekstitys mistä tahansa äänilähteestä.** NowCaption-suodatin kuuntelee yhtä äänilähdettä: mikrofoniasi, vieraan
  puhelua, tietokoneen ääniä, peliä, videota Media-lähteessä. Ääni ei koskaan poistu tietokoneeltasi.
- **Tekstitys ruudulla, omalla tyylilläsi.** Lisää näkymään *NowCaption-tekstitys*-lähde ja muotoile se: mikä tahansa
  asennettu kirjasin, koko ja paksuus, tekstin värit (valkoinen, keltainen, limetinvihreä, syaani ja muita, tai oma
  värisi), reunaviiva, pehmeä varjo, taustalaatikko (väri, läpinäkyvyys, reunus, pyöristetyt kulmat, tai ei laatikkoa,
  tai tekstin mukaan sovitettu), tasaus, leveys, rivit, riviväli, ISOT KIRJAIMET, sanat, jotka häivytetään esiin sitä
  mukaa kuin ne sanotaan, ylös liukuvat rivit sekä se, kuinka kauan tekstitys pysyy näkyvissä puheen loputtua.
  Jokaisella tekstityslähteellä on oma ulkoasunsa, joten jokaisella näkymällä voi olla omansa. Kun et striimaa etkä
  tallenna, lähde näyttää esimerkkitekstin, jotta voit muotoilla sen livenä.
- **Tai tekstilähteeseen.** Onko sinulla jo mieleiseksesi muotoiltu Teksti (GDI+)- tai Teksti (FreeType 2) -lähde?
  Suodatin voi kirjoittaa tekstityksen siihen (anna sille kirjasin, jossa on kielen kirjaimet: kiina tarvitsee siinä
  kiinalaisen kirjasimen, kun taas NowCaption-tekstitys-lähde löytää sellaisen itse). Persialle ja muille oikealta
  vasemmalle kirjoitettaville kielille käytä NowCaption-tekstitys-lähdettä: OBS:n tekstilähteet saavat tekstin
  niille valmisteltuna, mutta tämä lähde piirtää sen parhaiten.
- **Tekstitys striimin mukana.** Se voi myös lähettää tekstityksen itse striimissä alustoille, joilla
  katsojat voivat ottaa tekstityksen käyttöön soittimessaan (CC).
- **Tekstitystiedostot.** Jokainen tallenne saa viereensä `.srt`-tekstitystiedoston, joka on valmis lähetettäväksi
  palveluun videon mukana.
- **Sanakorjaukset ja kirosanasuodatin.** Korjaa nimet ja sanat, jotka puhemalli kuulee väärin, esimerkiksi
  obstudio → OBS Studio, tai määrää, miten sana kirjoitetaan, kuten OBS; ja halutessasi kirosanat peitetään,
  piilotetaan tai poistetaan.
- **30 kieltä.** Englanti sekä arabia (العربية), bulgaria (Български), kiina (普通话), kroatia (Hrvatski), tšekki
  (Čeština), tanska (Dansk), hollanti (Nederlands), suomi, ranska (Français), saksa (Deutsch), kreikka (Ελληνικά),
  heprea (עברית), hindi (हिन्दी), unkari (Magyar), indonesia (Bahasa Indonesia), italia (Italiano), japani (日本語),
  liettua (Lietuvių), persia (فارسی), puola (Polski), portugali (Português), romania (Română), venäjä (Русский),
  slovakki (Slovenčina), espanja (Español), ruotsi (Svenska), turkki (Türkçe), ukraina (Українська) ja vietnam (Tiếng
  Việt). Jokainen kieli ladataan kerran, kun valitset sen (noin 120 MB; kiina 166 MB), ja se säilyy tietokoneellasi.
- **Kevyt tietokoneellesi.** Puhemalli toimii yhdellä suoritinsäikeellä pelisi ja enkooderisi rinnalla;
  tekstitykseen ei käytetä näytönohjainta.

Tulossa: tekstityksen **käännös** livenä. Kun kaikki kielet ovat valmiita, NowCaption kääntää tekstityksen toiselle
kielelle reaaliajassa sitä mukaa kuin se ilmestyy.

## Tietosuoja

- **Äänesi pysyy tietokoneellasi.** Puhe tunnistetaan omalla tietokoneellasi, ilman verkkoyhteyttä. Ääntä ei koskaan
  lähetetä verkkoon eikä minnekään muualle, eikä lisäosa tallenna sitä.
- **Vain se, minkä yleisösi voi kuulla, tekstitetään:** ei mitään, kun lähde on mykistetty tai sen äänenvoimakkuus on
  nollassa, kun puhepainiketta (push-to-talk) ei paineta tai kun lähde on pois päältä tai ei ole mukana striimissäsi
  tai tallenteessasi.
- **Ei tiliä, ei seurantaa.** Ei kirjautumista, ei analytiikkaa, ei telemetriaa, ei kaatumisraportteja, ei
  päivitystarkistuksia.
- **Verkossa vain, kun napsautat.** Lisäosa muodostaa yhteyden verkkoon vain, kun painat **Lataa** (englanti tai muu
  kieli) tai **Etsi uusia kieliä**. Kielet tulevat NowCaptionin omista julkaisuista GitHubissa ja Hugging Facessa
  HTTPS-yhteydellä, ja jokainen tiedosto tarkistetaan sen SHA-256-tiivistettä vasten ennen käyttöä. Ainoa asia, jonka
  lisäosa lähettää, on sen nimi ja versio (esimerkiksi `NowCaption-OBS/0.1.0`), kuten missä tahansa latauksessa.
- **Tekstitys menee vain sinne, minne sen lähetät:** näkymääsi, valitsemaasi tekstilähteeseen, `.srt`-tiedostoon
  omien tallenteidesi viereen ja, jos otat sen käyttöön, striimin tekstitykseen, joka kulkee striimisi mukana alustalle,
  jolle striimaat.
- Kun kieli on kerran ladattu, se toimii täysin ilman internetiä.

## Näin käytät sitä

1. Napsauta OBS:n Äänimikserissä mikrofoniasi (tai mitä tahansa äänilähdettä) hiiren oikealla painikkeella, valitse
   **Suodattimet**, paina **+** ja valitse **NowCaption**.
2. Valitse **Puhuttu kieli** ja paina **Lataa**, kun käytät sitä ensimmäisen kerran.
3. Lisää näkymääsi **NowCaption-tekstitys**-lähde, valitse sama äänilähde kohdassa **Tekstitettävä ääni** ja muotoile
   se. (Lähde voi myös ottaa NowCaptionin käyttöön äänilähteelle puolestasi.)

Valinnaisesti suodattimen asetuksissa: tekstilähde, johon tekstitys kirjoitetaan, striimin mukana lähetettävä
tekstitys ja tekstitystiedostot tallenteidesi viereen (oletuksena käytössä).

## Asennus

Lataa järjestelmällesi sopiva paketti Releases-sivulta ja asenna se kuten mikä tahansa OBS-lisäosa:

- **Windows:** pura kansioon `C:\ProgramData\obs-studio\plugins\`. Siirrettävää OBS:ää (`obs64.exe --portable`)
  varten kopioi `nowcaption-obs\bin\64bit\*` sen kansioon `obs-plugins\64bit\` ja `nowcaption-obs\data\*` kansioon
  `data\obs-plugins\nowcaption-obs\`.
- **macOS:** avaa `.pkg` (se asentuu vain omalle käyttäjällesi, kansioon
  `~/Library/Application Support/obs-studio/plugins`). Jos macOS ei avaa sitä, koska se ei pysty tarkistamaan
  kehittäjää, avaa **Järjestelmäasetukset → Tietosuoja ja turvallisuus** ja paina **Avaa silti**. Kun OBS käynnistyy
  ensimmäisen kerran, macOS saattaa kysyä myös OBS:n omasta virtuaalikamerasta: se kuuluu OBS:lle, ei NowCaptionille.
- **Linux** (64-bittiset tietokoneet, glibc 2.38 tai uudempi):
  - **Ubuntu 24.04 tai uudempi, Linux Mint 22, Pop!_OS 24.04 ja Zorin OS 18:** asenna `.deb`
    (`sudo apt install ./nowcaption-obs-*-x86_64-linux-gnu.deb`). Ubuntu 24.04:ssä ja siihen perustuvissa
    järjestelmissä järjestelmän oma OBS on liian vanha (30.0): asenna ensin OBS OBS:n omasta PPA:sta
    (`sudo add-apt-repository ppa:obsproject/obs-studio` ja `sudo apt install obs-studio`).
  - **Mikä tahansa muu jakelu, jossa on oma OBS** (Fedora, Arch Linux, CachyOS, EndeavourOS, Manjaro, openSUSE,
    NixOS ja muut): pura `nowcaption-obs-*-user-folder.tar.xz` kansioon `~/.config/obs-studio/plugins/`
    (`mkdir -p ~/.config/obs-studio/plugins && tar -xJf nowcaption-obs-*-user-folder.tar.xz -C ~/.config/obs-studio/plugins/`).
  - **OBS Flathubista** (Bazzite, SteamOS tai mikä tahansa jakelu): pura sama paketti sen sijaan Flatpakin omaan
    kansioon, `~/.var/app/com.obsproject.Studio/config/obs-studio/plugins/`.
  - **Ei tuettu:** Ubuntu 22.04 ja Debian 12 (järjestelmä on liian vanha). Myös Debian 13:n oma OBS (30.2) on liian
    vanha: käytä Debian 13:ssa Flathubin OBS:ää.
  - Testatut jakelut on lueteltu [englanninkielisessä README:ssä](../../README.md#tested-distributions).

Puheentunnistus (sherpa-onnx ja ONNX Runtime) on rakennettu lisäosaan, joten se toimii sellaisten muiden lisäosien
rinnalla, jotka tuovat oman ONNX Runtimensa (testattu toisen samoin tekevän tekstityslisäosan rinnalla:
[TEST-RESULTS.md](../TEST-RESULTS.md)).

Lisäosa ei lataa mitään ennen kuin painat Lataa (tai Etsi uusia kieliä). Englanti tulee NowCaptionin Hugging Face
-tietovarastosta (`huggingface.co/Techlm77/nowcaption-models`), muut kielet NowCaptionin GitHub-julkaisuista. Mihin
luottamus perustuu: englannin SHA-256-tiivisteet on rakennettu lisäosaan; muiden kielten SHA-256-tiivisteet ovat
kieliluettelossa, joka tulee lisäosan mukana ja päivittyy HTTPS-yhteydellä NowCaptionin GitHub-julkaisuista, kun
painat Etsi uusia kieliä. Jokainen tiedosto tarkistetaan sen SHA-256-tiivistettä vasten ennen käyttöä, eikä
tiedostoa, joka ei täsmää, asenneta. (Jos palomuuri estää Windowsissa Windowsia tarkistamasta, onko verkkosivuston
varmenne peruttu, lataus jatkuu silti, kuten verkkoselaimessa: varmenne, jonka tiedetään olevan peruttu, hylätään
edelleen.)

NowCaption™ on Techlm77:n tavaramerkki.
