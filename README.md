# RetroForge

Identifica e compacta bibliotecas de jogos retro pela linha de comando. O console é reconhecido
pela estrutura e pela assinatura de cada arquivo, e cada um segue para o compressor adequado.
Funciona offline, e **os arquivos originais nunca são apagados**.

## Formatos

| Console | Entrada | Saída | Ferramenta |
|---|---|---|---|
| PS1, Saturn, Sega CD | `.cue` + `.bin`, `.iso` | `.chd` | `chdman` |
| PS2 | `.iso`, `.cue` + `.bin` | `.chd` | `chdman` |
| Dreamcast | `.gdi` | `.chd` | `chdman` |
| GameCube, Wii | `.iso` | `.rvz` | `dolphin-tool` |
| PSP | `.iso` | `.cso` | `maxcso` |
| SNES, Mega Drive | `.sfc`, `.smc`, `.md`, `.gen`, `.32x` | `.zip` | embutido (libzip) |

Imagens `.cdi` de Dreamcast e `EBOOT.PBP` de PSP são bloqueadas de propósito.

## Instalação (Linux)

Pelo pacote da release (sem compilar): baixe o `.tar.gz` em
[Releases](https://github.com/Dev-Sams1012/RetroForge/releases) e instale o binário em
`~/.local/bin`, pasta de programas do seu usuário já presente no `PATH`:

```sh
tar -xzf retroforge-*.tar.gz
mkdir -p ~/.local/bin
cp retroforge-*/bin/retroforge ~/.local/bin/
retroforge check
```

Ou compile a partir do código-fonte:

```sh
# Ubuntu / Linux Mint
sudo apt install build-essential cmake pkg-config libzip-dev libcurl4-openssl-dev libssl-dev \
    nlohmann-json3-dev mame-tools

git clone --recursive https://github.com/Dev-Sams1012/RetroForge.git
cd RetroForge
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
sudo cmake --install build
```

Para PSP, instale o [maxcso](https://github.com/unknownbrackets/maxcso). Para GameCube, deixe o
`dolphin-tool` no `PATH` ou instale o Dolphin via Flatpak (`org.DolphinEmu.dolphin-emu`).
No Flatpak, o Dolphin precisa ter permissão de acesso à pasta dos jogos.

## Uso

A CLI é toda em inglês (comandos, opções e mensagens).

```sh
retroforge check                     # quais conversores estão instalados
retroforge identify ~/Games          # console de cada arquivo
retroforge estimate ~/Games          # plano e economia estimada
retroforge compress ~/Games --dry-run
retroforge compress ~/Games --output-dir ~/Compressed
retroforge hash ~/Games              # xxHash de cada jogo
retroforge metadata ~/Games          # nome oficial, consultado no Hasheous
retroforge metadata ~/Games --rename
```

`compress` mostra o plano e pede confirmação (`y`) antes de converter. Em scripts, sem terminal,
use `--yes`.

| Opção | Efeito |
|---|---|
| `-o, --output-dir PASTA` | Grava tudo em uma única pasta (padrão: ao lado do original) |
| `--no-recursive` | Não entra em subpastas |
| `--overwrite` | Refaz arquivos já convertidos |
| `-n, --dry-run` | Mostra o plano sem converter |
| `-y, --yes` | Converte sem pedir confirmação |
| `-j, --jobs N` | Conversões simultâneas (padrão: 1/4 dos núcleos) |
| `--cpu-limit %` | Não inicia novas conversões acima deste uso de CPU (padrão: 95; 0 desativa) |
| `--log ARQUIVO` | Registra o resultado de cada conversão |
| `-q, --quiet` | Mostra só resultados e erros |
| `-v, --verbose` | Mostra detalhes, inclusive a saída do conversor |
| `-V, --version` | Mostra a versão |

`Ctrl+C` interrompe as conversões e remove os arquivos parciais. Para cancelar só uma, digite o
número dela e Enter.

`metadata` é o único comando que usa a internet: ele envia o SHA-1 de cada jogo ao
[Hasheous](https://hasheous.org). Jogos com faixas (`.cue`, `.gdi`) não são renomeados.

## Menu de contexto

```sh
./integracao/install-menu.sh            # Nemo, Nautilus e Dolphin
./integracao/install-menu.sh --remove
```

Códigos de saída: `0` sucesso, `1` alguma falha, `2` uso incorreto, `130` interrompido.

## Limitações da 1.0

- Apenas Linux.
- A economia mostrada por `estimate` é uma média por console, não uma medida do arquivo.
- Interface gráfica ainda não existe.

## Desenvolvimento

```sh
cmake -B build && cmake --build build -j
ctest --test-dir build --output-on-failure
```

Os testes usam arquivos sintéticos e conversores falsos. O livro do projeto está em `docs/`.

## Licença

Livre para uso não comercial ([PolyForm Noncommercial 1.0.0](LICENSE.md)). Uso comercial exige
acordo prévio com o autor: veja [COMMERCIAL.md](COMMERCIAL.md). É código-fonte disponível, não
"open source" pela definição da OSI.

Veja também o [changelog](CHANGELOG.md), a [arquitetura](docs/ARQUITETURA.md) e a
[política de compatibilidade](docs/COMPATIBILIDADE.md).
