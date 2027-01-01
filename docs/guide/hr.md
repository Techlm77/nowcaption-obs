[English](../../README.md)

<p align="center"><img src="../nowcaption-icon.svg" width="96" alt=""></p>

# NowCaption za OBS

Titlovi uživo za vaše streamove i videozapise, izrađeni na vašem računalu s pomoću vlastitih NowCaption modela za
prepoznavanje govora. Dodajte NowCaption mikrofonu, zvuku s računala, igri ili bilo kojem drugom izvoru zvuka u
OBS Studiju i ono što se izgovori pojavit će se kao titlovi u vašem streamu: na Twitchu, YouTubeu, Kicku, Facebooku,
Instagramu i na svakoj drugoj platformi na kojoj streamate ili na koju prenosite videozapise. Titlove i datoteke
titlova koje se spremaju uz vaše snimke slobodno možete koristiti na vlastitim kanalima.

NowCaption za OBS radi na Windowsima, macOS-u i Linuxu, uz OBS Studio 31 ili noviji.

## Što radi

- **Titlovi iz bilo kojeg izvora zvuka.** Filter NowCaption sluša jedan izvor zvuka: vaš mikrofon, poziv gosta, zvuk
  s računala, igru, videozapis u izvoru Medij. Zvuk nikada ne napušta vaše računalo.
- **Titlovi na zaslonu, u vašem stilu.** Dodajte izvor *NowCaption titlovi* u scenu i uredite mu izgled: bilo koji
  instalirani font, veličina i debljina, boje teksta (bijela, žuta, limeta, cijan i druge, ili vlastita), kontura,
  meka sjena, pozadinski okvir (boja, prozirnost, razmak, zaobljeni kutovi, ili bez okvira, ili prilagođen tekstu),
  poravnanje, širina, retci, prored, VELIKA SLOVA, riječi koje se postupno pojavljuju dok se izgovaraju, retci koji
  klize prema gore i koliko dugo titlovi ostaju nakon što govor prestane. Svaki izvor titlova ima vlastiti izgled, pa
  svaka scena može imati svoj. Dok ne streamate i ne snimate, izvor prikazuje primjer kako biste mogli uređivati izgled
  uživo.
- **Ili u izvor teksta.** Već imate izvor Tekst (GDI+) ili Tekst (FreeType 2) uređen baš kako vam se sviđa? Filter
  umjesto toga može upisivati titlove u njega (dajte mu font koji ima slova tog jezika: za kineski je tamo potreban
  kineski font, dok izvor NowCaption titlovi sam pronalazi odgovarajući). Za perzijski i druge jezike koji se pišu
  zdesna nalijevo koristite izvor NowCaption titlovi: OBS-ovi izvori teksta dobivaju tekst pripremljen za njih, ali
  ovaj ga izvor najbolje iscrtava.
- **Titlovi u samom streamu.** Filter može slati titlove i u samom streamu, za platforme na kojima
  gledatelji mogu uključiti titlove u svom reproduktoru (CC).
- **Datoteke titlova.** Svaka snimka dobiva uz sebe datoteku titlova `.srt`, spremnu za prijenos zajedno s
  videozapisom.
- **Ispravci riječi i filtar psovki.** Ispravite imena i riječi koje govorni model pogrešno čuje, na
  primjer obstudio → OBS Studio, ili odredite kako se riječ piše, kao OBS; a po želji psovke prikrijte,
  sakrijte ili uklonite.
- **30 jezika.** Engleski te arapski (العربية), bugarski (Български), kineski (普通话), hrvatski, češki (Čeština), danski
  (Dansk), nizozemski (Nederlands), finski (Suomi), francuski (Français), njemački (Deutsch), grčki (Ελληνικά),
  hebrejski (עברית), hindski (हिन्दी), mađarski (Magyar), indonezijski (Bahasa Indonesia), talijanski (Italiano),
  japanski (日本語), litavski (Lietuvių), perzijski (فارسی), poljski (Polski), portugalski (Português), rumunjski
  (Română), ruski (Русский), slovački (Slovenčina), španjolski (Español), švedski (Svenska), turski (Türkçe), ukrajinski
  (Українська) i vijetnamski (Tiếng Việt). Svaki se jezik preuzima jednom, kad ga odaberete (oko 120 MB; kineski 166
  MB), i ostaje na vašem računalu.
- **Lagan za vaše računalo.** Model za prepoznavanje govora radi na jednoj CPU niti, uz vašu igru i vaš enkoder; za
  titlove se ne koristi grafička kartica.

Uskoro: **prijevod** titlova uživo. Kad svi jezici budu gotovi, NowCaption će prevoditi titlove na drugi jezik u
stvarnom vremenu, dok se pojavljuju.

## Privatnost

- **Vaš zvuk ostaje na vašem računalu.** Govor se prepoznaje na vašem vlastitom računalu, izvanmrežno. Zvuk se nikada
  ne prenosi na internet, dodatak ga ne snima i nikamo se ne šalje.
- **Titluje se samo ono što vaša publika može čuti:** ništa dok je zvuk izvora isključen ili stišan na nulu, dok tipka
  push-to-talk nije pritisnuta ili dok je sam izvor isključen ili nije dio vašeg streama ili snimke.
- **Bez računa, bez praćenja.** Bez prijave, bez analitike, bez telemetrije, bez izvješća o rušenju, bez provjera
  ažuriranja.
- **Na mreži samo kad kliknete.** Dodatak se povezuje s internetom samo kad pritisnete **Preuzmi** (engleski ili neki
  drugi jezik) ili **Provjeri ima li novih jezika**. Jezici dolaze iz vlastitih izdanja NowCaption na GitHubu i
  Hugging Faceu, preko HTTPS-a, a svaka se datoteka prije upotrebe provjerava prema svojem SHA-256 sažetku. Jedino što
  dodatak šalje jest njegovo ime i verzija (npr. `NowCaption-OBS/0.1.0`), kao i svako preuzimanje.
- **Titlovi idu samo onamo kamo ih pošaljete:** u vašu scenu, u izvor teksta koji odaberete, u datoteku `.srt` uz
  vaše vlastite snimke i, ako to uključite, u titlove streama koji putuju s vašim streamom do platforme na kojoj
  streamate.
- Nakon što se jezik preuzme, radi potpuno bez interneta.

## Kako ga koristiti

1. U OBS-u u Audio Mikseru desnom tipkom miša kliknite svoj mikrofon (ili bilo koji izvor zvuka), odaberite
   **Filteri**, pritisnite **+** i odaberite **NowCaption**.
2. Odaberite **Jezik govora** i pri prvom korištenju pritisnite **Preuzmi**.
3. Dodajte izvor **NowCaption titlovi** u svoju scenu, pod **Titlovi iz** odaberite isti izvor zvuka i uredite mu
   izgled. (Izvor može i sam uključiti NowCaption za izvor zvuka umjesto vas.)

Po želji, u postavkama filtra: izvor teksta u koji se upisuju titlovi, titlovi poslani u streamu i datoteke titlova uz
vaše snimke (uključeno prema zadanim postavkama).

## Instalacija

Preuzmite paket za svoj sustav sa stranice Releases i instalirajte ga kao bilo koji drugi dodatak za OBS:

- **Windows:** raspakirajte u `C:\ProgramData\obs-studio\plugins\`. Za prijenosni OBS (`obs64.exe --portable`)
  kopirajte `nowcaption-obs\bin\64bit\*` u njegovu mapu `obs-plugins\64bit\`, a `nowcaption-obs\data\*` u
  `data\obs-plugins\nowcaption-obs\`.
- **macOS:** otvorite `.pkg` (instalira se samo za vašeg korisnika, u
  `~/Library/Application Support/obs-studio/plugins`). Ako ga macOS ne želi otvoriti jer ne može provjeriti
  razvojnog programera, otvorite **Postavke sustava → Privatnost i sigurnost** i pritisnite **Ipak otvori**. Pri
  prvom pokretanju OBS-a macOS može pitati i za OBS-ovu virtualnu kameru: ona pripada OBS-u, a ne dodatku NowCaption.
- **Linux** (64-bitna računala, glibc 2.38 ili noviji):
  - **Ubuntu 24.04 ili noviji, Linux Mint 22, Pop!_OS 24.04 i Zorin OS 18:** instalirajte `.deb`
    (`sudo apt install ./nowcaption-obs-*-x86_64-linux-gnu.deb`). Na Ubuntuu 24.04 i sustavima temeljenima na njemu
    vlastiti OBS sustava je prestar (30.0): najprije instalirajte OBS iz OBS-ova vlastitog PPA-a
    (`sudo add-apt-repository ppa:obsproject/obs-studio` i `sudo apt install obs-studio`).
  - **Bilo koja druga distribucija s vlastitim OBS-om** (Fedora, Arch Linux, CachyOS, EndeavourOS, Manjaro,
    openSUSE, NixOS i druge): raspakirajte `nowcaption-obs-*-user-folder.tar.xz` u `~/.config/obs-studio/plugins/`
    (`mkdir -p ~/.config/obs-studio/plugins && tar -xJf nowcaption-obs-*-user-folder.tar.xz -C ~/.config/obs-studio/plugins/`).
  - **OBS s Flathuba** (Bazzite, SteamOS ili bilo koja distribucija): umjesto toga raspakirajte isti paket u
    vlastitu mapu Flatpaka, `~/.var/app/com.obsproject.Studio/config/obs-studio/plugins/`.
  - **Nije podržano:** Ubuntu 22.04 i Debian 12 (sustav je prestar). Vlastiti OBS Debiana 13 (30.2) također je
    prestar: na Debianu 13 koristite OBS s Flathuba.
  - Testirane distribucije navedene su u [engleskom README-u](../../README.md#tested-distributions).

Mehanizam za prepoznavanje govora (sherpa-onnx i ONNX Runtime) ugrađen je u dodatak, pa radi uz druge dodatke koji
donose vlastiti ONNX Runtime (testirano uz drugi dodatak za titlove koji to čini:
[TEST-RESULTS.md](../TEST-RESULTS.md)).

Dodatak ne preuzima ništa dok ne pritisnete Preuzmi (ili Provjeri ima li novih jezika). Engleski dolazi iz
repozitorija NowCaption na Hugging Faceu (`huggingface.co/Techlm77/nowcaption-models`), ostali jezici iz izdanja
NowCaption na GitHubu. Odakle dolazi povjerenje: SHA-256 sažeci za engleski ugrađeni su u dodatak; SHA-256 sažeci
ostalih jezika nalaze se na popisu jezika, koji dolazi s dodatkom i ažurira se preko HTTPS-a iz izdanja NowCaption na
GitHubu kad pritisnete Provjeri ima li novih jezika. Svaka se datoteka prije upotrebe provjerava prema svojem SHA-256
sažetku, a datoteka koja se ne podudara ne instalira se. (Ako u sustavu Windows vatrozid spriječi Windows da provjeri
je li certifikat web-mjesta opozvan, preuzimanje se ipak nastavlja, kao u web-pregledniku: certifikat za koji se zna
da je opozvan i dalje se odbija.)

NowCaption™ je zaštitni znak u vlasništvu Techlm77.
