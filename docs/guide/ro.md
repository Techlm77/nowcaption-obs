[English](../../README.md)

<p align="center"><img src="../nowcaption-icon.svg" width="96" alt=""></p>

# NowCaption pentru OBS

Subtitrări live pentru streamurile și videoclipurile dumneavoastră, create pe propriul computer de modelele vocale
proprii ale NowCaption. Adăugați NowCaption la un microfon, la sunetul desktopului, la un joc sau la orice altă sursă
audio din OBS Studio, iar ce se spune apare ca subtitrări în streamul dumneavoastră: pe Twitch, YouTube, Kick,
Facebook, Instagram și pe orice altă platformă pe care faceți stream sau încărcați videoclipuri. Subtitrările,
precum și fișierele de subtitrări pe care le salvează lângă înregistrările dumneavoastră, pot fi folosite liber pe
propriile canale.

NowCaption pentru OBS funcționează pe Windows, macOS și Linux, cu OBS Studio 31 sau mai nou.

## Ce face

- **Subtitrări din orice sursă audio.** Filtrul NowCaption ascultă o sursă audio: microfonul, apelul unui invitat,
  sunetul desktopului, un joc, un videoclip dintr-o sursă Media. Sunetul nu părăsește niciodată computerul
  dumneavoastră.
- **Subtitrări pe ecran, în stilul dumneavoastră.** Adăugați o sursă *Subtitrări NowCaption* într-o scenă și
  stilizați-o: orice font instalat, dimensiune și grosime, culori de text (alb, galben, verde lime, cyan și altele,
  sau una aleasă de dumneavoastră), un contur, o umbră difuză, o casetă de fundal (culoare, opacitate, spațiere
  interioară, colțuri rotunjite, sau fără casetă, sau potrivită textului), aliniere, lățime, rânduri, spațiere între
  rânduri, MAJUSCULE, cuvinte care apar treptat pe măsură ce sunt rostite, rânduri care alunecă în sus și cât timp
  rămân subtitrările după ce vorbirea se oprește. Fiecare sursă de subtitrări are propriul aspect, deci fiecare scenă
  îl poate avea pe al ei. Cât timp nu faceți stream și nu înregistrați, sursa arată un exemplu, ca să o puteți
  stiliza în timp real.
- **Sau într-o sursă Text.** Aveți deja o sursă Text (GDI+) sau Text (FreeType 2) stilizată cum vă place? Filtrul
  poate scrie subtitrările în ea (dați-i un font care are literele limbii: chineza are nevoie acolo de un font
  chinezesc, în timp ce sursa Subtitrări NowCaption își găsește singură unul). Pentru persană și alte limbi
  scrise de la dreapta la stânga, folosiți sursa Subtitrări NowCaption: sursele Text din OBS primesc textul
  pregătit pentru ele, dar această sursă îl desenează cel mai bine.
- **Subtitrări în stream.** Poate trimite subtitrările și în streamul propriu-zis, pentru platformele care
  le permit spectatorilor să activeze subtitrările în player (CC).
- **Fișiere de subtitrări.** Fiecare înregistrare primește lângă ea un fișier de subtitrări `.srt`, gata de încărcat
  împreună cu videoclipul.
- **Corecturi de cuvinte și filtru de vulgarități.** Corectați nume și cuvinte pe care modelul de vorbire le aude
  greșit, de exemplu obstudio → OBS Studio, sau stabiliți cum se scrie un cuvânt, ca OBS; și, dacă doriți,
  vulgaritățile sunt mascate, ascunse sau eliminate.
- **30 de limbi.** Engleză, plus arabă (العربية), bulgară (Български), chineză (普通话), croată (Hrvatski), cehă (Čeština),
  daneză (Dansk), neerlandeză (Nederlands), finlandeză (Suomi), franceză (Français), germană (Deutsch), greacă
  (Ελληνικά), ebraică (עברית), hindi (हिन्दी), maghiară (Magyar), indoneziană (Bahasa Indonesia), italiană (Italiano),
  japoneză (日本語), lituaniană (Lietuvių), persană (فارسی), poloneză (Polski), portugheză (Português), română (Română),
  rusă (Русский), slovacă (Slovenčina), spaniolă (Español), suedeză (Svenska), turcă (Türkçe), ucraineană (Українська)
  și vietnameză (Tiếng Việt). Fiecare limbă se descarcă o singură dată, când o alegeți (circa 120 MB; chineza 166 MB),
  și rămâne pe computer.
- **Ușor pentru computer.** Modelul vocal rulează pe un singur fir de execuție al procesorului, alături de joc și de
  encoder; pentru subtitrări nu se folosește placa video.

Urmează: **traducerea** subtitrărilor în timp real. După ce toate limbile vor fi gata, NowCaption va traduce
subtitrările în altă limbă pe măsură ce apar, în timp real.

## Confidențialitate

- **Sunetul rămâne pe computerul dumneavoastră.** Vorbirea este recunoscută pe propriul computer, offline. Sunetul nu
  este niciodată încărcat pe internet, înregistrat de plugin sau trimis nicăieri.
- **Se subtitrează doar ce poate auzi publicul dumneavoastră:** nimic cât timp sursa este pe mut sau are volumul la
  zero, cât timp tasta push-to-talk nu este apăsată sau cât timp sursa este oprită ori nu face parte din streamul sau
  înregistrarea dumneavoastră.
- **Fără cont, fără urmărire.** Fără autentificare, fără statistici de utilizare, fără telemetrie, fără rapoarte de
  blocare, fără verificări de actualizări.
- **Online doar când apăsați.** Pluginul se conectează la internet doar când apăsați **Descărcați** (engleza sau altă
  limbă) sau **Căutați limbi noi**. Limbile vin din versiunile publicate chiar de NowCaption pe GitHub și Hugging
  Face, prin HTTPS, iar fiecare fișier este verificat după SHA-256 înainte de a fi folosit. Singurul lucru pe care îl
  trimite este numele și versiunea sa (de exemplu `NowCaption-OBS/0.1.0`), ca orice descărcare.
- **Subtitrările ajung doar unde le trimiteți:** în scena dumneavoastră, într-o sursă Text pe care o alegeți, într-un
  fișier `.srt` lângă propriile înregistrări și, dacă activați această opțiune, în subtitrările din stream, care
  călătoresc împreună cu streamul către platforma pe care faceți stream.
- După ce o limbă a fost descărcată, funcționează complet fără internet.

## Cum se folosește

1. În OBS, faceți clic dreapta pe microfon (sau pe orice sursă audio) în Mixer audio, alegeți **Filtre**, apăsați
   **+** și selectați **NowCaption**.
2. Alegeți **Limba vorbită** și apăsați **Descărcați** prima dată când o folosiți.
3. Adăugați o sursă **Subtitrări NowCaption** în scenă, alegeți aceeași sursă audio la **Subtitrări din** și
   stilizați-o. (Sursa poate și să activeze NowCaption pentru o sursă audio în locul dumneavoastră.)

Opțional, în setările filtrului: o sursă Text în care să fie scrise subtitrările, subtitrări trimise în stream și
fișiere de subtitrări lângă înregistrări (activate implicit).

## Instalare

Descărcați pachetul pentru sistemul dumneavoastră de pe pagina Releases și instalați-l ca pe orice plugin OBS:

- **Windows:** dezarhivați în `C:\ProgramData\obs-studio\plugins\`. Pentru un OBS portabil
  (`obs64.exe --portable`), copiați `nowcaption-obs\bin\64bit\*` în dosarul său `obs-plugins\64bit\` și
  `nowcaption-obs\data\*` în `data\obs-plugins\nowcaption-obs\`.
- **macOS:** deschideți fișierul `.pkg` (se instalează doar pentru utilizatorul dumneavoastră, în
  `~/Library/Application Support/obs-studio/plugins`). Dacă macOS nu îl deschide pentru că nu poate verifica
  dezvoltatorul, deschideți **Configurări sistem → Confidențialitate și securitate** și apăsați **Deschide oricum**.
  La prima pornire a OBS, macOS poate întreba și despre camera virtuală a OBS: aceasta ține de OBS, nu de NowCaption.
- **Linux** (PC-uri pe 64 de biți, glibc 2.38 sau mai nou):
  - **Ubuntu 24.04 sau mai nou, Linux Mint 22, Pop!_OS 24.04 și Zorin OS 18:** instalați pachetul `.deb`
    (`sudo apt install ./nowcaption-obs-*-x86_64-linux-gnu.deb`). Pe Ubuntu 24.04 și pe sistemele bazate pe acesta,
    OBS-ul propriu al sistemului este prea vechi (30.0): instalați mai întâi OBS din PPA-ul oficial OBS
    (`sudo add-apt-repository ppa:obsproject/obs-studio` și `sudo apt install obs-studio`).
  - **Orice altă distribuție cu propriul OBS** (Fedora, Arch Linux, CachyOS, EndeavourOS, Manjaro, openSUSE, NixOS
    și altele): extrageți `nowcaption-obs-*-user-folder.tar.xz` în `~/.config/obs-studio/plugins/`
    (`mkdir -p ~/.config/obs-studio/plugins && tar -xJf nowcaption-obs-*-user-folder.tar.xz -C ~/.config/obs-studio/plugins/`).
  - **OBS de pe Flathub** (Bazzite, SteamOS sau orice distribuție): extrageți același pachet în folderul propriu al
    Flatpak-ului, `~/.var/app/com.obsproject.Studio/config/obs-studio/plugins/`.
  - **Nu sunt acceptate:** Ubuntu 22.04 și Debian 12 (sistemul este prea vechi). OBS-ul propriu al Debian 13 (30.2)
    este și el prea vechi: pe Debian 13, folosiți OBS de pe Flathub.
  - Distribuțiile testate sunt enumerate în [README-ul în engleză](../../README.md#tested-distributions).

Motorul vocal (sherpa-onnx și ONNX Runtime) este integrat în plugin, așa că funcționează alături de alte pluginuri
care își aduc propriul ONNX Runtime (testat alături de un alt plugin de subtitrare care face asta:
[docs/TEST-RESULTS.md](../TEST-RESULTS.md)).

Pluginul nu descarcă nimic până nu apăsați Descărcați (sau Căutați limbi noi). Engleza vine din depozitul NowCaption
de pe Hugging Face (`huggingface.co/Techlm77/nowcaption-models`), celelalte limbi din versiunile publicate de
NowCaption pe GitHub. De unde vine încrederea: sumele SHA-256 pentru engleză sunt integrate în plugin; sumele SHA-256
pentru celelalte limbi se află în lista de limbi, care vine odată cu pluginul și este actualizată prin HTTPS din
versiunile publicate de NowCaption pe GitHub când apăsați Căutați limbi noi. Fiecare fișier este verificat după
SHA-256 înainte de a fi folosit, iar un fișier care nu se potrivește nu este instalat. (Pe Windows, dacă un firewall
împiedică Windows să verifice dacă certificatul unui site a fost revocat, descărcarea continuă totuși, ca într-un
browser web: un certificat despre care se știe că a fost revocat este refuzat în continuare.)

---

NowCaption™ este o marcă comercială a Techlm77.
