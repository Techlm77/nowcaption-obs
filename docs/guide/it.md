[English](../../README.md)

<p align="center"><img src="../nowcaption-icon.svg" width="96" alt=""></p>

# NowCaption per OBS

Sottotitoli in tempo reale per le tue dirette e i tuoi video, creati sul tuo computer dai modelli vocali propri di
NowCaption. Aggiungi NowCaption a un microfono, all'audio del desktop, a un gioco o a qualsiasi altra fonte audio in
OBS Studio, e ciò che viene detto appare come sottotitoli nella tua diretta: su Twitch, YouTube, Kick, Facebook,
Instagram e su ogni altra piattaforma su cui fai dirette o carichi video. I sottotitoli, e i file di sottotitoli che
salva accanto alle tue registrazioni, sono liberi da usare sui tuoi canali.

NowCaption per OBS funziona su Windows, macOS e Linux, con OBS Studio 31 o versioni successive.

## Cosa fa

- **Sottotitoli da qualsiasi fonte audio.** Il filtro NowCaption ascolta una fonte audio: il tuo microfono, la
  chiamata di un ospite, l'audio del desktop, un gioco, un video in una fonte multimediale. Il suono non lascia mai il
  tuo computer.
- **Sottotitoli sullo schermo, nel tuo stile.** Aggiungi una fonte *Sottotitoli NowCaption* a una scena e
  personalizzala: qualsiasi carattere installato, dimensione e spessore, colori del testo (bianco, giallo, lime,
  ciano e altri, o uno tuo), un contorno, un'ombra morbida, un riquadro di sfondo (colore, opacità, margini interni,
  angoli arrotondati, oppure nessuno, oppure adattato al testo), allineamento, larghezza, righe, interlinea,
  MAIUSCOLO, parole che compaiono in dissolvenza mentre vengono pronunciate, righe che scorrono verso l'alto e per
  quanto tempo i sottotitoli restano dopo che il parlato si ferma. Ogni fonte di sottotitoli ha il suo aspetto, così
  ogni scena può avere il proprio. Quando non sei in diretta e non stai registrando mostra un esempio, così puoi
  personalizzarla dal vivo.
- **Oppure in una fonte Testo.** Hai già una fonte Testo (GDI+) o Testo (FreeType 2) con lo stile che ti piace? Il
  filtro può scrivere i sottotitoli lì dentro (dalle un carattere che abbia le lettere della lingua: per il cinese lì
  serve un carattere cinese, mentre la fonte Sottotitoli NowCaption ne trova uno da sola). Per il persiano e le altre
  lingue scritte da destra a sinistra, usa la fonte Sottotitoli NowCaption: le fonti Testo di OBS ricevono il testo
  preparato per loro, ma è questa fonte a disegnarlo meglio.
- **Sottotitoli dentro la diretta.** Può anche inviare i sottotitoli nel flusso stesso della diretta, per le
  piattaforme che permettono agli spettatori di attivare i sottotitoli nel loro player (CC).
- **File di sottotitoli.** Ogni registrazione riceve accanto un file di sottotitoli `.srt`, pronto da caricare insieme
  al video.
- **Correzioni delle parole e filtro per le parolacce.** Correggi nomi e parole che il modello vocale sente male, ad
  esempio obstudio → OBS Studio, o stabilisci come si scrive una parola, come OBS; e, se vuoi, maschera, nascondi o
  rimuovi le parolacce.
- **30 lingue.** Inglese, e arabo (العربية), bulgaro (Български), cinese (普通话), croato (Hrvatski), ceco (Čeština),
  danese (Dansk), olandese (Nederlands), finlandese (Suomi), francese (Français), tedesco (Deutsch), greco (Ελληνικά),
  ebraico (עברית), hindi (हिन्दी), ungherese (Magyar), indonesiano (Bahasa Indonesia), italiano (Italiano), giapponese
  (日本語), lituano (Lietuvių), persiano (فارسی), polacco (Polski), portoghese (Português), rumeno (Română), russo
  (Русский), slovacco (Slovenčina), spagnolo (Español), svedese (Svenska), turco (Türkçe), ucraino (Українська) e
  vietnamita (Tiếng Việt). Ogni lingua viene scaricata una sola volta, quando la scegli (circa 120 MB; il cinese 166
  MB), e resta sul tuo computer.
- **Leggero per il tuo computer.** Il modello vocale gira su un solo thread della CPU, accanto al tuo gioco e al tuo
  encoder; per i sottotitoli non viene usata la scheda grafica.

In arrivo: la **traduzione** dei sottotitoli in tempo reale. Quando tutte le lingue saranno completate, NowCaption
tradurrà i sottotitoli in un'altra lingua mentre compaiono, in tempo reale.

## Privacy

- **Il tuo audio resta sul tuo computer.** Il parlato viene riconosciuto sul tuo computer, offline. L'audio non viene
  mai caricato online, registrato dal plugin o inviato da nessuna parte.
- **Viene sottotitolato solo ciò che il tuo pubblico può sentire:** niente mentre la fonte è silenziata o ha il volume
  a zero, mentre il tasto push-to-talk non è premuto o mentre la fonte è disattivata o non fa parte della tua diretta
  o registrazione.
- **Nessun account, nessun tracciamento.** Nessun accesso, nessuna analisi statistica, nessuna telemetria, nessun
  rapporto sugli arresti anomali, nessun controllo degli aggiornamenti.
- **Online solo quando fai clic.** Il plugin va online solo quando premi **Scarica** (l'inglese o un'altra lingua) o
  **Cerca nuove lingue**. Le lingue arrivano dalle release di NowCaption stesso su GitHub e Hugging Face, tramite
  HTTPS, e ogni file viene verificato con il suo SHA-256 prima di essere usato. L'unica cosa che invia è il proprio
  nome e la versione (ad esempio `NowCaption-OBS/0.1.0`), come fa qualsiasi download.
- **I sottotitoli vanno solo dove li mandi tu:** nella tua scena, in una fonte Testo che scegli tu, in un file `.srt`
  accanto alle tue registrazioni e, se lo attivi, nei sottotitoli della diretta, che viaggiano insieme alla diretta
  fino alla piattaforma su cui la fai.
- Una volta scaricata una lingua, funziona senza alcuna connessione a Internet.

## Come si usa

1. In OBS, fai clic destro sul tuo microfono (o su qualsiasi fonte audio) nel Mixer audio, scegli **Filtri**, premi
   **+** e seleziona **NowCaption**.
2. Scegli la **Lingua parlata** e premi **Scarica** la prima volta che la usi.
3. Aggiungi una fonte **Sottotitoli NowCaption** alla tua scena, scegli la stessa fonte audio in **Sottotitoli da** e
   personalizzala. (La fonte può anche attivare NowCaption per una fonte audio al posto tuo.)

Facoltativo, nelle impostazioni del filtro: una fonte Testo in cui scrivere i sottotitoli, i sottotitoli inviati nella
diretta e i file di sottotitoli accanto alle tue registrazioni (attivi per impostazione predefinita).

## Installazione

Scarica il pacchetto per il tuo sistema dalla pagina Releases e installalo come qualsiasi plugin di OBS:

- **Windows:** estrai lo zip in `C:\ProgramData\obs-studio\plugins\`. Per un OBS portatile
  (`obs64.exe --portable`), copia `nowcaption-obs\bin\64bit\*` nella sua cartella `obs-plugins\64bit\` e
  `nowcaption-obs\data\*` in `data\obs-plugins\nowcaption-obs\`.
- **macOS:** apri il `.pkg` (si installa solo per il tuo utente, in
  `~/Library/Application Support/obs-studio/plugins`). Se macOS non lo apre perché non può verificare lo
  sviluppatore, apri **Impostazioni di Sistema → Privacy e sicurezza** e premi **Apri comunque**. Al primo avvio di
  OBS, macOS potrebbe anche chiedere della videocamera virtuale di OBS: è di OBS, non di NowCaption.
- **Linux** (PC a 64 bit con glibc 2.38 o successiva):
  - **Ubuntu 24.04 o successivo, Linux Mint 22, Pop!_OS 24.04 e Zorin OS 18:** installa il `.deb`
    (`sudo apt install ./nowcaption-obs-*-x86_64-linux-gnu.deb`). Su Ubuntu 24.04 e sui sistemi basati su di esso,
    l'OBS del sistema è troppo vecchio (30.0): installa prima OBS dal PPA ufficiale di OBS
    (`sudo add-apt-repository ppa:obsproject/obs-studio` e `sudo apt install obs-studio`).
  - **Qualsiasi altra distribuzione con il proprio OBS** (Fedora, Arch Linux, CachyOS, EndeavourOS, Manjaro,
    openSUSE, NixOS e altre): estrai `nowcaption-obs-*-user-folder.tar.xz` in `~/.config/obs-studio/plugins/`
    (`mkdir -p ~/.config/obs-studio/plugins && tar -xJf nowcaption-obs-*-user-folder.tar.xz -C ~/.config/obs-studio/plugins/`).
  - **OBS da Flathub** (Bazzite, SteamOS o qualsiasi distribuzione): estrai invece lo stesso pacchetto nella
    cartella del Flatpak, `~/.var/app/com.obsproject.Studio/config/obs-studio/plugins/`.
  - **Non supportati:** Ubuntu 22.04 e Debian 12 (il sistema è troppo vecchio). Anche l'OBS di Debian 13 (30.2) è
    troppo vecchio: su Debian 13 usa OBS da Flathub.
  - Le distribuzioni testate sono elencate nel [README in inglese](../../README.md#tested-distributions).

Il motore vocale (sherpa-onnx e ONNX Runtime) è integrato nel plugin, quindi funziona accanto ad altri plugin che
portano con sé il proprio ONNX Runtime (provato accanto a un altro plugin per sottotitoli che lo fa:
[docs/TEST-RESULTS.md](../TEST-RESULTS.md)).

Il plugin non scarica nulla finché non premi Scarica (o Cerca nuove lingue). L'inglese arriva dal repository Hugging
Face di NowCaption (`huggingface.co/Techlm77/nowcaption-models`), le altre lingue dalle release GitHub di NowCaption.
Da dove viene la fiducia: gli SHA-256 dell'inglese sono integrati nel plugin; quelli delle altre lingue sono
nell'elenco delle lingue, che è incluso nel plugin e viene aggiornato tramite HTTPS dalle release GitHub di NowCaption
quando premi Cerca nuove lingue. Ogni file viene verificato con il suo SHA-256 prima di essere usato, e un file che
non corrisponde non viene installato. (Su Windows, se un firewall impedisce a Windows di controllare se il
certificato di un sito web è stato revocato, il download procede comunque, come in un browser: un certificato che
risulta revocato viene comunque rifiutato.)

---

NowCaption™ è un marchio di Techlm77.
