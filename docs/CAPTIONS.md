# Captions and downloads in detail

More about what the [README](../README.md) describes in brief: styling, Text sources, captions inside the stream, muted
sources, word fixes, and how languages are downloaded.

## Styling the captions

Add a *NowCaption Captions* source to a scene and style it. Each caption source has its own look, so every scene can
have its own. While you are not streaming or recording it shows a sample, so you can style it live.

| Setting | What you can choose |
|---|---|
| Font | Any installed font, size and weight; UPPERCASE |
| Text colour | White, yellow, lime, cyan and more, or your own |
| Outline and shadow | An outline, a soft drop shadow |
| Background box | Colour, opacity, padding and rounded corners; fitted to the text; or none |
| Layout | Alignment, width, rows and line spacing |
| Motion | Words that fade in as they are spoken, rows that glide up |
| Timing | How long captions stay after speech stops |

Hindi is shown in NowCaption's own Devanagari font, which is part of the plugin, so it shows even on systems with no
Devanagari font (such as Debian and openSUSE). If the font you choose has Devanagari, that font is used.

## Using a Text source

If you already have a Text (GDI+) or Text (FreeType 2) source styled the way you like, the filter can write the
captions into it instead. Give it a font that has the language's letters.

Some languages need care there:

| Language | In a Text source |
|---|---|
| Chinese | Needs a Chinese font. The NowCaption Captions source finds one itself. |
| Arabic, Persian and others written right to left | Use the NowCaption Captions source, which draws them best. OBS's Text sources get the text prepared for them, but in a Text (GDI+) source a row with an English word in it can come out in the wrong order. |
| Hindi | Use the NowCaption Captions source. A Text (FreeType 2) source cannot join Hindi's letters or put its vowel signs in place (the filter's settings say so), and Hindi in a Text (GDI+) source has not been tried yet. |

## Captions inside the stream

The filter can also send the captions in the stream itself, for platforms that let viewers turn captions on in their
player (CC). Those captions cannot carry every letter:

- A letter they cannot carry is sent without some of its marks: Lithuanian š as s, Turkish ş as s.
- Vietnamese is sent without its marks (mỗi người as moi nguoi), the way it is often typed.

The captions shown in the video keep every letter.

## Muted sources

Nothing is captioned while the source is muted or turned down to zero, while push-to-talk is not pressed, or while the
source is off or not on air (not part of your stream or recording). That goes for the captions on screen, in the stream
and in the subtitle file.

| Nothing is captioned while | That is |
|---|---|
| The source is muted | In the Audio Mixer, with a hotkey, or while push-to-mute is held down |
| It is turned down to zero | The volume slider is all the way down. OBS puts out no sound at -80 dB or lower |
| Push-to-talk is not pressed | Only if you turned push-to-talk on. OBS's delay after you let go still counts as pressed |
| The source is off | It is hidden with the eye in its scene |
| It is not on air | It is only in scenes that are not shown, or only in Studio Mode's preview. A device you chose in OBS's **Settings → Audio** is always on air |
| The NowCaption filter is off | With the eye in the source's **Filters** |

Words you said just before you muted still appear. What you say after you unmute starts a new line.

**Vertical video:** a source that is on air only in a second canvas, such as the Aitum Vertical plugin's, is captioned
too.

Some outputs show a source without OBS counting it as on air, and a source that is shown nowhere else is not captioned.
These are OBS's Virtual Camera when it is set to a scene or source of its own (it carries no sound), and plugins that
record or send out one source by itself, such as Source Record.

**To caption a sound without putting it in the stream,** leave its source unmuted with its volume up, and untick all its
tracks in OBS's **Advanced Audio Properties**. A source with no track ticked is still captioned, and so is one set to
**Monitor Only**.

## Word fixes and profanity filter

- **Word fixes:** fix names and words the speech model mishears, such as obstudio → OBS Studio, or set how a word is
  spelled, such as OBS.
- **Profanity filter:** if you want, mask, hide or remove swear words.

## How downloads are checked

The plugin downloads nothing until you press **Download** (or **Check for new languages**).

| Download | Comes from | Its SHA-256s are |
|---|---|---|
| English | NowCaption's Hugging Face repository (`huggingface.co/Techlm77/nowcaption-models`) | Built into the plugin |
| The other languages | NowCaption's GitHub releases | In the list of languages |

The list of languages comes with the plugin. It is updated over HTTPS from NowCaption's GitHub releases when you press
**Check for new languages**.

Every file is checked against its SHA-256 before it is used, and a file that does not match is not installed.

On Windows, if a firewall stops Windows from checking whether a website's certificate was revoked, the download still
goes ahead, as in a web browser. A certificate known to be revoked is still refused.
