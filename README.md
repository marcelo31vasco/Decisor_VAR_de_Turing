<div align="center">

<img src="docs/imagens/banner.png" alt="VAR de Turing: de reconhecedores a um decisor, na BitDogLab" width="100%">

# VAR de Turing

**De reconhecedores a um decisor, rodando na BitDogLab.**
Simulação da Questão 5 da Prova Lista 03 de Teoria da Computação (PPGCOMP/UFPA): por que um prazo fixo não transforma dois reconhecedores em um decisor, e como decidir a linguagem sem prazo nenhum.

[![C11](https://img.shields.io/badge/C-11-A8B9CC?logo=c&logoColor=white)](#como-compilar-e-gravar)
[![Raspberry Pi Pico W](https://img.shields.io/badge/Raspberry%20Pi-Pico%20W-C51A4A?logo=raspberrypi&logoColor=white)](#hardware)
[![Pico SDK](https://img.shields.io/badge/Pico%20SDK-2.3.1-2E7D32)](#como-compilar-e-gravar)
[![LVGL](https://img.shields.io/badge/LVGL-9.2.2-1F6FEB)](https://github.com/lvgl/lvgl)
[![BitDogLab](https://img.shields.io/badge/placa-BitDogLab-0B1A2A)](https://github.com/BitDogLab/BitDogLab)
[![Licença MIT](https://img.shields.io/badge/licen%C3%A7a-MIT-FFD400)](LICENSE)

<!-- Troque LINK_DO_VIDEO pelo link do YouTube (deixe o vídeo como "Não listado" ou "Público") -->
[**▶ Vídeo da defesa**](LINK_DO_VIDEO) · [Como o VAR decide](#como-o-var-decide) · [Telas](#as-telas) · [Compilar](#como-compilar-e-gravar)

</div>

---

## Sumário

- [A questão em um minuto](#a-questão-em-um-minuto)
- [Demonstração](#demonstração)
- [Os quatro procedimentos](#os-quatro-procedimentos)
- [O exemplo do item (a)](#o-exemplo-do-item-a)
- [Como o VAR decide](#como-o-var-decide)
- [Variante par](#variante-par)
- [As telas](#as-telas)
- [Controles](#controles)
- [Hardware](#hardware)
- [Como compilar e gravar](#como-compilar-e-gravar)
- [Estrutura do projeto](#estrutura-do-projeto)
- [Testes no computador](#testes-no-computador)
- [Monitor serial](#monitor-serial)
- [Detalhes técnicos](#detalhes-técnicos)
- [Referências](#referências)
- [Autor](#autor)

---

## A questão em um minuto

Há duas máquinas de Turing determinísticas: **M reconhece L** e **N reconhece o complemento de L**. Para toda palavra w, exatamente uma delas aceita, mas **ninguém sabe em quantos passos**. Uma máquina que só reconhece pode entrar em loop nas palavras que não aceita.

Uma IA propôs este procedimento **D**:

1. simular M por no máximo 2^|w| passos e aceitar se M aceitar;
2. senão, abandonar M e rodar N até ela parar: se N aceitar, rejeitar; se N rejeitar, aceitar.

A justificativa da IA foi: "como exatamente uma das duas aceita, D sempre termina". **Não termina.** Se w está em L e M precisa de mais de 2^|w| passos, D abandona M e fica esperando N, que não é obrigada a parar quando w está em L.

Este projeto mostra essa falha na placa, com a mesma entrada nos itens (a) e (b), e implementa a correção do item (c): o **VAR de Turing**, que alterna um movimento de M e um de N e nunca abandona nenhuma das duas.

> [!NOTE]
> Minha matrícula termina em **0**, então a variante analisada na defesa é a **par**. Ela também está implementada na placa.

---

## Demonstração

<p align="center">
  <img src="docs/imagens/demo_dia_x_var.gif" alt="D da IA e VAR de Turing lado a lado com w = 01" width="860">
</p>

<p align="center"><sub>Mesma entrada, <b>w = 01</b>. À esquerda, o <b>D da IA</b> abandona M depois de 4 movimentos e fica esperando N, que anda sobre os brancos para sempre. À direita, o <b>VAR de Turing</b> alterna M e N e <b>aceita na rodada 7</b>. Embaixo de cada tela, a matriz de LEDs da placa: M em ciano, N em magenta.</sub></p>

<table>
  <tr>
    <td align="center" width="50%">
      <img src="docs/imagens/placa.jpg" alt="BitDogLab com a tela ST7789 mostrando ACEITA" width="300"><br>
      <sub>A BitDogLab com a tela IPS 240×320 (ST7789) e a matriz 5×5 acesa. Foto de um teste com uma versão anterior da interface.</sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/imagens/variante_par.gif" alt="Variante par com w = 01" width="300"><br>
      <sub>Variante par com w = 01: as fitas recomeçam a cada rodada, e M aceita na rodada 7, depois de 49 passos simulados.</sub>
    </td>
  </tr>
</table>

---

## Os quatro procedimentos

| Procedimento | Regra | w = 01 (está em L) | w = 10 (não está em L) | w = 0111 (está em L) |
|---|---|---|---|---|
| **D da IA**<br>item (a) | M por até 2^\|w\| movimentos; depois, N até parar | ⏳ **sem resposta**: M precisaria de 7 movimentos (prazo 4) e N entra em loop | ✅ rejeita: N aceita no 1º movimento | ✅ aceita: M aceita no movimento 11 (prazo 16) |
| **D′**<br>item (b) | M pelo mesmo prazo; se não aceitar, rejeita | ❌ **rejeita, errado**: 01 está em L | ✅ rejeita | ✅ aceita |
| **VAR de Turing**<br>item (c) | um movimento de M e um de N por rodada, sem prazo | ✅ aceita na rodada 7 (M: 7 mov., N: 6) | ✅ rejeita na rodada 1 (sinal 3) | ✅ aceita na rodada 11 |
| **Variante par**<br>defesa | na rodada k, M e N recomeçam e andam até k passos | ✅ aceita na rodada 7 (49 passos: 28 de M e 21 de N) | ✅ rejeita na rodada 1 | ✅ aceita na rodada 11 (121 passos) |

O contraexemplo precisa de uma palavra curta. Para |w| ≥ 4, temos 2|w| + 3 ≤ 2^|w|, M aceita dentro do prazo e a IA acerta. Por isso a falha aparece com w = 01 e não com w = 0111.

Trocar o prazo por 2^(2^|w|) consertaria este exemplo (16 ≥ 7), mas não serve para todo reconhecedor. Basta uma M′ que, antes de agir como M, gaste de propósito mais passos do que esse prazo.

---

## O exemplo do item (a)

**L = { w ∈ {0,1}\* | w começa com 0 } = 0(0 | 1)\***, uma linguagem regular. Assim, 0, 00 e 01 estão em L; ε, 1 e 10 não estão.

**M reconhece L, mas devagar.** Ela vai até o fim de w, volta ao `<` e só então olha o primeiro símbolo. Aceita w ∈ L em **2|w| + 3** movimentos. Se o primeiro símbolo é 1, ou se w = ε, M para em q₂ sem aceitar.

M = ({q₀, q₁, q₂, q₃}, {0, 1}, {0, 1, <, B}, δ, q₀, <, B, {q₃})

```mermaid
flowchart LR
    inicioM(( )) --> q0((q₀))
    q0 -- "0/(0,D), 1/(1,D)" --> q0
    q0 -- "B/(B,E)" --> q1((q₁))
    q1 -- "0/(0,E), 1/(1,E)" --> q1
    q1 -- "#lt;/(#lt;,D)" --> q2((q₂))
    q2 -- "0/(0,D)" --> q3(((q₃)))
    style inicioM fill:none,stroke:none
```

**N reconhece o complemento, {ε} ∪ 1(0 | 1)\*.** Ela aceita no primeiro movimento; se w começa com 0, anda para a direita para sempre. Entrar em loop nas palavras de L é permitido a quem só reconhece.

N = ({p₀, p₁, p₂}, {0, 1}, {0, 1, <, B}, δ, p₀, <, B, {p₁})

```mermaid
flowchart LR
    inicioN(( )) --> p0((p₀))
    p0 -- "1/(1,D), B/(B,D)" --> p1(((p₁)))
    p0 -- "0/(0,D)" --> p2((p₂))
    p2 -- "0/(0,D), 1/(1,D), B/(B,D)" --> p2
    style inicioN fill:none,stroke:none
```

Com **w = 01**, o prazo da IA é 2² = 4, e M só aceita no 7º movimento:

```text
M: (<, q₀, 01B) ⊢ (<0, q₀, 1B) ⊢ (<01, q₀, B) ⊢ (<0, q₁, 1B) ⊢ (<, q₁, 01B)     ← fim do prazo (4)
   ⊢ (ε, q₁, <01B) ⊢ (<, q₂, 01B) ⊢ (<0, q₃, 1B)                                ← aceita no 7º
N: (<, p₀, 01B) ⊢ (<0, p₂, 1B) ⊢ (<01, p₂, B) ⊢ (<01B, p₂, B) ⊢ ...              ← nunca para
```

As tabelas de δ estão em [`exemplos/exemploComecaComZero.c`](exemplos/exemploComecaComZero.c).

---

## Como o VAR decide

O VAR de Turing (chamado D\* nos comentários do código) põe w em duas fitas e repete as rodadas: **um movimento de M, depois um movimento de N**. Ele para no primeiro sinal, e cada sinal já diz onde w está.

```mermaid
flowchart LR
    I(["w nas duas fitas<br/>M em q₀ · N em p₀"]) --> M["um movimento<br/>de M"]
    M -- "M aceitou" --> A1(["ACEITA<br/>sinal 1"])
    M -- "M parou sem aceitar" --> R2(["REJEITA<br/>sinal 2"])
    M -- "M segue" --> N["um movimento<br/>de N"]
    N -- "N aceitou" --> R3(["REJEITA<br/>sinal 3"])
    N -- "N parou sem aceitar" --> A4(["ACEITA<br/>sinal 4"])
    N -- "N segue:<br/>próxima rodada" --> M
    classDef aceita fill:#2FBF5A,stroke:#1E7A3A,color:#0B1B33
    classDef rejeita fill:#E5484D,stroke:#9B1C20,color:#FFFFFF
    class A1,A4 aceita
    class R2,R3 rejeita
```

| Sinal | Acontece | Conclusão | Resposta |
|---|---|---|---|
| 1 | M aceita | w ∈ L(M) = L | ACEITA |
| 2 | M para sem aceitar | w ∉ L(M) = L | REJEITA |
| 3 | N aceita | w ∈ L(N), então w ∉ L | REJEITA |
| 4 | N para sem aceitar | w ∉ L(N), então w ∈ L | ACEITA |

**Por que sempre para e acerta:**

- **Se w ∈ L**, M aceita w depois de t movimentos, e o t-ésimo movimento de M acontece na rodada t, então o VAR para até a rodada t. O sinal 3 não ocorre, porque N só aceita o complemento. O sinal 2 também não ocorre, porque M é determinística e sua única computação termina aceitando. Restam os sinais 1 e 4, e os dois mandam aceitar.
- **Se w ∉ L**, o mesmo vale com N no lugar de M: o VAR para até a rodada t′ em que N aceita, e só os sinais 2 e 3, que mandam rejeitar, podem ocorrer.

É a ideia do Teorema 7.21 e do Algoritmo 7.13 de Ramos, José Neto e Vega (2009, p. 616): se uma linguagem e o seu complemento são recursivamente enumeráveis, as duas são recursivas. O VAR segue o algoritmo do livro, que simula as duas máquinas alternadamente, e acrescenta os sinais 2 e 4.

> [!TIP]
> Com as M e N do item (a), só aparecem os sinais 1 e 3: N aceita no 1º movimento toda palavra fora de L e nunca para sem aceitar. Os sinais 2 e 4 ficam no código porque podem aparecer com outras máquinas.

O código está em [`nucleo/decisor.c`](nucleo/decisor.c).

---

## Variante par

Na rodada k = 1, 2, …, **M e N recomeçam** sobre w, e cada uma é simulada por até k passos, M primeiro. Se M aceitar, aceita, e N não roda nessa rodada. Se N aceitar, rejeita. Se nenhuma aceitar, passa para a rodada k + 1.

- **Com w = 01:**
  - nas rodadas 1 a 6, ninguém aceita: M ainda não chegou ao passo 7, e N está em loop;
  - na rodada 7, M anda 7 passos e aceita;
  - custo total: 1 + 2 + … + 7 = **28** passos de M, mais 1 + … + 6 = **21** de N, ou seja, **49** passos simulados.
- **Por que sempre decide:**
  - se w ∈ L e M aceita em t passos, ela recomeça igual em toda rodada, então chega ao passo t e aceita na rodada t, e N nunca aceita antes;
  - se w ∉ L, o mesmo vale para N, e a variante rejeita;
  - o que faz funcionar é o limite k crescer.
- **Comparação com a variante ímpar:** com limite fixo de 2^|w| em toda rodada, ela repetiria os mesmos 4 passos para sempre com w = 01, e não decidiria.

O código está em [`nucleo/procedimentos.c`](nucleo/procedimentos.c).

---

## As telas

São três telas, depois de uma abertura de 6 segundos: **Cadeia → Procedimento → Execução**. O resultado aparece na própria tela de execução, e `B` volta para a escolha do procedimento com a mesma cadeia.

```mermaid
flowchart LR
    A([Abertura<br/>6 s]) --> C[Cadeia<br/>monta w]
    C -- "► ou botão do joystick" --> P[Procedimento<br/>D da IA · D′ · VAR · par]
    P -- "A" --> E[Execução<br/>e resultado]
    E -- "B: volta com a mesma w" --> P
    P -- "B" --> C
```

<table>
  <tr>
    <td align="center"><img src="docs/imagens/telas/abertura.png" width="230" alt="Abertura"><br><sub><b>Abertura</b></sub></td>
    <td align="center"><img src="docs/imagens/telas/cadeia.png" width="230" alt="Cadeia"><br><sub><b>Cadeia</b>: A põe 0, B põe 1</sub></td>
    <td align="center"><img src="docs/imagens/telas/procedimento.png" width="230" alt="Procedimento"><br><sub><b>Procedimento</b>: os itens (a), (b), (c) e a variante</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/imagens/telas/dia_fase1.png" width="230" alt="D da IA, fase 1"><br><sub><b>D da IA</b>, fase 1: M até o prazo 2^|w| = 4</sub></td>
    <td align="center"><img src="docs/imagens/telas/dia_loop.png" width="230" alt="D da IA, fase 2"><br><sub><b>D da IA</b>, fase 2: M abandonada, N em loop</sub></td>
    <td align="center"><img src="docs/imagens/telas/dia_sem_resposta.png" width="230" alt="D da IA sem resposta"><br><sub><b>SEM RESPOSTA</b>: D não termina</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/imagens/telas/dprimo_errado.png" width="230" alt="D′ errado"><br><sub><b>D′</b>: rejeita 01, que está em L</sub></td>
    <td align="center"><img src="docs/imagens/telas/var_rodada4.png" width="230" alt="VAR na rodada 4"><br><sub><b>VAR</b>, rodada 4: aqui o prazo da IA estoura</sub></td>
    <td align="center"><img src="docs/imagens/telas/var_aceita_rolado.png" width="230" alt="VAR aceita"><br><sub><b>VAR</b>: aceita na rodada 7</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/imagens/telas/par_reinicio.png" width="230" alt="Variante par, reinício"><br><sub><b>Variante par</b>: recomeça M e N</sub></td>
    <td align="center"><img src="docs/imagens/telas/par_aceita.png" width="230" alt="Variante par aceita"><br><sub><b>Variante par</b>: aceita na rodada 7</sub></td>
    <td align="center"><img src="docs/imagens/telas/var_10_rejeita.png" width="230" alt="VAR rejeita 10"><br><sub><b>VAR</b> com w = 10: rejeita na rodada 1</sub></td>
  </tr>
</table>

<sub>As capturas foram geradas com o próprio código das telas (<code>interface/telas.c</code> e <code>aplicacao.c</code>), compilado no computador com o LVGL 9.2.2 numa tela virtual de 240×320.</sub>

---

## Controles

| Tela | A | B | ◄ | ► | ▲ / ▼ | Botão do joystick |
|---|---|---|---|---|---|---|
| **Cadeia** | põe `0` | põe `1` | apaga o último | escolhe o procedimento | ▼ limpa w | escolhe o procedimento |
| **Procedimento** | executa | volta à cadeia | | executa | escolhe o cartão | executa |
| **Execução** | pausa / continua | volta ao procedimento ¹ | | um passo, quando pausado | velocidade 6 a 9 (80, 50, 25 e 10 ms) | liga / desliga o som |
| **Resultado** | roda de novo | volta ao procedimento, com a mesma w | | | rola o texto | liga / desliga o som |

¹ No D da IA esperando N, o primeiro `B` mostra **SEM RESPOSTA**; o segundo volta ao procedimento.

**O que a placa mostra além da tela:**

- **Matriz 5×5:**
  - na montagem, mostra w, com `0` em vermelho e `1` em verde;
  - na execução, mostra a letra **M** (ciano) ou **N** (magenta) a cada movimento;
  - no fim, mostra ✓ verde ou ✗ vermelho.
- **LED RGB:** azul enquanto roda, verde se aceitar, vermelho se rejeitar.
- **Buzzer:** um tique agudo para M e um grave para N, e uma melodia que sobe (aceita) ou desce (rejeita).

---

## Hardware

Placa [BitDogLab](https://github.com/BitDogLab/BitDogLab) com Raspberry Pi Pico W (RP2040) e uma tela IPS de 2,0" 240×320 (ST7789) no conector de expansão.

| Periférico | Pinos |
|---|---|
| Tela ST7789 (SPI0, 40 MHz) | SCK 18 · MOSI 19 · CS 17 · DC 4 · RST 20 · BLK 9 |
| Botões A e B (ativos em nível baixo) | A 5 · B 6 |
| Joystick | X 27 (ADC1) · Y 26 (ADC0) · botão 22 |
| Buzzer A (PWM) | 21 |
| LED RGB | R 13 · G 11 · B 12 |
| Matriz 5×5 WS2812 (PIO) | 7 |

O mapa completo está em [`pinos.h`](pinos.h).

---

## Como compilar e gravar

**Com o VS Code (recomendado):**

1. Instale o VS Code e a extensão **Raspberry Pi Pico**. Ela baixa o Pico SDK 2.3.1, o toolchain 15_2_Rel1 e o picotool 2.3.1.
2. Clone o repositório e abra a pasta no VS Code:

   ```bash
   git clone https://github.com/marcelo31vasco/Decisor_VAR_de_Turing.git
   ```

3. Clique em **Compile Project**. Na primeira compilação, o CMake baixa o **LVGL 9.2.2** pelo `FetchContent`, por isso é preciso estar com internet.
4. Segure **BOOTSEL**, ligue a placa no USB e arraste `build/Questao5_Decisor_BitDogLab.uf2` para o drive **RPI-RP2**. Outra opção é usar **Run Project** com o picotool.

**Pela linha de comando**, com `PICO_SDK_PATH` configurado:

```bash
cmake -B build -G Ninja
cmake --build build
```

---

## Estrutura do projeto

```text
Decisor_VAR_de_Turing/
├── main.c                    laço principal, sem RTOS
├── aplicacao.c / .h          telas, botões, velocidade, som, LEDs e serial
├── pinos.h                   mapa de pinos da BitDogLab
├── lv_conf.h                 configuração do LVGL
├── CMakeLists.txt            Pico SDK + LVGL 9.2.2 (FetchContent)
├── nucleo/
│   ├── maquinaTuring.c / .h  modelo M = (Q, Σ, Γ, δ, q₀, <, B, F) da aula 40
│   ├── decisor.c / .h        VAR de Turing: intercalação e os 4 sinais
│   └── procedimentos.c / .h  D da IA, D′ e variante par
├── exemplos/                 pares (M, N); a interface usa exemploComecaComZero.c
├── interface/                telas LVGL, cores e fontes com acentos
├── hardware/                 ST7789, botões e joystick, buzzer, matriz WS2812 (PIO), LED RGB
├── testes/testeDecisor.c     testes no computador
└── docs/imagens/             imagens deste README
```

---

## Testes no computador

O núcleo (`nucleo/` e `exemplos/`) não usa nada da placa, então compila e roda no PC:

```bash
gcc -std=c11 -Wall -Wextra -Inucleo -Iexemplos testes/testeDecisor.c \
    nucleo/decisor.c nucleo/procedimentos.c nucleo/maquinaTuring.c exemplos/*.c -o testeDecisor
./testeDecisor
# Todos os testes do decisor passaram.
```

**O que os testes conferem:**

- **D da IA com 01:** limita M a 4 movimentos e segue sem resposta, com N rodando 100 000 movimentos.
- **D′ com 01:** rejeita depois do prazo.
- **Variante par com 01:** aceita na rodada 7, com 28 + 21 = 49 passos.
- **Todas as palavras de até 10 símbolos, nos três pares (M, N):** a variante par e o VAR de Turing sempre terminam e respondem certo.

---

## Monitor serial

Pela USB, a placa imprime cada configuração na notação dos slides, pronta para conferir com o caderno. Saída real do VAR com w = 01:

```text
=== VAR de Turing · w = 01 · Começa com 0 (item a) ===
L = { w | w começa com 0 }
início   M: (<, q₀, 01B)
início   N: (<, p₀, 01B)
rodada 1 M: ⊢ (<0, q₀, 1B)
rodada 1 N: ⊢ (<0, p₂, 1B)
rodada 2 M: ⊢ (<01, q₀, B)
rodada 2 N: ⊢ (<01, p₂, B)
rodada 3 M: ⊢ (<0, q₁, 1B)
rodada 3 N: ⊢ (<01B, p₂, B)
rodada 4: M fez 2^|w| = 4 passos sem aceitar (prazo da IA)
rodada 4 M: ⊢ (<, q₁, 01B)
rodada 4 N: ⊢ (<01BB, p₂, B)
rodada 5 M: ⊢ (ε, q₁, <01B)
rodada 5 N: ⊢ (<01BBB, p₂, B)
rodada 6 M: ⊢ (<, q₂, 01B)
rodada 6 N: ⊢ (<01BBBB, p₂, B)
rodada 7 M: ⊢ (<0, q₃, 1B)
VAR de Turing ACEITA w = 01 na rodada 7 (sinal 1: M chegou a um estado final; w ∈ L(M) = L)
movimentos: M = 7, N = 6
```

---

## Detalhes técnicos

- **Laço único, sem RTOS.** A cada 2 ms, o programa lê os botões, dá o próximo passo da simulação quando chega a hora, atualiza o buzzer e o LVGL.
- **Tela.** É uma ST7789 em SPI0 a 40 MHz, com desenho parcial em faixas de 20 linhas e dois buffers. As telas são criadas uma vez, têm fundo opaco e são trocadas sem animação.
- **Fontes com acentos:**
  - a Montserrat é desenhada pelo Tiny TTF a partir da flash;
  - se faltar uma letra, a reserva é um recorte da DejaVu Sans com ε, δ, ∈, ∉, ⊢ e ⁿ;
  - as células da fita e a resposta usam as fontes embutidas do LVGL, que são mais rápidas.
- **Fiel ao modelo da aula 40.**
  - A fita tem o marcador `<` na posição 0 e brancos `B` à direita.
  - Andar para a esquerda do `<` é fim anormal.
  - As configurações (α, q, β) saem na tela e na serial.
- **Fita do simulador.** Guarda 512 células, e depois delas tudo é `B`. Se uma máquina precisar escrever além disso, a tela mostra **LIMITE DA FITA**: é um limite do simulador, não uma resposta da máquina.
- **Periféricos.** A matriz WS2812 é ligada em zigue-zague e acionada por PIO. O buzzer usa PWM sem bloquear o laço.

---

## Referências

MORAIS, Jefferson Magalhães de. **Máquina de Turing**. [Belém]: UFPA, [2021]. 20 slides. Material didático da disciplina Teoria da Computação.

RAMOS, Marcus Vinícius Midena; JOSÉ NETO, João; VEGA, Ítalo Santiago. **Linguagens formais**: teoria, modelagem e implementação. Porto Alegre: Bookman, 2009. E-book. Teorema 7.21 e Algoritmo 7.13, p. 616.

**Bibliotecas e placa:** [LVGL](https://github.com/lvgl/lvgl) · [Raspberry Pi Pico SDK](https://github.com/raspberrypi/pico-sdk) · [BitDogLab](https://github.com/BitDogLab/BitDogLab)

**Uso de IA:** Para a elaboração deste trabalho, utilizou-se o Gemini Education (versão Plus) como suporte na redação textual e na interpretação dos enunciados das cinco questões propostas. Adicionalmente, empregou-se o assistente Claude Opus 5.5 (Anthropic, 2026) no desenvolvimento do programa para a placa BitDogLab, especificamente na estruturação da lógica e na conversão das telas para a biblioteca LVGL. Ressalta-se, contudo, que todas as questões foram resolvidas priorizando os métodos ensinados pelo professor em sala de aula.

---

## Autor

**Marcelo Vitorino**
Teoria da Computação · PPGCOMP/UFPA · Prof. Jefferson Magalhães de Morais · Prova Lista 03, dezembro de 2026

O código é distribuído sob a [licença MIT](LICENSE). As fontes embutidas mantêm as licenças delas: a Montserrat (SIL Open Font License 1.1), em `interface/fonteMontserrat.c`, e o recorte da DejaVu Sans (licença Bitstream Vera), cujo aviso está no cabeçalho de `interface/fonteSimbolos.c`.
