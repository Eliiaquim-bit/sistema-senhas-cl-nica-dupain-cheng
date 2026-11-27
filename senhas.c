/*
 * Sistema de Gerenciamento de Senhas de Atendimento Clinico
 *
 * Categorias (regras didaticas, nao substituem avaliacao clinica):
 *   U - Urgente      : idade > 80
 *   P - Preferencial : gestante, lactante, necessidade especial, obesidade,
 *                      mulher >= 60 anos, homem >= 65 anos
 *   N - Normal       : demais pacientes
 *
 * Ordem de chamada: U > P > N. Dentro de cada categoria, FIFO.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#define MAX_FILA 500 /* capacidade de espera de cada fila */
#define TAM_CODIGO 8
#define TAM_LINHA 100
#define IDADE_MAXIMA 120
#define PROXIMAS_EXIBIDAS 5
#define IDADE_URGENTE 80 /* urgente se idade > 80 */
#define IDADE_PREF_MULHER 60 /* preferencial se >= 60 */
#define IDADE_PREF_HOMEM 65 /* preferencial se >= 65 */
/* ===================== Tipos ===================== */
typedef enum { NORMAL = 0, PREFERENCIAL = 1, URGENTE = 2 } Categoria;
#define NUM_CATEGORIAS 3
typedef struct {
    char genero; /* F = feminino, M = masculino, O = outro */
    int idade;
    int gestante;
    int lactante;
    int necessidadeEspecial;
    int obesidade;
    Categoria categoria;
    char senha[TAM_CODIGO];
} Paciente;
/* Fila circular: os espacos liberados pelos atendimentos sao reaproveitados. */
typedef struct {
    Paciente itens[MAX_FILA];
    int inicio;
    int quantidade;
} Fila;
typedef struct {
    Fila filas[NUM_CATEGORIAS];
    int contadores[NUM_CATEGORIAS]; /* numeracao independente por categoria */
    Paciente atual; /* paciente em atendimento */
    int emAtendimento; /* 1 se ha paciente em atendimento */
    int totalEmitidas;
    int totalAtendidos;
} Sistema;
/* ===================== Categoria ===================== */
const char *nomeCategoria(Categoria c) {
    switch (c) {
        case URGENTE:      return "URGENTE";
        case PREFERENCIAL: return "PREFERENCIAL";
        default:           return "NORMAL";
    }
}
char prefixoCategoria(Categoria c) {
    switch (c) {
        case URGENTE:      return 'U';
        case PREFERENCIAL: return 'P';
        default:           return 'N';
    }
}
/* ===================== Entrada de dados ===================== */
/* Le uma linha, descarta o excedente e remove espacos das pontas.
 * Retorna 0 em fim de entrada (EOF). */
int lerLinha(const char *mensagem, char *linha, size_t tamanho) {
    size_t len, ini = 0;
    int c;
    printf("%s", mensagem);
    if (fgets(linha, (int)tamanho, stdin) == NULL) {
        return 0;
    }
    len = strlen(linha);
    if (len > 0 && linha[len - 1] == '\n') {
        linha[--len] = '\0';
    } else {
        while ((c = getchar()) != '\n' && c != EOF) { /* descarta resto */ }
    }
    while (len > 0 && isspace((unsigned char)linha[len - 1])) {
        linha[--len] = '\0';
    }
    while (linha[ini] != '\0' && isspace((unsigned char)linha[ini])) {
        ini++;
    }
    if (ini > 0) {
        memmove(linha, linha + ini, len - ini + 1);
    }
    return 1;
}
/* Le inteiro em [minimo, maximo]. Retorna 0 em EOF, 1 em sucesso. */
int lerInteiro(const char *mensagem, int minimo, int maximo, int *valor) {
    char linha[TAM_LINHA], *fim;
    long v;
    while (1) {
        if (!lerLinha(mensagem, linha, sizeof linha)) return 0;
        v = strtol(linha, &fim, 10);
        if (linha[0] != '\0' && *fim == '\0' && v >= minimo && v <= maximo) {
            *valor = (int)v;
            return 1;
        }
        printf("Entrada invalida. Digite um numero entre %d e %d.\n",
               minimo, maximo);
    }
}
/* Le S/N (aceita tambem SIM/NAO). Retorna 0 em EOF, 1 em sucesso. */
int lerSimNao(const char *mensagem, int *resposta) {
    char linha[TAM_LINHA], rotulo[TAM_LINHA];
    int i;
    while (1) {
        snprintf(rotulo, sizeof rotulo, "%s (S/N): ", mensagem);
        if (!lerLinha(rotulo, linha, sizeof linha)) return 0;
        for (i = 0; linha[i] != '\0'; i++) {
            linha[i] = (char)toupper((unsigned char)linha[i]);
        }
        if (strcmp(linha, "S") == 0 || strcmp(linha, "SIM") == 0) {
            *resposta = 1;
            return 1;
        }
        if (strcmp(linha, "N") == 0 || strcmp(linha, "NAO") == 0) {
            *resposta = 0;
            return 1;
        }
        printf("Resposta invalida. Digite S para sim ou N para nao.\n");
    }
}
/* Le o genero (F, M ou O). Retorna 0 em EOF, 1 em sucesso. */
int lerGenero(char *genero) {
    char linha[TAM_LINHA];
    while (1) {
        if (!lerLinha("Genero (F = feminino, M = masculino, O = outro): ",
                      linha, sizeof linha)) return 0;
        if (strlen(linha) == 1) {
            char g = (char)toupper((unsigned char)linha[0]);
            if (g == 'F' || g == 'M' || g == 'O') {
                *genero = g;
                return 1;
            }
        }
        printf("Opcao invalida. Digite F, M ou O.\n");
    }
}
/* ===================== Filas ===================== */
void inicializarFila(Fila *fila) {
    fila->inicio = 0;
    fila->quantidade = 0;
}
int quantidadeNaFila(const Fila *fila) {
    return fila->quantidade;
}
int filaCheia(const Fila *fila) {
    return fila->quantidade >= MAX_FILA;
}
int enfileirar(Fila *fila, const Paciente *paciente) {
    int posicao;
    if (filaCheia(fila)) return 0;
    posicao = (fila->inicio + fila->quantidade) % MAX_FILA;
    fila->itens[posicao] = *paciente;
    fila->quantidade++;
    return 1;
}
/* Remove o primeiro da fila e copia em *saida. Retorna 0 se vazia. */
int desenfileirar(Fila *fila, Paciente *saida) {
    if (fila->quantidade == 0) return 0;
    *saida = fila->itens[fila->inicio];
    fila->inicio = (fila->inicio + 1) % MAX_FILA;
    fila->quantidade--;
    return 1;
}
/* Devolve o i-esimo da fila (0 = primeiro) sem remover. */
const Paciente *itemDaFila(const Fila *fila, int i) {
    return &fila->itens[(fila->inicio + i) % MAX_FILA];
}
void inicializarSistema(Sistema *s) {
    int c;
    memset(s, 0, sizeof *s);
    for (c = 0; c < NUM_CATEGORIAS; c++) {
        inicializarFila(&s->filas[c]);
    }
}
int totalEmEspera(const Sistema *s) {
    int c, total = 0;
    for (c = 0; c < NUM_CATEGORIAS; c++) {
        total += quantidadeNaFila(&s->filas[c]);
    }
    return total;
}
/* Categoria cuja fila sera chamada agora (U > P > N). -1 se todas vazias. */
int categoriaDaVez(const Sistema *s) {
    int c;
    for (c = URGENTE; c >= NORMAL; c--) {
        if (quantidadeNaFila(&s->filas[c]) > 0) return c;
    }
    return -1;
}
/* ===================== Classificacao e senha ===================== */
Categoria classificarPaciente(const Paciente *p) {
    if (p->idade > IDADE_URGENTE) {
        return URGENTE;
    }
    if (p->gestante || p->lactante || p->necessidadeEspecial ||
        p->obesidade ||
        (p->genero == 'F' && p->idade >= IDADE_PREF_MULHER) ||
        (p->genero == 'M' && p->idade >= IDADE_PREF_HOMEM)) {
        return PREFERENCIAL;
    }
    return NORMAL;
}
/* Gera a senha com numeracao independente por categoria. */
void gerarSenha(Sistema *s, Paciente *p) {
    s->contadores[p->categoria]++;
    snprintf(p->senha, TAM_CODIGO, "%c%03d",
             prefixoCategoria(p->categoria),
             s->contadores[p->categoria] % 1000);
}
/* ===================== Cadastro ===================== */
/* Le os dados do paciente. Retorna 0 se a entrada acabar no meio. */
int lerDadosPaciente(Paciente *p) {
    memset(p, 0, sizeof *p);
    if (!lerGenero(&p->genero)) return 0;
    if (!lerInteiro("Idade: ", 0, IDADE_MAXIMA, &p->idade)) return 0;
    if (p->genero == 'F') {
        if (!lerSimNao("A paciente esta gestante?", &p->gestante)) return 0;
        if (!lerSimNao("A paciente e lactante?", &p->lactante)) return 0;
    }
    if (!lerSimNao("Possui necessidade especial?",
                   &p->necessidadeEspecial)) return 0;
    if (!lerSimNao("Possui condicao de obesidade?", &p->obesidade)) return 0;
    return 1;
}
/* Classifica, gera a senha e insere na fila. Retorna 0 se a fila estiver cheia. */
int registrarSenha(Sistema *s, Paciente *p) {
    p->categoria = classificarPaciente(p);
    if (filaCheia(&s->filas[p->categoria])) {
        return 0; /* nao consome numero de senha */
    }
    gerarSenha(s, p);
    enfileirar(&s->filas[p->categoria], p);
    s->totalEmitidas++;
    return 1;
}
void imprimirSenhaEmitida(const Paciente *p) {
    printf("\nPaciente cadastrado com sucesso!\n");
    printf("Senha gerada: %s\n", p->senha);
    printf("Categoria: %s\n", nomeCategoria(p->categoria));
}
/* Retorna 0 se a entrada acabou durante o cadastro (nada e registrado). */
int cadastrarPaciente(Sistema *s) {
    Paciente novo;
    printf("\n===== CADASTRO DE PACIENTE =====\n");
    if (!lerDadosPaciente(&novo)) {
        printf("\nCadastro cancelado: entrada encerrada.\n");
        return 0;
    }
    if (registrarSenha(s, &novo)) {
        imprimirSenhaEmitida(&novo);
    } else {
        printf("\nFila %s cheia (%d). Nao foi possivel emitir a senha.\n",
               nomeCategoria(novo.categoria), MAX_FILA);
    }
    return 1;
}
/* ===================== Atendimento ===================== */
void consultarProximaSenha(const Sistema *s) {
    int c = categoriaDaVez(s);
    printf("\n===== PROXIMA SENHA =====\n");
    if (c < 0) {
        printf("Nao ha pacientes aguardando.\n");
        return;
    }
    printf("Proxima senha: %s (%s)\n",
           itemDaFila(&s->filas[c], 0)->senha, nomeCategoria((Categoria)c));
}
void chamarPaciente(Sistema *s) {
    int c;
    if (s->emAtendimento) {
        printf("\nJa existe um paciente em atendimento (%s).\n", s->atual.senha);
        printf("Finalize esse atendimento antes de chamar outro.\n");
        return;
    }
    c = categoriaDaVez(s);
    if (c < 0) {
        printf("\nNao ha pacientes aguardando para chamada.\n");
        return;
    }
    desenfileirar(&s->filas[c], &s->atual);
    s->emAtendimento = 1;
    printf("\n===== CHAMADA REALIZADA =====\n");
    printf("Senha chamada: %s\n", s->atual.senha);
    printf("Categoria: %s\n", nomeCategoria(s->atual.categoria));
}
/* A senha finalizada nao retorna para a fila. */
void finalizarAtendimento(Sistema *s) {
    if (!s->emAtendimento) {
        printf("\nNao existe atendimento em andamento.\n");
        return;
    }
    printf("\nAtendimento da senha %s finalizado.\n", s->atual.senha);
    s->emAtendimento = 0;
    s->totalAtendidos++;
}
/* ===================== Painel ===================== */
void mostrarProximasSenhas(const Sistema *s) {
    int c, i, mostradas = 0;
    printf("Proximas senhas (ordem de chamada): ");
    for (c = URGENTE; c >= NORMAL; c--) {
        for (i = 0; i < quantidadeNaFila(&s->filas[c]); i++) {
            if (mostradas >= PROXIMAS_EXIBIDAS) break;
            printf("%s ", itemDaFila(&s->filas[c], i)->senha);
            mostradas++;
        }
    }
    if (mostradas == 0) {
        printf("(nenhuma)");
    } else if (totalEmEspera(s) > mostradas) {
        printf("...");
    }
    printf("\n");
}
void mostrarQuantidadeEspera(const Sistema *s) {
    printf("Aguardando - Urgentes: %d | Preferenciais: %d | Normais: %d | Total: %d\n",
           quantidadeNaFila(&s->filas[URGENTE]),
           quantidadeNaFila(&s->filas[PREFERENCIAL]),
           quantidadeNaFila(&s->filas[NORMAL]),
           totalEmEspera(s));
}
void mostrarPainel(const Sistema *s) {
    printf("\n========== PAINEL DA CLINICA ==========\n");
    if (s->emAtendimento) {
        printf("Senha em atendimento: %s (%s)\n",
               s->atual.senha, nomeCategoria(s->atual.categoria));
    } else {
        printf("Senha em atendimento: nenhuma\n");
    }
    mostrarProximasSenhas(s);
    mostrarQuantidadeEspera(s);
    printf("Atendimentos concluidos: %d\n", s->totalAtendidos);
    printf("=======================================\n");
}
/* ===================== Interface ===================== */
void mostrarMenu(void) {
    printf("\n========== SISTEMA DE ATENDIMENTO ==========\n");
    printf("1 - Cadastrar paciente\n");
    printf("2 - Consultar proxima senha\n");
    printf("3 - Chamar proximo paciente\n");
    printf("4 - Finalizar atendimento\n");
    printf("5 - Exibir painel de chamadas\n");
    printf("6 - Mostrar quantidade em espera\n");
    printf("0 - Sair\n");
}
void encerrarSistema(const Sistema *s) {
    if (s->emAtendimento) {
        printf("\nAviso: existe um atendimento em andamento (%s).\n",
               s->atual.senha);
    }
    printf("Senhas emitidas: %d | Atendimentos concluidos: %d | Em espera: %d\n",
           s->totalEmitidas, s->totalAtendidos, totalEmEspera(s));
    printf("Sistema encerrado. Ate logo!\n");
}
int main(void) {
    static Sistema sistema; /* static: estrutura grande, fora da pilha */
    int opcao;
    inicializarSistema(&sistema);
    printf("Bem-vindo ao Sistema de Gerenciamento de Senhas da Clinica!\n");
    do {
        mostrarMenu();
        if (!lerInteiro("Escolha uma opcao: ", 0, 6, &opcao)) {
            printf("\nEntrada encerrada.\n");
            opcao = 0;
        }
        switch (opcao) {
            case 1: cadastrarPaciente(&sistema); break;
            case 2: consultarProximaSenha(&sistema); break;
            case 3: chamarPaciente(&sistema); break;
            case 4: finalizarAtendimento(&sistema); break;
            case 5: mostrarPainel(&sistema); break;
            case 6:
                printf("\n===== PACIENTES EM ESPERA =====\n");
                mostrarQuantidadeEspera(&sistema);
                break;
            case 0: encerrarSistema(&sistema); break;
            default: printf("Opcao invalida.\n");
        }
    } while (opcao != 0);
    return 0;
}
