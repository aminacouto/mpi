#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define N 4000
#define ITERACOES 2000

int main(int argc, char *argv[])
{
    int rank, processos;

    // Inicializa o MPI e identifica cada processo.
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &processos);

    // Cada processo precisa de pelo menos uma linha interna.
    if (N < 3 || ITERACOES < 1 || processos > N - 2)
    {
        if (rank == 0)
            fprintf(stderr, "Verifique a dimensão, as iterações e o número de processos.\n");

        MPI_Finalize();
        return EXIT_FAILURE;
    }

    // As duas bordas horizontais são fixas. Restam N - 2 linhas para calcular.
    int linhas_locais = (N - 2) / processos;
    int sobra = (N - 2) % processos;

    // Se a divisão não for exata, os primeiros processos recebem uma linha a mais.
    if (rank < sobra)
        linhas_locais++;

    // calloc inicia as temperaturas em zero. As duas linhas extras ficam nas extremidades da faixa.
    double (*placa)[N] = calloc((size_t)linhas_locais + 2, sizeof *placa);
    double (*nova_placa)[N] = calloc((size_t)linhas_locais + 2, sizeof *nova_placa);

    if (placa == NULL || nova_placa == NULL)
    {
        fprintf(stderr, "Erro ao alocar memória no processo %d.\n", rank);
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        return EXIT_FAILURE;
    }

    // A borda superior pertence ao processo 0 e fica a 100 graus, exceto nos cantos.
    if (rank == 0)
    {
        for (int j = 1; j < N - 1; j++)
        {
            placa[0][j] = 100.0;
            nova_placa[0][j] = 100.0;
        }
    }

    // MPI_PROC_NULL indica que não há vizinho naquela direção.
    int acima = (rank == 0) ? MPI_PROC_NULL : rank - 1;
    int abaixo = (rank == processos - 1) ? MPI_PROC_NULL : rank + 1;

    double maior_diferenca_local = 0.0;

    // Todos terminam a inicialização antes de medir as trocas e os cálculos.
    MPI_Barrier(MPI_COMM_WORLD);
    double inicio = MPI_Wtime();

    for (int k = 0; k < ITERACOES; k++)
    {
        // Envia a primeira linha para cima e recebe a linha do vizinho de baixo.
        MPI_Sendrecv(placa[1], N, MPI_DOUBLE, acima, 0,
                     placa[linhas_locais + 1], N, MPI_DOUBLE, abaixo, 0,
                     MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        // Envia a última linha para baixo e recebe a linha do vizinho de cima.
        MPI_Sendrecv(placa[linhas_locais], N, MPI_DOUBLE, abaixo, 1,
                     placa[0], N, MPI_DOUBLE, acima, 1,
                     MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        // A maior diferença é calculada novamente a cada iteração.
        maior_diferenca_local = 0.0;

        // Atualiza os pontos internos da faixa usando os valores da placa anterior.
        for (int i = 1; i <= linhas_locais; i++)
        {
            for (int j = 1; j < N - 1; j++)
            {
                nova_placa[i][j] = (placa[i - 1][j] + placa[i + 1][j]
                                  + placa[i][j - 1] + placa[i][j + 1]) / 4.0;

                // Guarda a maior variação de temperatura nesta faixa.
                double diferenca = fabs(nova_placa[i][j] - placa[i][j]);

                if (diferenca > maior_diferenca_local)
                    maior_diferenca_local = diferenca;
            }
        }

        // Troca os ponteiros: a grade recém-calculada será lida na próxima iteração.
        double (*temporaria)[N] = placa;
        placa = nova_placa;
        nova_placa = temporaria;
    }

    double tempo_local = MPI_Wtime() - inicio;
    double tempo_paralelo = 0.0;
    double maior_diferenca_global = 0.0;

    // O processo 0 recebe o maior tempo entre os processos.
    MPI_Reduce(&tempo_local, &tempo_paralelo, 1, MPI_DOUBLE,
               MPI_MAX, 0, MPI_COMM_WORLD);

    // Reúne as diferenças locais para obter a maior variação final da placa.
    MPI_Reduce(&maior_diferenca_local, &maior_diferenca_global, 1,
               MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);

    // Apenas o processo 0 imprime o resultado da execução.
    if (rank == 0)
    {
        printf("Dimensão: %d x %d\n", N, N);
        printf("Iterações: %d\n", ITERACOES);
        printf("Processos MPI: %d\n", processos);
        printf("Maior diferença final: %.8f\n", maior_diferenca_global);
        printf("Tempo paralelo: %.6f segundos\n", tempo_paralelo);
    }

    free(placa);
    free(nova_placa);
    MPI_Finalize();
    return EXIT_SUCCESS;
}