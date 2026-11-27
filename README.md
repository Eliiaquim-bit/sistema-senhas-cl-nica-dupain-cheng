# Sistema de Gerenciamento de Senhas – Clínica de Especialidades

Programa em **C (C99)** que cadastra pacientes, classifica-os automaticamente em três
categorias, emite senhas sequenciais e controla a ordem de chamada e de atendimento.

> As categorias e faixas etárias são **regras didáticas** desta atividade. Não reproduzem
> a legislação de atendimento prioritário e não substituem a avaliação clínica de risco.

## Compilar e executar

```bash
make            # gcc -std=c99 -Wall -Wextra -pedantic -o senhas src/senhas.c
./senhas        # uso interativo
make test       # roda os exemplos e compara com as saídas esperadas
```

## Depuração com gdb

```bash
make debug
gdb ./senhas_debug
(gdb) break chamarPaciente
(gdb) run < exemplos/entrada1_fluxo.txt
(gdb) next
(gdb) print s->atual.categoria   # URGENTE
(gdb) print s->filas[URGENTE].quantidade
```

## Regras de classificação

| Código | Categoria    | Condição                                                                                       |
|--------|--------------|------------------------------------------------------------------------------------------------|
| `U001` | Urgente      | Idade **superior a 80** anos                                                                   |
| `P001` | Preferencial | Gestante, lactante, necessidade especial, obesidade, mulher ≥ 60 anos ou homem ≥ 65 anos       |
| `N001` | Normal       | Nenhuma das condições acima                                                                    |

- Numeração **independente** por categoria (`N001, N002…`, `P001…`, `U001…`).
- Ordem de chamada: **Urgente → Preferencial → Normal**; dentro de cada categoria, **FIFO**.
- Quem cumpre critérios de mais de uma categoria entra na de maior precedência.
- Senha finalizada **nunca** retorna à fila.

### Decisões de projeto
- **Gênero `O` (outro):** além de `F` e `M`, o cadastro aceita `O`. Para `O` não valem as
  regras de idade preferencial (60/65 anos) nem as perguntas de gestante/lactante; só
  necessidade especial, obesidade e idade > 80.
- **Gestante e lactante** só são perguntadas quando o gênero é `F`.
- **Capacidade:** cada fila comporta 500 pacientes **simultaneamente em espera**
  (fila circular, espaços de quem já foi chamado são reaproveitados).
- Só é possível chamar um novo paciente depois de **finalizar** o atendimento atual.
- Respostas S/N também aceitam `SIM`/`NAO`; idade válida: 0 a 120.

## Menu

| Opção | Ação                                              |
|-------|---------------------------------------------------|
| 1     | Cadastrar paciente (classifica e emite a senha)   |
| 2     | Consultar próxima senha                           |
| 3     | Chamar próximo paciente                           |
| 4     | Finalizar atendimento                             |
| 5     | Exibir painel de chamadas                         |
| 6     | Mostrar quantidade em espera                      |
| 0     | Sair                                              |

## Painel

```
========== PAINEL DA CLINICA ==========
Senha em atendimento: U001 (URGENTE)
Proximas senhas (ordem de chamada): P001 P002 N001 N002
Aguardando - Urgentes: 0 | Preferenciais: 2 | Normais: 2 | Total: 4
Atendimentos concluidos: 0
=======================================
```
Mostra até 5 próximas senhas, já na ordem real de chamada.

## Estrutura

```
src/senhas.c   Makefile   README.md   .gitignore
exemplos/      entrada*.txt (entradas)   saida*.txt (saídas esperadas)
```

## Modularização

| Módulo               | Funções                                                                             |
|----------------------|--------------------------------------------------------------------------------------|
| Entrada/validação    | `lerLinha`, `lerInteiro`, `lerSimNao`, `lerGenero`                                   |
| Cadastro             | `cadastrarPaciente`, `lerDadosPaciente`, `registrarSenha`, `imprimirSenhaEmitida`    |
| Classificação        | `classificarPaciente`, `nomeCategoria`, `prefixoCategoria`                           |
| Geração de senhas    | `gerarSenha`                                                                        |
| Filas                | `inicializarFila`, `enfileirar`, `desenfileirar`, `itemDaFila`, `quantidadeNaFila`, `categoriaDaVez` |
| Atendimento          | `consultarProximaSenha`, `chamarPaciente`, `finalizarAtendimento`                    |
| Painel               | `mostrarPainel`, `mostrarProximasSenhas`, `mostrarQuantidadeEspera`                  |
| Interface            | `mostrarMenu`, `encerrarSistema`, `main` (apenas orquestra o menu)                   |

Estruturas: `Paciente`, `Fila` (circular), `Sistema` (3 filas, contadores por categoria,
paciente atual e totais), `Categoria` (enum). Sem variáveis globais.

## Exemplos demonstrativos

**`exemplos/entrada1_fluxo.txt`** – emite 5 senhas e atende todas:

| Paciente              | Senha  |
|-----------------------|--------|
| Homem, 30 anos        | `N001` |
| Mulher, 28, gestante  | `P001` |
| Homem, 85 anos        | `U001` |
| Mulher, 62 anos       | `P002` |
| Homem, 25 anos        | `N002` |

Ordem de chamada obtida: **U001 → P001 → P002 → N001 → N002**.

**`exemplos/entrada2_limites.txt`** – valores de fronteira de idade.
**`exemplos/entrada3_validacao.txt`** – entradas inválidas, chamada com fila vazia,
chamada sem finalizar o atendimento atual e fim de entrada no meio de um cadastro.

## Casos de teste (todos verificados)

| # | Entrada                              | Esperado                                    | Resultado |
|---|--------------------------------------|---------------------------------------------|-----------|
| 1 | Homem, 30, sem condições             | `N001`                                      | ✅ |
| 2 | Mulher, 28, gestante                 | `P`                                         | ✅ |
| 3 | Homem 64 / Homem 65                  | Normal / Preferencial                       | ✅ |
| 4 | Mulher 59 / Mulher 60                | Normal / Preferencial                       | ✅ |
| 5 | Homem 80 / Homem 81                  | Preferencial (≥65) / Urgente                | ✅ |
| 6 | Gênero `O`, 30, sem / com obesidade  | Normal / Preferencial                       | ✅ |
| 7 | Chamadas com as três filas           | U → P → N, FIFO em cada categoria           | ✅ |
| 8 | Chamar sem finalizar o anterior      | Bloqueado com mensagem                      | ✅ |
| 9 | Chamar / finalizar com nada a fazer  | Mensagem informativa                        | ✅ |
| 10| Opção `99`, `abc`, gênero `X`, idade `200`/`-1`, `talvez` | Rejeitados, repergunta | ✅ |
| 11| Fim da entrada no meio do cadastro   | Cadastro cancelado, nenhuma senha emitida   | ✅ |
