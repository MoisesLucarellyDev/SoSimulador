#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

// Definindo os estados possíveis de um processo para facilitar a leitura
typedef enum { 
    PRONTO, 
    NA_CPU, 
    NO_DISCO, 
    FINALIZADO 
} Estado;

// Estrutura principal do Processo
typedef struct {
    int id;                     // Identificador do processo (Ex: 1 para P1)
    
    // Tempos necessários definidos pelo usuário
    int tempo_cpu_necessario;   // Tempo que precisa na CPU por rodada
    int tempo_disco_necessario; // Tempo que precisa no disco por rodada
    int rodadas_totais;         // Quantas rodadas ele precisa fazer no total
    
    // Controles de execução (o que vai mudar durante a simulação)
    int tempo_cpu_executado;    // Quanto tempo já rodou na CPU na rodada atual
    int tempo_disco_executado;  // Quanto tempo já rodou no disco na rodada atual
    int rodadas_concluidas;     // Quantas rodadas completas ele já fez
    Estado estado;              // Estado atual (Pronto, CPU, Disco, Finalizado)
    
    // Métricas para a saída final
    int tempo_espera;           // Tempo total gasto na fila de prontos
    int tempo_resposta;         // Instante em que entrou na CPU pela 1ª vez
    bool ja_entrou_cpu;         // Flag para saber se já calculamos o tempo de resposta
} Processo;

// Estrutura para representar a Fila Circular (FIFO)
typedef struct {
    Processo** processos; // Array de ponteiros para os processos
    int capacidade;       // Tamanho máximo da fila
    int inicio;           // Índice do primeiro elemento
    int fim;              // Índice do último elemento
    int tamanho;          // Quantidade atual de processos na fila
} Fila;

// 1. Função para inicializar a fila na memória
Fila* criarFila(int capacidade) {
    Fila* f = (Fila*)malloc(sizeof(Fila));
    f->capacidade = capacidade;
    f->inicio = 0;
    f->fim = -1;
    f->tamanho = 0;
    f->processos = (Processo**)malloc(capacidade * sizeof(Processo*));
    return f;
}

// 2. Função para verificar se a fila está vazia
bool filaVazia(Fila* f) {
    return (f->tamanho == 0);
}

// 3. Função para INSERIR um processo no final da fila
void enfileirar(Fila* f, Processo* p) {
    if (f->tamanho == f->capacidade) {
        printf("Erro: Fila cheia!\n");
        return;
    }
    // O operador % (módulo) é o segredo para fazer a fila ser "circular"
    f->fim = (f->fim + 1) % f->capacidade; 
    f->processos[f->fim] = p;
    f->tamanho++;
}

// 4. Função para REMOVER o processo do início da fila (para ir para a CPU/Disco)
Processo* desenfileirar(Fila* f) {
    if (filaVazia(f)) {
        return NULL;
    }
    Processo* p = f->processos[f->inicio];
    f->inicio = (f->inicio + 1) % f->capacidade;
    f->tamanho--;
    return p;

}

void executarSimulacao(Processo processos[], int num_processos, int quantum, int tempo_total) {
    Fila* fila_prontos = criarFila(num_processos);
    Fila* fila_disco = criarFila(num_processos);
    
    // Todos os processos começam na fila de prontos no tempo 0
    for(int i = 0; i < num_processos; i++) {
        enfileirar(fila_prontos, &processos[i]);
    }

    Processo* processo_na_cpu = NULL;
    Processo* processo_no_disco = NULL;
    
    int tempo_uso_cpu_atual = 0; // Conta o uso do quantum
    int tempo_uso_disco_atual = 0;

    // O RELÓGIO DO SISTEMA
    for (int tempo = 0; tempo < tempo_total; tempo++) {
        
        // ---------------------------------------------------------
        // FASE 1: GERENCIAR O DISCO (E/S)
        // ---------------------------------------------------------
        if (processo_no_disco != NULL) {
            processo_no_disco->tempo_disco_executado++;
            tempo_uso_disco_atual++;
            
            // Se terminou o tempo de disco necessário nesta rodada
            if (tempo_uso_disco_atual == processo_no_disco->tempo_disco_necessario) {
                processo_no_disco->rodadas_concluidas++;
                
                // Se ainda tem rodadas para fazer, volta para a fila de Prontos (CPU)
                if (processo_no_disco->rodadas_concluidas < processo_no_disco->rodadas_totais) {
                    processo_no_disco->tempo_cpu_executado = 0; // Zera para a próxima rodada
                    processo_no_disco->tempo_disco_executado = 0;
                    processo_no_disco->estado = PRONTO;
                    enfileirar(fila_prontos, processo_no_disco);
                } else {
                    processo_no_disco->estado = FINALIZADO;
                }
                processo_no_disco = NULL; // Libera o disco
            }
        }

        // Se o disco estiver livre, pega o próximo da fila de bloqueados
        if (processo_no_disco == NULL && !filaVazia(fila_disco)) {
            processo_no_disco = desenfileirar(fila_disco);
            processo_no_disco->estado = NO_DISCO;
            tempo_uso_disco_atual = processo_no_disco->tempo_disco_executado; // Retoma de onde parou (se aplicável)
        }

        // ---------------------------------------------------------
        // FASE 2: GERENCIAR A CPU (ROUND-ROBIN)
        // ---------------------------------------------------------
        if (processo_na_cpu != NULL) {
            processo_na_cpu->tempo_cpu_executado++;
            tempo_uso_cpu_atual++;
            
            // Caso A: O processo terminou sua execução na CPU antes ou exatamente no Quantum
            if (processo_na_cpu->tempo_cpu_executado == processo_na_cpu->tempo_cpu_necessario) {
                processo_na_cpu->estado = NO_DISCO;
                enfileirar(fila_disco, processo_na_cpu); // Vai para a fila do disco
                processo_na_cpu = NULL; // Libera a CPU
            } 
            // Caso B: O Quantum estourou, mas o processo ainda precisa de CPU (Preempção)
            else if (tempo_uso_cpu_atual == quantum) {
                processo_na_cpu->estado = PRONTO;
                enfileirar(fila_prontos, processo_na_cpu); // Volta para o final da fila de prontos
                processo_na_cpu = NULL; // Libera a CPU
            }
        }

        // Se a CPU estiver livre, pega o próximo da fila de prontos
        if (processo_na_cpu == NULL && !filaVazia(fila_prontos)) {
            processo_na_cpu = desenfileirar(fila_prontos);
            processo_na_cpu->estado = NA_CPU;
            tempo_uso_cpu_atual = 0; // Zera o contador do Quantum para o novo processo
            
            // Registra o tempo de resposta se for a primeira vez na CPU
            if (!processo_na_cpu->ja_entrou_cpu) {
                processo_na_cpu->tempo_resposta = tempo;
                processo_na_cpu->ja_entrou_cpu = true;
            }
        }

        // ---------------------------------------------------------
        // FASE 3: ATUALIZAR MÉTRICAS (TEMPO DE ESPERA)
        // ---------------------------------------------------------
        // Todo processo que está na fila de prontos está esperando
        for (int i = 0; i < fila_prontos->tamanho; i++) {
            // Um pequeno truque para varrer a fila circular sem retirá-los
            int index = (fila_prontos->inicio + i) % fila_prontos->capacidade;
            fila_prontos->processos[index]->tempo_espera++;
        }

        // IMPRESSÃO DA LINHA DO TEMPO (Coloque no final do 'for' do relógio)
            printf("T=%03d | CPU: ", tempo);
            if (processo_na_cpu != NULL) printf("P%d ", processo_na_cpu->id);
            else printf("---");

            printf(" | DISCO: ");
            if (processo_no_disco != NULL) printf("P%d ", processo_no_disco->id);
            else printf("---");
        
            printf("\n");
    }
}

int main() {
    int num_processos, quantum, tempo_total;

    // 1. Coletando os parâmetros gerais
    printf("--- SIMULADOR ROUND-ROBIN COM E/S ---\n");
    printf("Digite a quantidade de processos (N): ");
    scanf("%d", &num_processos);

    // Alocando o array de processos dinamicamente
    Processo* processos = (Processo*)malloc(num_processos * sizeof(Processo));

    // 2. Coletando os dados de cada processo
    for (int i = 0; i < num_processos; i++) {
        processos[i].id = i + 1; // IDs começam em 1 (P1, P2...)
        printf("\nConfigurando o Processo P%d:\n", processos[i].id);
        
        printf("Tempo de CPU (por rodada): ");
        scanf("%d", &processos[i].tempo_cpu_necessario);
        
        printf("Tempo de Disco (por rodada): ");
        scanf("%d", &processos[i].tempo_disco_necessario);
        
        printf("Quantidade de rodadas: ");
        scanf("%d", &processos[i].rodadas_totais);

        // Inicializando as variáveis de controle com zero
        processos[i].tempo_cpu_executado = 0;
        processos[i].tempo_disco_executado = 0;
        processos[i].rodadas_concluidas = 0;
        processos[i].estado = PRONTO;
        processos[i].tempo_espera = 0;
        processos[i].tempo_resposta = -1; 
        processos[i].ja_entrou_cpu = false;
    }

    printf("\nDigite o quantum da CPU: ");
    scanf("%d", &quantum);
    
    printf("Digite o tempo total de simulacao: ");
    scanf("%d", &tempo_total);

    // 3. Rodando a simulação
    printf("\n--- INICIANDO SIMULACAO ---\n");
    printf("Tempo | CPU       | DISCO\n");
    printf("----------------------------------\n");
    
    // NOTA: Para imprimir a linha do tempo, você pode adicionar um printf
    // no final do laço 'for' da função executarSimulacao() parecida com esta:
    // printf("T=%02d  | %s | %s\n", tempo, 
    //        processo_na_cpu ? "PX" : "Livre", 
    //        processo_no_disco ? "PX" : "Livre");
    
    executarSimulacao(processos, num_processos, quantum, tempo_total);

    // 4. Calculando as Saídas Esperadas
    int processos_finalizados = 0;
    int soma_tempo_espera = 0;
    int tempo_cpu_ocupada = 0; // Você pode calcular isso varrendo os processos

    printf("\n--- RESULTADOS FINAIS ---\n");
    for (int i = 0; i < num_processos; i++) {
        if (processos[i].estado == FINALIZADO) {
            processos_finalizados++;
        }
        soma_tempo_espera += processos[i].tempo_espera;
        
        // O tempo que a CPU trabalhou para esse processo
        tempo_cpu_ocupada += (processos[i].rodadas_concluidas * processos[i].tempo_cpu_necessario);
        tempo_cpu_ocupada += processos[i].tempo_cpu_executado; 

        printf("Processo P%d:\n", processos[i].id);
        printf("  - Tempo de Espera: %d\n", processos[i].tempo_espera);
        printf("  - Tempo de Resposta: %d\n", processos[i].tempo_resposta);
        printf("  - Status: %s\n", processos[i].estado == FINALIZADO ? "Finalizado" : "Incompleto");
    }

    // Cálculos Finais
    float uso_cpu_percentual = ((float)tempo_cpu_ocupada / tempo_total) * 100;
    float tempo_medio_espera = (float)soma_tempo_espera / num_processos;

    printf("\n--- ESTATISTICAS GERAIS ---\n");
    printf("Quantidade de processos finalizados: %d de %d\n", processos_finalizados, num_processos);
    printf("Tempo medio de espera: %.2f unidades de tempo\n", tempo_medio_espera);
    printf("Uso da CPU (%%): %.2f%%\n", uso_cpu_percentual);

    // Liberando a memória (boa prática em C)
    free(processos);

    return 0;
}