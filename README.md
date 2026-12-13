# TD-nx — The Darkness para Nintendo Switch

Port homebrew não oficial de **The Darkness** para Nintendo Switch, a partir da edição de Xbox 360. O ReXGlue recompila
o código PowerPC do jogo para ARM64, e o desenho usa o **reNut**, um renderizador no nível do Direct3D sobre deko3d, na
versão da [renut_nx_ultimate_base](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base).

> [!NOTE]
> **Pré-alpha, em produção. Ainda não há release para baixar.** Este repositório tem o código-fonte do trabalho em
> andamento. No Switch o jogo abre, tem menu e gameplay com som, mas ainda não dá para jogar de ponta a ponta.

[Instalação](#instalação) · [Estado](#estado-do-port) · [Créditos](#créditos-e-referências) · [English overview](#english-overview)

## Créditos e referências

**Como eu trabalho:** na verdade sou mais um Dr. Frankenstein. Pego técnicas e partes de vários ports, encaixo e crio o que ainda falta para cada jogo rodar. Os maiores ganhos vêm de quem cria do zero: **ChanseyIsTheBest** (a base renut_nx, por trás de quase todos os ports novos de 360) e **StevensND** (NFSMW-NX, LM-NX, Gears-NX e anos de mods e patches de 60 fps para Switch). Sem eles, quase nada aqui rodaria tão bem, nem chegaria aqui tão rápido. Obrigado! Este port é feito sobre a renut_nx_ultimate_base do ChanseyIsTheBest, com a camada Horizon do SDK que veio do NFSMW-NX do StevensND.

> **How I work:** honestly, I'm more of a Dr. Frankenstein. I take techniques and pieces from many ports, fit them together, and create whatever is still missing for each game to run. The biggest gains come from people who build things from scratch: **ChanseyIsTheBest** (the renut_nx base behind almost all the new 360 ports) and **StevensND** (NFSMW-NX, LM-NX, Gears-NX, and years of Switch mods and 60 fps patches). Without them, almost nothing here would run as well as it does, or get here so fast. Thank you! This port is built on ChanseyIsTheBest's renut_nx_ultimate_base, with the Horizon SDK layer from StevensND's NFSMW-NX.

### Jogo original

- **The Darkness** foi desenvolvido pela **Starbreeze Studios** e publicado pela **2K Games** (2007), baseado nos
  quadrinhos da **Top Cow Productions**.

O jogo, os personagens, a arte, a música, as vozes e o design pertencem aos seus donos e às equipes que os criaram. Se
você gosta deste port, apoie as versões oficiais.

### Port e ferramentas

- **ChanseyIsTheBest** pela [renut_nx_ultimate_base](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base), a base
  deste port, e pelo [renut-nx](https://github.com/ChanseyIsTheBest/renut-nx).
- **invinceble55-wq** pelo [Estacado](https://github.com/invinceble55-wq/Estacado-The-Darkness-Recomp), a recompilação
  do The Darkness para PC, usada como mapa e referência do jogo.
- **masterspike52** pelo [reNut](https://github.com/masterspike52/reNut), o renderizador no nível do Direct3D.
- **StevensND** pelo [nfsmw-nx](https://github.com/StevensND/nfsmw-nx), de onde vem a camada Horizon do SDK usada pela
  base.
- **Tom Clay e colaboradores do Xenia** pelo [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk), e **hedge-dev** pelo
  [XenosRecomp](https://github.com/hedge-dev/XenosRecomp).
- **devkitPro** pela toolchain do Switch (devkitA64, libnx, deko3d).

Todos os projetos de origem e suas licenças estão em [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

## Instalação

**Ainda sem release.** Quando houver, a ideia é seguir o mesmo formato do [LP3-nx](https://github.com/ramonDias07/LP3-nx):
o NRO e a configuração em `switch/td-nx/`, e os arquivos do jogo e os caches de shaders gerados no PC a partir do seu
próprio dump do disco de Xbox 360. Nada do jogo vem no repositório nem virá nas releases.

**Menu do port:** `+` e `−` juntos.

## Estado do port

| Área | Estado (código em andamento, testes no Switch) |
| --- | --- |
| Progresso | Abre, carrega o disco extraído, tem menu e gameplay com som. Ainda não é jogável de ponta a ponta. |
| Desempenho | Limite de 30 FPS no toml. Ainda sem medição formal; as otimizações ainda não começaram. |
| Problemas conhecidos | Piscadas pretas no Switch (em investigação). Imagem clara e saturada demais. Travamento do console algumas vezes, 17 a 90 s depois de abrir. O personagem da tela de carregamento não aparece. Um quadrado azul na tela. |

## Compilar a partir do código

Não é necessário para jogar. Para compilar: Windows com a toolchain da renut_nx_ultimate_base (Python, CMake, Ninja,
LLVM, devkitPro), com a pasta da toolchain portátil na variável de ambiente `TD_TOOLCHAIN` (veja `tools/td_env.bat`), e
um dump próprio do disco (`default.xex` SHA-256
`AACE35A8F9BCDC7F28AEAB9FF8CF3BDF200353F5C83705F6284487347ACB3C5F`, Title ID `545407EE`). Veja
[docs/building.md](docs/building.md) (documentação da base) e [docs/renut_base_README.md](docs/renut_base_README.md).

## O que há no código

| Pasta | Conteúdo |
| --- | --- |
| `app/` | Camada do app e do jogo: manifesto do codegen, ganchos, ajustes do reNut para o jogo, menu do port e configuração. |
| `sdk/` | ReXGlue SDK com a camada Horizon (Switch) da base. |
| `shaders/` | Tradutor de shaders (XenosRecomp) da base. |
| `tools/` | Codegen e passes sobre o código gerado, build e censos de diagnóstico. |
| `dist/switch/` | O que vai para o cartão SD além do NRO. |
| `docs/` | Documentação da base e as capturas (`screenshots/`). |

## Capturas no Switch

Capturas tiradas no Switch físico durante os testes. A linha laranja no alto é o aviso de shaders compilando. A imagem
ainda está clara demais (problema conhecido).

![Aviso de save, no início](docs/screenshots/td-1.jpg)
![Abertura, no carro](docs/screenshots/td-2.jpg)

## Contribuições

Testes, sugestões e pull requests são bem-vindos. [Issues](https://github.com/ramonDias07/TD-nx/issues)

Se o projeto for útil, deixe uma estrela no GitHub para acompanhar o repositório.

## English overview

**TD-nx** is an unofficial Nintendo Switch homebrew port of **The Darkness** from Xbox 360, built on
[renut_nx_ultimate_base](https://github.com/ChanseyIsTheBest/renut_nx_ultimate_base) (ReXGlue static recompilation and
the reNut Direct3D-level renderer on deko3d), with the [Estacado](https://github.com/invinceble55-wq/Estacado-The-Darkness-Recomp)
PC recompilation as a map of the game.

**Pre-alpha, work in progress: there is no release yet.** On the Switch it boots, reaches the menu and gameplay with
audio, but it is not playable start to finish yet. 30 FPS cap in the toml; no formal FPS measurement and no
optimisation yet. Known issues: black flickers on the Switch (being investigated), image too bright and saturated,
occasional full console freeze 17–90 s after boot, the loading-screen character does not show, a blue quad on screen.

**Menu:** press `+` and `−` together.

**Building:** Windows with the renut_nx_ultimate_base toolchain (set `TD_TOOLCHAIN` to its portable folder, see
`tools/td_env.bat`) and your own disc dump (`default.xex` SHA-256 above, Title ID `545407EE`). See
[docs/building.md](docs/building.md).

**Original game and legal notice.** *The Darkness* was developed by **Starbreeze Studios** and published by **2K Games**,
based on the **Top Cow Productions** comics. This is a non-commercial fan project. It is **not affiliated with or
endorsed by** 2K, Starbreeze, Top Cow, Microsoft or Nintendo. This repository contains no game code or assets: the game
files and shaders are generated on your PC from your own disc. Rights holders with a concern can open an issue, and the
material will be reviewed or removed promptly.

## Apoio / Support

Se você curte o projeto e quiser apoiar / If you enjoy my work and want to support me:

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/houndbrramon)

## Aviso legal

Este é um projeto de fãs, não oficial e sem fins lucrativos. **Não tem afiliação, patrocínio nem aprovação** da 2K
Games, Starbreeze, Top Cow, Microsoft ou Nintendo.

- *The Darkness* é marca de seus respectivos donos.
- *Xbox 360* é marca da Microsoft Corporation e *Nintendo Switch* é marca da Nintendo. Os nomes aparecem aqui só para
  indicar compatibilidade.
- Este repositório **não distribui** o jogo, seus executáveis, arquivos de dados, áudio, vídeo, texturas, shaders, código
  recompilado nem chaves. Para compilar, é preciso um disco original adquirido legalmente e um dump feito pela própria
  pessoa. Não peça nem compartilhe arquivos ou NROs que contenham dados do jogo.
- Titulares de direitos com alguma objeção podem abrir uma [issue](https://github.com/ramonDias07/TD-nx/issues). O
  material será revisto ou removido prontamente.

## Licenças

O código deste port segue a GPL-3.0, a mesma da renut_nx_ultimate_base. Os componentes de terceiros mantêm suas licenças
(veja [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)). A GPL-3.0 vale apenas para o código deste repositório e não
cobre o jogo original nem os dados extraídos dele. O dump, os executáveis do jogo, a recompilação gerada, os shaders e
caches derivados, os saves e os NROs gerados ficam no computador de quem compila.
