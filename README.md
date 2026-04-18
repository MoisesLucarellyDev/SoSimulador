# Simulador de Escalonamento Round-Robin com E/S ⏱️🖥️

Este projeto é um simulador de processos desenvolvido em **C** para a disciplina de Sistemas Operacionais. Ele simula o comportamento de processos concorrendo por CPU e Disco (E/S) utilizando o algoritmo de escalonamento **Round-Robin**.

## 📌 Sobre o Projeto

O objetivo da ferramenta é auxiliar na compreensão e visualização de como um Sistema Operacional gerencia a fila de processos. O simulador utiliza filas circulares (FIFO) e tempo discreto para rastrear a execução de cada processo, respeitando o limite de Quantum da CPU e gerenciando os bloqueios de Entrada/Saída.

## 🚀 Funcionalidades

- Configuração dinâmica da quantidade de processos (N).
- Definição de Tempo de CPU, Tempo de Disco e Rodadas para cada processo.
- Parâmetros ajustáveis para o **Quantum da CPU** e o **Tempo Total de Simulação**.
- **Linha do Tempo (Timeline):** Exibição passo a passo de qual processo está ocupando a CPU e o Disco a cada unidade de tempo.
- **Geração de Métricas Finais:**
  - Tempo de Espera por processo.
  - Tempo de Resposta por processo.
  - Taxa de Uso da CPU (%).
  - Tempo Médio de Espera.
  - Quantidade de processos finalizados com sucesso.

## 🛠️ Como Compilar e Executar

Este projeto foi escrito em C puro e não requer bibliotecas externas.

### Pré-requisitos
- Compilador **GCC** instalado na máquina.

### Passos para execução

1. Clone este repositório ou baixe o arquivo fonte.
2. Abra o terminal e navegue até a pasta do código.
3. Compile o código utilizando o comando:
   ```bash
   gcc simulador.c -o simulador
   ```
4. Execute o programa gerado:
   - No Linux/macOS:
     ```bash
     ./simulador
     ```
   - No Windows:
     ```cmd
     simulador.exe
     ```

## 📊 Exemplo de Uso (Cenário de Teste)

Ao executar o programa, você pode testar o seguinte cenário base:

- **Quantidade de processos:** 4
- **Quantum:** 4
- **Tempo Total:** 90

**Dados dos Processos:**
- **P1:** CPU: 3 | Disco: 4 | Rodadas: 2
- **P2:** CPU: 4 | Disco: 12 | Rodadas: 2
- **P3:** CPU: 7 | Disco: 8 | Rodadas: 2
- **P4:** CPU: 6 | Disco: 14 | Rodadas: 2

O programa irá gerar a linha do tempo completa e imprimir as estatísticas de uso correspondentes.

---
*Desenvolvido como atividade acadêmica de Sistemas Operacionais.*