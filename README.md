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

```sh
retroforge verificar                 # quais conversores estão instalados
retroforge identificar ~/Jogos       # console de cada arquivo
retroforge estimar ~/Jogos           # plano e economia estimada
retroforge comprimir ~/Jogos --simular
retroforge comprimir ~/Jogos --saida ~/Compactados
retroforge hash ~/Jogos              # xxHash de cada jogo
retroforge metadados ~/Jogos         # nome oficial, consultado no Hasheous
retroforge metadados ~/Jogos --renomear
```

| Opção | Efeito |
|---|---|
| `-o, --saida PASTA` | Grava tudo em uma única pasta (padrão: ao lado do original) |
| `--sem-subpastas` | Não entra em subpastas |
| `--sobrescrever` | Refaz arquivos já convertidos |
| `-n, --simular` | Mostra o plano sem converter |
| `-j, --tarefas N` | Conversões simultâneas (padrão: 1/4 dos núcleos) |
| `--log ARQUIVO` | Registra o resultado de cada conversão |
| `--limite-cpu %` | Não inicia novas conversões acima deste uso de CPU (padrão: 95; 0 desativa) |

`Ctrl+C` interrompe as conversões e remove os arquivos parciais. Para cancelar só uma, digite o
número dela e Enter.

`metadados` é o único comando que usa a internet: ele envia o SHA-1 de cada jogo ao
[Hasheous](https://hasheous.org). Jogos com faixas (`.cue`, `.gdi`) não são renomeados.

## Menu de contexto

```sh
./integracao/instalar-menu.sh            # Nemo, Nautilus e Dolphin
./integracao/instalar-menu.sh --remover
```

Códigos de saída: `0` sucesso, `1` alguma falha, `2` uso incorreto, `130` interrompido.

## Limitações da 1.0

- Apenas Linux.
- A economia mostrada por `estimar` é uma média por console, não uma medida do arquivo.
- Interface gráfica ainda não existe.

## Desenvolvimento

```sh
cmake -B build && cmake --build build -j
ctest --test-dir build --output-on-failure
```

Os testes usam arquivos sintéticos e conversores falsos. O livro do projeto está em `docs/`.
