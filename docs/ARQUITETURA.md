# Arquitetura

## Visão geral

Dois alvos: `retroforge_core` (biblioteca com toda a regra) e `retroforge` (CLI, que só lê
argumentos e apresenta resultados). Uma futura interface gráfica usa o mesmo núcleo.

```
caminhos -> VarredorDeBiblioteca -> PlanejadorDeLote -> confirmação -> BatchConversionManager
                                     |            |                      |
                          ConsoleIdentifier   BatchStorageEstimator   CompressionRouter -> conversor
```

## Mapa de módulos (`core/`)

| Módulo | Responsabilidade |
|---|---|
| `identification` | Console de cada arquivo, por extensão, estrutura e assinatura; folhas `.cue`/`.gdi` |
| `biblioteca` | Varredura de pastas e plano do lote (pronto, bloqueado, já convertido etc.) |
| `estimation` | Tamanho original e estimado, em paralelo |
| `compression` | Rota por console e conversores (`chdman`, `dolphin-tool`, `maxcso`, libzip) |
| `batch` | Fila de jobs, limite de simultaneidade e cancelamento |
| `concurrency` | `ThreadPool` e pausa automática por uso de CPU |
| `process` | Execução de ferramentas externas e busca no `PATH` |
| `scraping` | XXH64, SHA-1 e consulta ao Hasheous |
| `io` | Leitura binária e arquivo mapeado em memória |
| `log`, `models` | Registro em arquivo e tipos compartilhados |
| `bootstrap` | Monta o identificador e o roteador com tudo registrado |

## Decisões

- **Offline-first:** só `metadata` usa a rede.
- **Originais intocados:** a saída é gravada como `*.parcial.<ext>` e renomeada apenas no sucesso.
- **Sem shell:** processos externos usam `posix_spawn` com lista de argumentos, em grupo próprio,
  para que o cancelamento encerre toda a árvore.
- **Bloqueio por segurança:** `.cdi` e `EBOOT.PBP` nunca têm rota.
- **Ordem dos detectores importa:** Saturn e Sega CD vêm antes do Mega Drive.
- **Estimativa é média por console:** medir de verdade custaria quase o mesmo que converter.
- **Idioma:** a CLI é em inglês; código, comentários e documentação são em português.

## Como estender

**Novo console:** veja [CONTRIBUTING.md](../CONTRIBUTING.md).

**Novo conversor:** implemente `ICompressionStrategy` (ou herde de `ConversorExterno` e defina
`montar_comando` e a leitura de progresso) e registre em `CompressionEngineFactory`.

**Novo comando:** declare em `cli/Comandos.hpp`, implemente e registre o subcomando em
`cli/main.cpp`.

## Testes

`ctest` roda testes do núcleo e da CLI com arquivos sintéticos, conversores falsos, um servidor
HTTP local e um pseudo-terminal. O CI compila com `-Werror` e repete tudo com ASan/UBSan e TSan.
