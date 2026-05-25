#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

// Definição dos Algoritmos Suportados
typedef enum {
    ROUND_ROBIN = 1,
    FCFS,
    SJF,
    PRIORIDADE,
    MULTINIVEL
} Algoritmo;

typedef enum { 
    PRONTO, 
    NA_CPU, 
    NO_DISCO, 
    FINALIZADO 
} Estado;

typedef struct {
    int id;                     
    int tempo_cpu_necessario;   
    int tempo_disco_necessario; 
    int rodadas_totais;         
    
    // Novos atributos para os novos escalonadores
    int prioridade;             // Usado no escalonamento por PRIORIDADE (menor valor = maior prioridade)
    int nivel_fila;             // Usado no MULTINIVEL (1 = Alta/RR, 2 = Baixa/FCFS)
    
    int tempo_cpu_executado;    
    int tempo_disco_executado;  
    int rodadas_concluidas;     
    Estado estado;              
    
    int tempo_espera;           
    int tempo_resposta;         
    bool ja_entrou_cpu;         
} Processo;

typedef struct {
    Processo** processos;
    int capacidade;       
    int inicio;           
    int fim;              
    int tamanho;          
} Fila;

Fila* criarFila(int capacidade) {
    Fila* f = (Fila*)malloc(sizeof(Fila));
    f->capacidade = capacidade;
    f->inicio = 0;
    f->fim = -1;
    f->tamanho = 0;
    f->processos = (Processo**)malloc(capacidade * sizeof(Processo*));
    return f;
}

bool filaVazia(Fila* f) {
    return (f->tamanho == 0);
}

void enfileirar(Fila* f, Processo* p) {
    if (f->tamanho == f->capacidade) {
        printf("Erro: Fila cheia!\n");
        return;
    }
    f->fim = (f->fim + 1) % f->capacidade; 
    f->processos[f->fim] = p;
    f->tamanho++;
}

Processo* desenfileirar(Fila* f) {
    if (filaVazia(f)) return NULL;
    Processo* p = f->processos[f->inicio];
    f->inicio = (f->inicio + 1) % f->capacidade;
    f->tamanho--;
    return p;
}

// Função auxiliar para ordenar a fila para SJF e Prioridade
void ordenarFila(Fila* f, Algoritmo alg) {
    if (f->tamanho <= 1) return;
    
    // Bubble sort simples adaptado para a fila circular
    for (int i = 0; i < f->tamanho - 1; i++) {
        for (int j = 0; j < f->tamanho - i - 1; j++) {
            int idx1 = (f->inicio + j) % f->capacidade;
            int idx2 = (f->inicio + j + 1) % f->capacidade;
            
            bool deve_trocar = false;
            if (alg == SJF) {
                // Menor job (tempo de CPU) primeiro
                if (f->processos[idx1]->tempo_cpu_necessario > f->processos[idx2]->tempo_cpu_necessario) {
                    deve_trocar = true;
                }
            } else if (alg == PRIORIDADE) {
                // Menor número de prioridade = mais alta
                if (f->processos[idx1]->prioridade > f->processos[idx2]->prioridade) {
                    deve_trocar = true;
                }
            }
            
            if (deve_trocar) {
                Processo* temp = f->processos[idx1];
                f->processos[idx1] = f->processos[idx2];
                f->processos[idx2] = temp;
            }
        }
    }
}

void executarSimulacao(Processo processos[], int num_processos, int quantum, int tempo_total, Algoritmo alg) {
    Fila* fila_prontos = criarFila(num_processos);       // Fila Principal (Ou Nível 1)
    Fila* fila_prontos_q2 = criarFila(num_processos);    // Fila Nível 2 (Apenas para Multinível)
    Fila* fila_disco = criarFila(num_processos);
    
    for(int i = 0; i < num_processos; i++) {
        if (alg == MULTINIVEL && processos[i].nivel_fila == 2) {
            enfileirar(fila_prontos_q2, &processos[i]);
        } else {
            enfileirar(fila_prontos, &processos[i]);
        }
    }

    Processo* processo_na_cpu = NULL;
    Processo* processo_no_disco = NULL;
    
    int tempo_uso_cpu_atual = 0; 
    int tempo_uso_disco_atual = 0;

    for (int tempo = 0; tempo < tempo_total; tempo++) {
        
        // --- FASE 1: GERENCIAR O DISCO (E/S) ---
        if (processo_no_disco != NULL) {
            processo_no_disco->tempo_disco_executado++;
            tempo_uso_disco_atual++;
            
            if (tempo_uso_disco_atual == processo_no_disco->tempo_disco_necessario) {
                processo_no_disco->rodadas_concluidas++;
                
                if (processo_no_disco->rodadas_concluidas < processo_no_disco->rodadas_totais) {
                    processo_no_disco->tempo_cpu_executado = 0; 
                    processo_no_disco->tempo_disco_executado = 0;
                    processo_no_disco->estado = PRONTO;
                    
                    // Retorna para a fila correta
                    if (alg == MULTINIVEL && processo_no_disco->nivel_fila == 2) {
                        enfileirar(fila_prontos_q2, processo_no_disco);
                    } else {
                        enfileirar(fila_prontos, processo_no_disco);
                    }
                } else {
                    processo_no_disco->estado = FINALIZADO;
                }
                processo_no_disco = NULL; 
            }
        }

        if (processo_no_disco == NULL && !filaVazia(fila_disco)) {
            processo_no_disco = desenfileirar(fila_disco);
            processo_no_disco->estado = NO_DISCO;
            tempo_uso_disco_atual = processo_no_disco->tempo_disco_executado;
        }

        // --- FASE 2: GERENCIAR A CPU ---
        if (processo_na_cpu != NULL) {
            processo_na_cpu->tempo_cpu_executado++;
            tempo_uso_cpu_atual++;
            
            bool cpu_terminou = (processo_na_cpu->tempo_cpu_executado == processo_na_cpu->tempo_cpu_necessario);
            
            // Regra de preempção: Ocorre no RR ou no Multinível (se estiver na fila 1 de RR)
            bool preempcao_quantum = false;
            if ((alg == ROUND_ROBIN) || (alg == MULTINIVEL && processo_na_cpu->nivel_fila == 1)) {
                if (tempo_uso_cpu_atual == quantum && !cpu_terminou) {
                    preempcao_quantum = true;
                }
            }

            if (cpu_terminou) {
                processo_na_cpu->estado = NO_DISCO;
                enfileirar(fila_disco, processo_na_cpu); 
                processo_na_cpu = NULL; 
            } 
            else if (preempcao_quantum) {
                processo_na_cpu->estado = PRONTO;
                if (alg == MULTINIVEL && processo_na_cpu->nivel_fila == 2) {
                    enfileirar(fila_prontos_q2, processo_na_cpu);
                } else {
                    enfileirar(fila_prontos, processo_na_cpu);
                }
                processo_na_cpu = NULL; 
            }
        }

        if (processo_na_cpu == NULL) {
            // Se for SJF ou PRIORIDADE, ordenamos a fila antes de pegar o próximo
            if (alg == SJF || alg == PRIORIDADE) {
                ordenarFila(fila_prontos, alg);
            }

            // Lógica de seleção (Multinível vs Normal)
            if (!filaVazia(fila_prontos)) {
                processo_na_cpu = desenfileirar(fila_prontos);
            } else if (alg == MULTINIVEL && !filaVazia(fila_prontos_q2)) {
                processo_na_cpu = desenfileirar(fila_prontos_q2);
            }

            if (processo_na_cpu != NULL) {
                processo_na_cpu->estado = NA_CPU;
                tempo_uso_cpu_atual = 0; 
                
                if (!processo_na_cpu->ja_entrou_cpu) {
                    processo_na_cpu->tempo_resposta = tempo;
                    processo_na_cpu->ja_entrou_cpu = true;
                }
            }
        }

        // --- FASE 3: ATUALIZAR MÉTRICAS ---
        for (int i = 0; i < fila_prontos->tamanho; i++) {
            int index = (fila_prontos->inicio + i) % fila_prontos->capacidade;
            fila_prontos->processos[index]->tempo_espera++;
        }
        if (alg == MULTINIVEL) {
            for (int i = 0; i < fila_prontos_q2->tamanho; i++) {
                int index = (fila_prontos_q2->inicio + i) % fila_prontos_q2->capacidade;
                fila_prontos_q2->processos[index]->tempo_espera++;
            }
        }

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
    int num_processos, quantum = 0, tempo_total, escolha_alg;
    Algoritmo alg_escolhido;

    printf("--- SIMULADOR DE ESCALONAMENTO ---\n");
    printf("Escolha o Algoritmo:\n");
    printf("1 - Round-Robin\n");
    printf("2 - FCFS (Primeiro a Chegar, Primeiro a Sair)\n");
    printf("3 - SJF (Menor Job Primeiro - Nao Preemptivo)\n");
    printf("4 - Prioridade (Nao Preemptivo)\n");
    printf("5 - Filas Multiniveis (Q1: RR, Q2: FCFS)\n");
    printf("Opcao: ");
    scanf("%d", &escolha_alg);
    alg_escolhido = (Algoritmo)escolha_alg;

    printf("Digite a quantidade de processos (N): ");
    scanf("%d", &num_processos);

    Processo* processos = (Processo*)malloc(num_processos * sizeof(Processo));

    for (int i = 0; i < num_processos; i++) {
        processos[i].id = i + 1;
        printf("\nConfigurando o Processo P%d:\n", processos[i].id);
        
        printf("Tempo de CPU (por rodada): ");
        scanf("%d", &processos[i].tempo_cpu_necessario);
        
        printf("Tempo de Disco (por rodada): ");
        scanf("%d", &processos[i].tempo_disco_necessario);
        
        printf("Quantidade de rodadas: ");
        scanf("%d", &processos[i].rodadas_totais);

        if (alg_escolhido == PRIORIDADE) {
            printf("Prioridade (menor valor = mais prioridade): ");
            scanf("%d", &processos[i].prioridade);
        } else {
            processos[i].prioridade = 0;
        }

        if (alg_escolhido == MULTINIVEL) {
            printf("Fila alvo (1 = Alta Prioridade/RR, 2 = Baixa Prioridade/FCFS): ");
            scanf("%d", &processos[i].nivel_fila);
        } else {
            processos[i].nivel_fila = 1;
        }

        processos[i].tempo_cpu_executado = 0;
        processos[i].tempo_disco_executado = 0;
        processos[i].rodadas_concluidas = 0;
        processos[i].estado = PRONTO;
        processos[i].tempo_espera = 0;
        processos[i].tempo_resposta = -1; 
        processos[i].ja_entrou_cpu = false;
    }

    if (alg_escolhido == ROUND_ROBIN || alg_escolhido == MULTINIVEL) {
        printf("\nDigite o quantum da CPU: ");
        scanf("%d", &quantum);
    }
    
    printf("Digite o tempo total de simulacao: ");
    scanf("%d", &tempo_total);

    printf("\n--- INICIANDO SIMULACAO ---\n");
    printf("Tempo | CPU       | DISCO\n");
    printf("----------------------------------\n");

    executarSimulacao(processos, num_processos, quantum, tempo_total, alg_escolhido);

    int processos_finalizados = 0;
    int soma_tempo_espera = 0;
    int tempo_cpu_ocupada = 0;

    printf("\n--- RESULTADOS FINAIS ---\n");
    for (int i = 0; i < num_processos; i++) {
        if (processos[i].estado == FINALIZADO) {
            processos_finalizados++;
        }
        soma_tempo_espera += processos[i].tempo_espera;
        
        tempo_cpu_ocupada += (processos[i].rodadas_concluidas * processos[i].tempo_cpu_necessario);
        tempo_cpu_ocupada += processos[i].tempo_cpu_executado; 

        printf("Processo P%d:\n", processos[i].id);
        printf("  - Tempo de Espera: %d\n", processos[i].tempo_espera);
        printf("  - Tempo de Resposta: %d\n", processos[i].tempo_resposta);
        printf("  - Status: %s\n", processos[i].estado == FINALIZADO ? "Finalizado" : "Incompleto");
    }

    float uso_cpu_percentual = ((float)tempo_cpu_ocupada / tempo_total) * 100;
    float tempo_medio_espera = (float)soma_tempo_espera / num_processos;

    printf("\n--- ESTATISTICAS GERAIS ---\n");
    printf("Quantidade de processos finalizados: %d de %d\n", processos_finalizados, num_processos);
    printf("Tempo medio de espera: %.2f unidades de tempo\n", tempo_medio_espera);
    printf("Uso da CPU (%%): %.2f%%\n", uso_cpu_percentual);

    free(processos);
    return 0;
}
