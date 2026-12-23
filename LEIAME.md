# Decisor_VAR_deTuring

## VAR de Turing — Questão 5

Projeto de simulação para BitDogLab com Raspberry Pi Pico W e LVGL. A interface demonstra somente o exemplo do item (a); os outros arquivos de exemplo podem permanecer no projeto, mas não são oferecidos na interface.

## COMO O PROGRAMA DEVE FICAR

### Linguagem e máquinas

- `L = { w | w começa com 0 }`, com `Σ = {0, 1}`.
- `M` reconhece `L`: percorre a cadeia até o fim, volta ao símbolo `<` e aceita quando o primeiro símbolo é `0`.
- `N` reconhece o complemento de `L`: aceita `ε` e as cadeias que começam com `1`. Se a cadeia começa com `0`, anda para a direita para sempre.
- As definições de `M` e `N` e as regras dos quatro procedimentos não devem ser alteradas.

### Procedimentos

1. **D da IA (item a):** executa `M` por até `2^|w|` movimentos. Se `M` não aceitar nesse prazo, executa `N` até parar.
2. **D′ (item b):** executa `M` pelo mesmo prazo. Se `M` não aceitar, rejeita.
3. **VAR de Turing (item c):** alterna um movimento de `M` e um de `N`, sem prazo, e termina no primeiro sinal: `M` aceita → aceita; `M` para sem aceitar → rejeita; `N` aceita → rejeita; `N` para sem aceitar → aceita.
4. **Variante par:** na rodada `k`, reinicia `M` e `N` e simula cada uma por até `k` movimentos, `M` primeiro. Se `M` aceitar, aceita e não executa `N` nessa rodada. Se `N` aceitar, rejeita. Se nenhuma aceitar, começa a rodada `k + 1`.

### Fluxo e controles

O programa mostra uma abertura ilustrada com o título **VAR de Turing** por 6 segundos e então abre a tela de montagem da cadeia. O fluxo é **Cadeia → Procedimento → Execução/resultado**. `B`, durante a execução ou no resultado, retorna à seleção de procedimentos, preservando a cadeia e o cartão selecionado.

- A tela da cadeia mostra o título **Começa com 0 (item a)**, a linguagem, o comportamento de `M` e `N`, `w` e seu tamanho (máximo 12).
- `A` acrescenta `0`; `B` acrescenta `1`; `◄` apaga o último símbolo; `▼` limpa a cadeia; `►` ou o botão do joystick abre a seleção de procedimentos.
- A matriz representa a cadeia: `0` em vermelho e `1` em verde.
- A tela de procedimentos mostra a cadeia (`w = ε` quando vazia), permite selecionar com `▲`/`▼` e executar com `A`. O cartão do último procedimento permanece marcado; inicialmente, fica marcado **D da IA**. `B` retorna à cadeia.
- A tela de execução identifica o procedimento, mostra a cadeia, velocidade, fitas, estados, movimentos, rodada e transições. `A` pausa/continua; `►` avança um passo quando pausado; `▲`/`▼` ajusta a velocidade entre 6 (80 ms), 7 (50 ms), 8 (25 ms) e 9 (10 ms); o botão do joystick liga/desliga o som.
- No **D da IA**, `B` enquanto espera `N` mostra **SEM RESPOSTA** na primeira vez; o `B` seguinte retorna aos procedimentos.
- No resultado, `▲`/`▼` rola o texto; `A` executa novamente; `B` retorna aos procedimentos.
- O LED RGB e o buzzer acompanham a execução e o resultado. As fitas identificam `M` em ciano e `N` em magenta.
- As telas têm fundo opaco e são carregadas sem animação. Se o conteúdo do resultado exceder a área visível, a caixa permite rolagem.

### Resultados de referência

- Para `w = 01`, `D da IA` executa quatro movimentos de `M` e depois fica aguardando `N`; `D′` rejeita e mostra **ERRADO: w ∈ L**. O VAR aceita na rodada 7 (`M`: 7 movimentos; `N`: 6). A variante par aceita na rodada 7 com 49 movimentos simulados (`M`: 28; `N`: 21).
- Para `w = 10`, os quatro procedimentos rejeitam. `N` aceita no primeiro movimento em `D da IA`; `D′` rejeita após o prazo; o VAR e a variante par rejeitam na rodada 1.
