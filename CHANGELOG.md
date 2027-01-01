# Changelog

Formato baseado no [Keep a Changelog](https://keepachangelog.com/pt-BR/1.1.0/), com
[Versionamento Semântico](https://semver.org/lang/pt-BR/).

## [1.0.0] - ainda não publicada

Primeira versão estável: CLI para Linux.

### Adicionado

- Comandos `identify`, `estimate`, `compress`, `check`, `hash` e `metadata`.
- Identificação de PS1, PS2, PSP, Saturn, Sega CD, Dreamcast, GameCube, Wii, SNES e Mega Drive.
- Conversão para CHD, RVZ, CSO e ZIP, sem apagar os originais.
- Confirmação antes de converter, `--yes` e `--dry-run`.
- Progresso, cancelamento individual, `Ctrl+C` seguro, `--log`, `--quiet` e `--verbose`.
- Estimativa de economia, hash XXH64 e nome oficial via Hasheous.
- Menu de contexto para Nemo, Nautilus e Dolphin, e pacote `.tar.gz`.

### Corrigido

- Ferramentas externas são executadas sem shell e o código de saída é verificado.
- `.iso` só vira CHD de DVD quando é de PS2.
- ISO de Sega CD não é mais identificada como Mega Drive.
