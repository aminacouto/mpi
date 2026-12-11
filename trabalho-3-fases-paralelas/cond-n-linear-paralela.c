#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define N 8000
#define TOLERANCIA 0.1
#define MAX_ITERACOES 10000
#define ALFA 0.01

// Calcula a condutividade relativa em função da temperatura
double condutividade(double temperatura)
{
    return exp(ALFA * temperatura);
}

int main(int argc, char *argv[])
{
    int rank, processos;

    // Inicializa o MPI e identifica cada processo
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &processos);

    // Cada processo precisa de pelo menos uma linha interna
    if (N < 3 || MAX_ITERACOES < 1 ||
        TOLERANCIA <= 0.0 || processos > N - 2)
    {
        if (rank == 0)
            fprintf(stderr, "Verifique os parametros de execucao.\n");

        MPI_Finalize();
        return EXIT_FAILURE;
    }

    // As bordas horizontais são fixas.
    // Restam N - 2 linhas internas para distribuir.
    int linhas_locais = (N - 2) / processos;
    int sobra = (N - 2) % processos;

    // Distribui as linhas restantes entre os primeiros processos
    if (rank < sobra)
        linhas_locais++;

    // Aloca as matrizes locais e inicializa os valores com zero.
    // As duas linhas extras armazenam as fronteiras.
    double (*placa)[N] = calloc(
        (size_t)linhas_locais + 2, sizeof *placa
    );

    double (*nova_placa)[N] = calloc(
        (size_t)linhas_locais + 2, sizeof *nova_placa
    );

    // Verifica se ocorreu algum erro na alocação
    if (placa == NULL || nova_placa == NULL)
    {
        fprintf(stderr, "Erro ao alocar memoria no processo %d.\n", rank);
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        return EXIT_FAILURE;
    }

    // A borda superior pertence ao processo 0.
    // Define a temperatura em 100 graus, exceto nos cantos.
    if (rank == 0)
    {
        for (int j = 1; j < N - 1; j++)
        {
            placa[0][j] = 100.0;
            nova_placa[0][j] = 100.0;
        }
    }

    // Identifica os processos vizinhos.
    // MPI_PROC_NULL indica que não existe vizinho naquela direção.
    int acima = (rank == 0) ? MPI_PROC_NULL : rank - 1;
    int abaixo = (rank == processos - 1) ? MPI_PROC_NULL : rank + 1;

    // Maior diferença encontrada na região de cada processo
    double maior_diferenca_local = 0.0;

    // Maior diferença encontrada em toda a placa
    double maior_diferenca_global = 0.0;

    // Contador de iterações realizadas
    int iteracoes = 0;

    // Sincroniza os processos antes de iniciar a medição
    MPI_Barrier(MPI_COMM_WORLD);

    // Início da medição do tempo
    double inicio = MPI_Wtime();

    do
    {
        // ==================================================
        // FASE 1 - PROCESSAMENTO LOCAL EM PARALELO
        // ==================================================

        // Reinicia a maior diferença a cada iteração
        maior_diferenca_local = 0.0;

        // Para cada linha interna da região local
        for (int i = 1; i <= linhas_locais; i++)
        {
            // Para cada coluna, exceto as bordas laterais
            for (int j = 1; j < N - 1; j++)
            {
                // Obtém a temperatura do ponto central
                double t = placa[i][j];

                // Obtém as temperaturas dos quatro vizinhos
                double tn = placa[i - 1][j]; // Superior
                double ts = placa[i + 1][j]; // Inferior
                double tl = placa[i][j + 1]; // Direita
                double to = placa[i][j - 1]; // Esquerda

                // Calcula a condutividade do ponto central
                double kc = condutividade(t);

                // Calcula a condutividade nas interfaces entre o ponto central e cada vizinho
                double kn = (kc + condutividade(tn)) / 2.0;
                double ks = (kc + condutividade(ts)) / 2.0;
                double kl = (kc + condutividade(tl)) / 2.0;
                double ko = (kc + condutividade(to)) / 2.0;

                // Calcula a nova temperatura utilizando as condutividades como pesos
                nova_placa[i][j] = (
                    kn * tn +
                    ks * ts +
                    kl * tl +
                    ko * to
                ) / (kn + ks + kl + ko);

                // Calcula a diferença absoluta entre a temperatura antiga e a nova
                double diferenca = fabs(
                    nova_placa[i][j] - placa[i][j]
                );

                // Atualiza a maior diferença da região local
                if (diferenca > maior_diferenca_local)
                {
                    maior_diferenca_local = diferenca;
                }
            }
        }

        // Troca os ponteiros das matrizes.
        // A matriz recém-calculada passa a ser a matriz atual.
        double (*temporaria)[N] = placa;
        placa = nova_placa;
        nova_placa = temporaria;

        // Incrementa o contador de iterações
        iteracoes++;

        // ==================================================
        // FASE 2 - TESTE GLOBAL DA CONDIÇÃO DE PARADA
        // ==================================================

        // Obtém a maior diferença entre todos os processos.
        // Todos recebem o resultado da operação coletiva.
        MPI_Allreduce(
            &maior_diferenca_local,
            &maior_diferenca_global,
            1,
            MPI_DOUBLE,
            MPI_MAX,
            MPI_COMM_WORLD
        );

        // Verifica se a tolerância ou o limite de iterações foi atingido.
        // Todos os processos tomam a mesma decisão.
        if (maior_diferenca_global < TOLERANCIA ||
            iteracoes >= MAX_ITERACOES)
        {
            break;
        }

        // ==================================================
        // FASE 3 - COMUNICAÇÃO ENTRE PROCESSOS VIZINHOS
        // ==================================================

        // Envia a primeira linha interna para o vizinho acima
        // e recebe a primeira linha do vizinho abaixo.
        MPI_Sendrecv(
            placa[1], N, MPI_DOUBLE, acima, 0,
            placa[linhas_locais + 1], N, MPI_DOUBLE, abaixo, 0,
            MPI_COMM_WORLD, MPI_STATUS_IGNORE
        );

        // Envia a última linha interna para o vizinho abaixo
        // e recebe a última linha do vizinho acima.
        MPI_Sendrecv(
            placa[linhas_locais], N, MPI_DOUBLE, abaixo, 1,
            placa[0], N, MPI_DOUBLE, acima, 1,
            MPI_COMM_WORLD, MPI_STATUS_IGNORE
        );

    } while (1);

    // Fim da medição do tempo de execução local
    double tempo_local = MPI_Wtime() - inicio;

    double tempo_paralelo = 0.0;

    // O processo 0 recebe o maior tempo entre os processos
    MPI_Reduce(
        &tempo_local,
        &tempo_paralelo,
        1,
        MPI_DOUBLE,
        MPI_MAX,
        0,
        MPI_COMM_WORLD
    );

    // Apenas o processo 0 imprime os resultados
    if (rank == 0)
    {
        printf("Metodo: Conducao de calor nao linear\n");
        printf("Dimensao: %d x %d\n", N, N);
        printf("Alfa: %.4f\n", ALFA);
        printf("Tolerancia: %.8f\n", TOLERANCIA);
        printf("Processos MPI: %d\n", processos);
        printf("Iteracoes realizadas: %d\n", iteracoes);
        printf("Maior diferenca final: %.8f\n",
               maior_diferenca_global);

        // Identifica o motivo do encerramento
        if (maior_diferenca_global < TOLERANCIA)
        {
            printf("Condicao de parada: tolerancia atingida\n");
        }
        else
        {
            printf("Condicao de parada: limite de iteracoes\n");
        }

        printf("Tempo paralelo: %.6f segundos\n", tempo_paralelo);
    }

    // Libera a memória das matrizes locais
    free(placa);
    free(nova_placa);

    // Finaliza o MPI
    MPI_Finalize();

    return EXIT_SUCCESS;
}