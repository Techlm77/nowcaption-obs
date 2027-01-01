[English](../../README.md)

<p align="center"><img src="../nowcaption-icon.svg" width="96" alt=""></p>

# NowCaption para OBS

Legendas em tempo real para as suas transmissões ao vivo e vídeos, feitas no seu próprio computador pelos modelos de
voz do próprio NowCaption. Adicione o NowCaption a um microfone, ao áudio do desktop, a um jogo ou a qualquer outra
fonte de áudio no OBS Studio, e o que for dito aparece como legendas na sua transmissão: na Twitch, no YouTube, no
Kick, no Facebook, no Instagram e em qualquer outra plataforma onde você faz transmissões ao vivo ou publica vídeos.
As legendas, e os arquivos de legendas que ele salva junto das suas gravações, são livres para usar nos seus próprios
canais.

O NowCaption para OBS funciona no Windows, macOS e Linux, com o OBS Studio 31 ou mais recente.

## O que ele faz

- **Legendas de qualquer fonte de áudio.** O filtro NowCaption ouve uma fonte de áudio: o seu microfone, a chamada de
  um convidado, o áudio do desktop, um jogo, um vídeo numa fonte de Mídia. O som nunca sai do seu computador.
- **Legendas no vídeo, com o seu estilo.** Adicione uma fonte *Legendas NowCaption* a uma cena e personalize-a:
  qualquer tipo de letra instalado, tamanho e espessura, cores do texto (branco, amarelo, verde-limão, ciano e
  outras, ou a sua própria), um contorno, uma sombra suave, uma caixa de fundo (cor, opacidade, margens, cantos
  arredondados, ou nenhuma, ou ajustada ao texto), alinhamento, largura, linhas, espaçamento entre linhas,
  MAIÚSCULAS, palavras que surgem suavemente à medida que são ditas, linhas que deslizam para cima e quanto tempo as
  legendas ficam depois que a fala termina. Cada fonte de legendas tem a sua própria aparência, então cada cena pode
  ter a sua. Enquanto você não está transmitindo nem gravando, ela mostra um exemplo, para que você possa ajustar o
  estilo ao vivo.
- **Ou numa fonte de Texto.** Já tem uma fonte Texto (GDI+) ou Texto (FreeType 2) com o estilo de que você gosta? O
  filtro pode escrever as legendas nela (dê a ela um tipo de letra que tenha as letras do idioma: o chinês precisa de
  um tipo de letra chinês ali, enquanto a fonte Legendas NowCaption encontra um sozinha). Para o persa e outros
  idiomas escritos da direita para a esquerda, use a fonte Legendas NowCaption: as fontes de Texto do OBS recebem o
  texto preparado para elas, mas é esta fonte que o desenha melhor.
- **Legendas dentro da transmissão.** Ele também pode enviar as legendas na própria transmissão, para as
  plataformas que deixam os espectadores ativarem as legendas no player (CC).
- **Arquivos de legendas.** Cada gravação ganha um arquivo de legendas `.srt` ao lado, pronto para enviar junto com o
  vídeo.
- **Correções de palavras e filtro de palavrões.** Corrija nomes e palavras que o modelo de voz entende
  errado, por exemplo obstudio → OBS Studio, ou defina como uma palavra é escrita, como OBS; e, se quiser,
  mascare, oculte ou remova palavrões.
- **30 idiomas.** Inglês e também árabe (العربية), búlgaro (Български), chinês (普通话), croata (Hrvatski), tcheco
  (Čeština), dinamarquês (Dansk), holandês (Nederlands), finlandês (Suomi), francês (Français), alemão (Deutsch), grego
  (Ελληνικά), hebraico (עברית), hindi (हिन्दी), húngaro (Magyar), indonésio (Bahasa Indonesia), italiano (Italiano),
  japonês (日本語), lituano (Lietuvių), persa (فارسی), polonês (Polski), português (Português), romeno (Română), russo
  (Русский), eslovaco (Slovenčina), espanhol (Español), sueco (Svenska), turco (Türkçe), ucraniano (Українська) e
  vietnamita (Tiếng Việt). Cada idioma é baixado uma única vez, quando você o escolhe (cerca de 120 MB; o chinês, 166
  MB), e fica guardado no seu computador.
- **Leve para o seu computador.** O modelo de voz funciona numa única thread do processador, ao lado do seu jogo e do
  seu codificador; nenhuma placa gráfica é usada para as legendas.

Em breve: **tradução** das legendas ao vivo. Quando todos os idiomas estiverem prontos, o NowCaption vai traduzir as
legendas para outro idioma à medida que elas aparecem, em tempo real.

## Privacidade

- **O seu som fica no seu computador.** A fala é reconhecida no seu próprio computador, offline. O áudio nunca é
  enviado para a internet, gravado pelo plugin nem mandado para lugar nenhum.
- **Só é legendado o que o seu público pode ouvir:** nada enquanto a fonte está no mudo ou com o volume no zero,
  enquanto a tecla de pressionar para falar não está pressionada, ou enquanto a fonte está desativada ou não faz parte
  da sua transmissão ou gravação.
- **Sem conta, sem rastreamento.** Sem login, sem análises, sem telemetria, sem relatórios de falhas, sem verificação
  de atualizações.
- **Online só quando você clica.** O plugin só se conecta à internet quando você pressiona **Baixar** (inglês ou
  outro idioma) ou **Procurar novos idiomas**. Os idiomas vêm das versões publicadas pelo próprio NowCaption no GitHub
  e no Hugging Face, via HTTPS, e cada arquivo é verificado pelo seu SHA-256 antes de ser usado. A única coisa que ele
  envia é o seu nome e a sua versão (como `NowCaption-OBS/0.1.0`), como qualquer download faz.
- **As legendas vão só para onde você as envia:** a sua cena, uma fonte de Texto que você escolher, um arquivo `.srt`
  ao lado das suas próprias gravações e, se você ativar, as legendas da transmissão, que seguem com ela até a
  plataforma onde você transmite.
- Depois que um idioma é baixado, ele funciona sem internet nenhuma.

## Como usar

1. No OBS, clique com o botão direito no seu microfone (ou em qualquer fonte de áudio) no Mixer de áudio, escolha
   **Filtros**, pressione **+** e selecione **NowCaption**.
2. Escolha o **Idioma falado** e pressione **Baixar** na primeira vez que usar.
3. Adicione uma fonte **Legendas NowCaption** à sua cena, escolha a mesma fonte de áudio em **Legendas de** e
   personalize o estilo. (A fonte também pode ativar o NowCaption numa fonte de áudio para você.)

Opcional, nas configurações do filtro: uma fonte de Texto onde escrever as legendas, legendas enviadas na transmissão
e arquivos de legendas ao lado das suas gravações (ativado por padrão).

## Instalação

Baixe o pacote para o seu sistema na página Releases e instale-o como qualquer plugin do OBS:

- **Windows:** descompacte em `C:\ProgramData\obs-studio\plugins\`. Para um OBS portátil
  (`obs64.exe --portable`), copie `nowcaption-obs\bin\64bit\*` para a pasta `obs-plugins\64bit\` dele e
  `nowcaption-obs\data\*` para `data\obs-plugins\nowcaption-obs\`.
- **macOS:** abra o `.pkg` (ele instala só para o seu usuário, em
  `~/Library/Application Support/obs-studio/plugins`). Se o macOS não abrir o arquivo porque não consegue verificar
  o desenvolvedor, abra **Ajustes do Sistema → Privacidade e Segurança** e pressione **Abrir Mesmo Assim**. Na
  primeira vez que o OBS iniciar, o macOS também pode perguntar sobre a câmera virtual do próprio OBS: ela é do OBS,
  não do NowCaption.
- **Linux** (PCs de 64 bits com glibc 2.38 ou mais recente):
  - **Ubuntu 24.04 ou mais recente, Linux Mint 22, Pop!_OS 24.04 e Zorin OS 18:** instale o `.deb`
    (`sudo apt install ./nowcaption-obs-*-x86_64-linux-gnu.deb`). No Ubuntu 24.04 e nos sistemas baseados nele, o
    OBS do próprio sistema é antigo demais (30.0): instale primeiro o OBS a partir do PPA oficial do OBS
    (`sudo add-apt-repository ppa:obsproject/obs-studio` e `sudo apt install obs-studio`).
  - **Qualquer outra distribuição com o seu próprio OBS** (Fedora, Arch Linux, CachyOS, EndeavourOS, Manjaro,
    openSUSE, NixOS e outras): extraia `nowcaption-obs-*-user-folder.tar.xz` em `~/.config/obs-studio/plugins/`
    (`mkdir -p ~/.config/obs-studio/plugins && tar -xJf nowcaption-obs-*-user-folder.tar.xz -C ~/.config/obs-studio/plugins/`).
  - **OBS do Flathub** (Bazzite, SteamOS ou qualquer distribuição): extraia o mesmo pacote na pasta própria do
    Flatpak, `~/.var/app/com.obsproject.Studio/config/obs-studio/plugins/`.
  - **Sem suporte:** Ubuntu 22.04 e Debian 12 (o sistema é antigo demais). O OBS do próprio Debian 13 (30.2) também
    é antigo demais: no Debian 13, use o OBS do Flathub.
  - As distribuições testadas estão listadas no [README em inglês](../../README.md#tested-distributions).

O mecanismo de voz (sherpa-onnx e ONNX Runtime) vem embutido no plugin, então ele funciona ao lado de outros plugins
que trazem o seu próprio ONNX Runtime (testado ao lado de outro plugin de legendas que faz isso:
[docs/TEST-RESULTS.md](../TEST-RESULTS.md)).

O plugin não baixa nada até você pressionar Baixar (ou Procurar novos idiomas). O inglês vem do repositório do
NowCaption no Hugging Face (`huggingface.co/Techlm77/nowcaption-models`), e os outros idiomas, das versões publicadas
do NowCaption no GitHub. De onde vem a confiança: os SHA-256 do inglês vêm embutidos no plugin; os SHA-256 dos outros
idiomas estão na lista de idiomas, que vem com o plugin e é atualizada via HTTPS a partir das versões publicadas do
NowCaption no GitHub quando você pressiona Procurar novos idiomas. Cada arquivo é verificado pelo seu SHA-256 antes de
ser usado, e um arquivo que não confere não é instalado. (No Windows, se um firewall impedir o Windows de verificar se
o certificado de um site foi revogado, o download continua mesmo assim, como num navegador: um certificado que se sabe
estar revogado continua sendo recusado.)

---

NowCaption™ é uma marca comercial de Techlm77.
