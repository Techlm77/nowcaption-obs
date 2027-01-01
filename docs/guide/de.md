[English](../../README.md)

<p align="center"><img src="../nowcaption-icon.svg" width="96" alt=""></p>

# NowCaption für OBS

Liveuntertitel für Ihre Streams und Videos, erstellt auf Ihrem eigenen Computer mit den eigenen Sprachmodellen von
NowCaption. Fügen Sie NowCaption einem Mikrofon, Ihrem Desktop-Audio, einem Spiel oder einer anderen Audioquelle in
OBS Studio hinzu, und das Gesprochene erscheint als Untertitel in Ihrem Stream: auf Twitch, YouTube, Kick, Facebook,
Instagram und jeder anderen Plattform, auf der Sie streamen oder auf die Sie hochladen. Die Untertitel und die
Untertiteldateien, die neben Ihren Aufnahmen gespeichert werden, dürfen Sie frei auf Ihren eigenen Kanälen verwenden.

NowCaption für OBS läuft unter Windows, macOS und Linux, mit OBS Studio 31 oder neuer.

## Was es kann

- **Untertitel aus jeder Audioquelle.** Der NowCaption-Filter hört einer Audioquelle zu: Ihrem Mikrofon, dem Anruf
  eines Gastes, dem Desktop-Audio, einem Spiel, einem Video in einer Medienquelle. Der Ton verlässt Ihren Computer nie.
- **Untertitel im Bild, in Ihrem Stil.** Fügen Sie einer Szene eine Quelle *NowCaption-Untertitel* hinzu und
  gestalten Sie sie: jede installierte Schriftart, Größe und Stärke, Textfarben (Weiß, Gelb, Limettengrün, Cyan und
  weitere oder eine eigene), eine Umrandung, ein weicher Schlagschatten, ein Hintergrundfeld (Farbe, Deckkraft,
  Innenabstand, abgerundete Ecken, oder keiner, oder an den Text angepasst), Ausrichtung, Breite, Zeilen,
  Zeilenabstand, GROSSBUCHSTABEN, Wörter, die beim Sprechen eingeblendet werden, Zeilen, die nach oben gleiten, und wie
  lange die Untertitel stehen bleiben, nachdem niemand mehr spricht. Jede Untertitelquelle hat ihr eigenes Aussehen,
  so kann jede Szene ihr eigenes haben. Solange Sie nicht streamen oder aufnehmen, zeigt sie ein Beispiel, damit Sie sie
  live gestalten können.
- **Oder in eine Textquelle.** Sie haben schon eine Quelle Text (GDI+) oder Text (FreeType 2), die genau so gestaltet
  ist, wie Sie es mögen? Der Filter kann die Untertitel stattdessen dort hineinschreiben (geben Sie ihr eine
  Schriftart, die die Buchstaben der Sprache enthält: Chinesisch braucht dort eine chinesische Schriftart, während die
  Quelle NowCaption-Untertitel selbst eine findet). Für Persisch und andere Sprachen, die von rechts nach links
  geschrieben werden, verwenden Sie die Quelle NowCaption-Untertitel: Die Textquellen von OBS bekommen den Text für
  sie aufbereitet, am besten zeichnet ihn aber diese Quelle.
- **Untertitel im Stream.** Er kann die Untertitel auch im Stream selbst mitsenden, für Plattformen, auf
  denen Zuschauer Untertitel in ihrem Player einschalten können (CC).
- **Untertiteldateien.** Jede Aufnahme bekommt eine `.srt`-Untertiteldatei daneben, bereit zum Hochladen mit dem Video.
- **Wortkorrekturen und Schimpfwortfilter.** Korrigieren Sie Namen und Wörter, die das Sprachmodell falsch
  versteht, z. B. obstudio → OBS Studio, oder legen Sie fest, wie ein Wort geschrieben wird, z. B. OBS; auf Wunsch
  werden Schimpfwörter maskiert, verborgen oder entfernt.
- **30 Sprachen.** Englisch sowie Arabisch (العربية), Bulgarisch (Български), Chinesisch (普通话), Kroatisch (Hrvatski),
  Tschechisch (Čeština), Dänisch (Dansk), Niederländisch (Nederlands), Finnisch (Suomi), Französisch (Français),
  Deutsch, Griechisch (Ελληνικά), Hebräisch (עברית), Hindi (हिन्दी), Ungarisch (Magyar), Indonesisch (Bahasa Indonesia),
  Italienisch (Italiano), Japanisch (日本語), Litauisch (Lietuvių), Persisch (فارسی), Polnisch (Polski), Portugiesisch
  (Português), Rumänisch (Română), Russisch (Русский), Slowakisch (Slovenčina), Spanisch (Español), Schwedisch
  (Svenska), Türkisch (Türkçe), Ukrainisch (Українська) und Vietnamesisch (Tiếng Việt). Jede Sprache wird einmal
  heruntergeladen, wenn Sie sie auswählen (etwa 120 MB; Chinesisch 166 MB), und bleibt auf Ihrem Computer.
- **Schont Ihren Computer.** Das Sprachmodell läuft auf einem einzigen CPU-Thread, neben Ihrem Spiel und Ihrem
  Encoder; für die Untertitel wird keine Grafikkarte verwendet.

Als Nächstes: Live-**Übersetzung** der Untertitel. Sobald alle Sprachen fertig sind, übersetzt NowCaption die
Untertitel in Echtzeit in eine andere Sprache, während sie erscheinen.

## Datenschutz

- **Ihr Ton bleibt auf Ihrem Computer.** Die Sprache wird auf Ihrem eigenen Computer erkannt, offline. Audio wird nie
  hochgeladen, vom Plugin aufgezeichnet oder irgendwohin gesendet.
- **Untertitelt wird nur, was Ihr Publikum hören kann:** nichts, solange die Quelle stummgeschaltet oder auf null
  heruntergeregelt ist, die Push-To-Talk-Taste nicht gedrückt ist oder die Quelle ausgeschaltet oder nicht Teil Ihres
  Streams oder Ihrer Aufnahme ist.
- **Kein Konto, kein Tracking.** Keine Anmeldung, keine Analysen, keine Telemetrie, keine Absturzberichte, keine
  Update-Prüfungen.
- **Nur online, wenn Sie klicken.** Das Plugin geht nur online, wenn Sie auf **… herunterladen** (Englisch oder eine
  andere Sprache) oder **Nach neuen Sprachen suchen** klicken. Die Sprachen kommen aus den eigenen Veröffentlichungen
  von NowCaption auf GitHub und Hugging Face, über HTTPS, und jede Datei wird vor der Verwendung mit ihrem SHA-256-Wert
  abgeglichen. Das Einzige, was es sendet, sind sein Name und seine Version (etwa `NowCaption-OBS/0.1.0`), wie bei
  jedem Download.
- **Untertitel gehen nur dorthin, wohin Sie sie schicken:** in Ihre Szene, in eine Textquelle Ihrer Wahl, in eine
  `.srt`-Datei neben Ihren eigenen Aufnahmen und, wenn Sie es einschalten, als Stream-Untertitel, die mit Ihrem Stream
  zu der Plattform gelangen, auf der Sie streamen.
- Ist eine Sprache einmal heruntergeladen, funktioniert sie ganz ohne Internet.

## So verwenden Sie es

1. Klicken Sie in OBS im Audiomixer mit der rechten Maustaste auf Ihr Mikrofon (oder eine andere Audioquelle), wählen
   Sie **Filter**, klicken Sie auf **+** und wählen Sie **NowCaption**.
2. Wählen Sie die **Gesprochene Sprache** und klicken Sie beim ersten Mal auf **… herunterladen**.
3. Fügen Sie Ihrer Szene eine Quelle **NowCaption-Untertitel** hinzu, wählen Sie unter **Untertitel von** dieselbe
   Audioquelle und gestalten Sie sie. (Die Quelle kann NowCaption auch selbst für eine Audioquelle einschalten.)

Optional in den Einstellungen des Filters: eine Textquelle, in die die Untertitel geschrieben werden, im Stream
mitgesendete Untertitel und Untertiteldateien neben Ihren Aufnahmen (standardmäßig eingeschaltet).

## Installation

Laden Sie das Paket für Ihr System von der Seite „Releases“ herunter und installieren Sie es wie jedes OBS-Plugin:

- **Windows:** In `C:\ProgramData\obs-studio\plugins\` entpacken. Bei einem portablen OBS
  (`obs64.exe --portable`) kopieren Sie `nowcaption-obs\bin\64bit\*` in dessen Ordner `obs-plugins\64bit\` und
  `nowcaption-obs\data\*` nach `data\obs-plugins\nowcaption-obs\`.
- **macOS:** Öffnen Sie die `.pkg`-Datei (sie installiert nur für Ihren Benutzer, nach
  `~/Library/Application Support/obs-studio/plugins`). Wenn macOS sie nicht öffnet, weil der Entwickler nicht
  überprüft werden kann, öffnen Sie **Systemeinstellungen → Datenschutz & Sicherheit** und klicken Sie auf
  **Dennoch öffnen**. Beim ersten Start von OBS fragt macOS eventuell auch nach der virtuellen Kamera von OBS: Diese
  gehört zu OBS, nicht zu NowCaption.
- **Linux** (64-Bit-PCs mit glibc 2.38 oder neuer):
  - **Ubuntu 24.04 oder neuer, Linux Mint 22, Pop!_OS 24.04 und Zorin OS 18:** Installieren Sie das `.deb`-Paket
    (`sudo apt install ./nowcaption-obs-*-x86_64-linux-gnu.deb`). Unter Ubuntu 24.04 und darauf basierenden
    Systemen ist das OBS des Systems zu alt (30.0): Installieren Sie zuerst OBS aus dem eigenen PPA von OBS
    (`sudo add-apt-repository ppa:obsproject/obs-studio` und `sudo apt install obs-studio`).
  - **Jede andere Distribution mit eigenem OBS** (Fedora, Arch Linux, CachyOS, EndeavourOS, Manjaro, openSUSE,
    NixOS und andere): Entpacken Sie `nowcaption-obs-*-user-folder.tar.xz` nach `~/.config/obs-studio/plugins/`
    (`mkdir -p ~/.config/obs-studio/plugins && tar -xJf nowcaption-obs-*-user-folder.tar.xz -C ~/.config/obs-studio/plugins/`).
  - **OBS von Flathub** (Bazzite, SteamOS oder jede Distribution): Entpacken Sie dasselbe Paket stattdessen in den
    eigenen Ordner des Flatpaks, `~/.var/app/com.obsproject.Studio/config/obs-studio/plugins/`.
  - **Nicht unterstützt:** Ubuntu 22.04 und Debian 12 (das System ist zu alt). Auch das eigene OBS von Debian 13
    (30.2) ist zu alt: Verwenden Sie unter Debian 13 OBS von Flathub.
  - Die getesteten Distributionen stehen in der [englischen README](../../README.md#tested-distributions).

Die Spracherkennung (sherpa-onnx und ONNX Runtime) ist in das Plugin eingebaut, deshalb funktioniert es neben anderen
Plugins, die ihre eigene ONNX Runtime mitbringen (getestet neben einem anderen Untertitel-Plugin, das das tut:
[TEST-RESULTS.md](../TEST-RESULTS.md)).

Das Plugin lädt nichts herunter, bis Sie auf … herunterladen (oder Nach neuen Sprachen suchen) klicken. Englisch kommt
aus dem Repository von NowCaption auf Hugging Face (`huggingface.co/Techlm77/nowcaption-models`), die anderen Sprachen
aus den Veröffentlichungen von NowCaption auf GitHub. Woher das Vertrauen kommt: Die SHA-256-Werte für Englisch sind in
das Plugin eingebaut; die SHA-256-Werte der anderen Sprachen stehen in der Sprachliste, die mit dem Plugin kommt und
über HTTPS aus den Veröffentlichungen von NowCaption auf GitHub aktualisiert wird, wenn Sie auf Nach neuen Sprachen
suchen klicken. Jede Datei wird vor der Verwendung mit ihrem SHA-256-Wert abgeglichen, und eine Datei, die nicht
übereinstimmt, wird nicht installiert. (Wenn unter Windows eine Firewall verhindert, dass Windows prüft, ob das
Zertifikat einer Website widerrufen wurde, wird der Download trotzdem fortgesetzt, wie in einem Webbrowser: Ein
Zertifikat, das bekanntermaßen widerrufen wurde, wird weiterhin abgelehnt.)

NowCaption™ ist eine Marke von Techlm77.
