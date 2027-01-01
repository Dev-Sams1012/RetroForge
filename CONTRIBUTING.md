# Contribuindo

## Preparar e testar

```sh
git clone --recursive https://github.com/Dev-Sams1012/RetroForge.git
cd RetroForge
cmake -B build && cmake --build build -j
ctest --test-dir build --output-on-failure
find core cli tests -name '*.cpp' -o -name '*.hpp' | xargs clang-format -i
```

## Convenções

- C++20; identificadores e comentários em português. Tudo que a CLI mostra é em inglês.
- Cada arquivo inclui diretamente o que usa.
- Commits no formato `tipo(escopo): descrição`, em inglês.
- Nenhuma conversão pode apagar ou alterar o arquivo original.

## Licença das contribuições

O projeto usa a [PolyForm Noncommercial 1.0.0](LICENSE.md) e o autor concede licenças comerciais
à parte. Ao enviar uma contribuição, você concorda que ela seja distribuída sob essa licença e que
o autor possa incluí-la também nos acordos comerciais.

## Adicionar um console

1. Novo valor em `models/Console.hpp` e o nome em `models/NomeDoConsole.hpp`.
2. Um detector em `identification/detectors/`, registrado em `IdentificationEngineFactory`.
3. A rota em `CompressionEngineFactory` e a proporção em `StorageEstimator`.
4. Um caso em `tests/teste_identificacao.cpp`, com arquivo sintético.

## Problemas

Ao abrir uma issue, informe o console, a extensão, o comando usado e a saída de `--log`.
Não anexe jogos.
