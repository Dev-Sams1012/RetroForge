# Compatibilidade na série 1.x

A versão segue `MAIOR.MENOR.CORREÇÃO`.

## Estável em toda a 1.x

- Nomes dos comandos e das opções, e o significado de cada um.
- Códigos de saída: `0` sucesso, `1` falha, `2` uso incorreto, `130` interrompido.
- Originais nunca são apagados nem alterados.
- Nada é convertido sem confirmação ou `--yes`.
- Formato de saída de cada console e nome padrão do arquivo gerado.

## Pode mudar em versões menores

- Texto das mensagens e o layout da saída. Scripts devem usar o código de saída, não o texto.
- Formato das linhas do `--log`.
- Percentuais usados por `estimate`.
- Novos comandos, opções e consoles.

## Fora da garantia

As bibliotecas C++ internas (`retroforge_core`) não são uma API pública. O comportamento dos
conversores externos e do serviço Hasheous depende dos respectivos projetos.

## Remoções

Um comando ou opção só sai na 2.0. Antes disso, é marcado como obsoleto no changelog e continua
funcionando.
