#include <stdio.h>
#include <time.h>
#include <math.h>

#define N 8000
#define ITERACOES 1
#define SALVAR_PLACA 0

// Matrizes de temperaturas
double matriz1[N][N];
double matriz2[N][N];

// Ponteiros para as matrizes
double (*placa)[N] = matriz1;
double (*nova_placa)[N] = matriz2;

// Inicialização das temperaturas
void inicializar_placa(void)
{
    // para cada linha
    for (int i = 0; i < N; i++)
    {
        //para cada coluna
        for (int j = 0; j < N; j++)
        {
            //verifica se o ponto pertence à borda superior
            //excluindo os cantos
            if (i == 0 && j > 0 && j < N - 1)
            {
                placa[i][j] = 100.0; //define a temperatura da borda superior
            }
            else
            {
                placa[i][j] = 0.0; //inicializa os demais pontos com temperatura zero
            }
            //inicializa a segunda matriz com as mesmas temperaturas
            nova_placa[i][j] = placa[i][j];
        }
    }
}

// Salva as temperaturas em um arquivo CSV
void salvar_placa(const char *nome)
{
    FILE *arquivo = fopen(nome, "w");
    if (arquivo == NULL)
    {
        perror("Erro ao abrir arquivo");
        return;
    }
    for (int i = 0; i < N; i++)
    {
        for (int j = 0; j < N; j++)
        {
            fprintf(arquivo, "%.8f", placa[i][j]);
            if (j < N - 1)
            {
                fprintf(arquivo, ",");
            }
        }

        fprintf(arquivo, "\n");
    }
    fclose(arquivo);
}

// Executa uma iteração do método de Jacobi
double jacobi(void)
{
    double diferenca; //armazena a diferença entre de um ponto
    double maior_diferenca = 0.0; //inicializa a maior diferença

    // Calculo dos pontos internos
    //para cada linha, exceto as bordas
    for (int i = 1; i < N - 1; i++)
    {
        //para cada coluna, exceto as bordas
        for (int j = 1; j < N - 1; j++)
        {
            // Calcula a nova temperatura como a média das temperaturas dos vizinhos
            // Calcula a nova temperatura utilizando os oito vizinhos
            nova_placa[i][j] = (
                // Vizinhos horizontais e verticais (peso 4)
                4.0 * (
                    placa[i - 1][j] + // Superior
                    placa[i + 1][j] + // Inferior
                    placa[i][j - 1] + // Esquerda
                    placa[i][j + 1]   // Direita
                ) +

                // Vizinhos diagonais (peso 1)
                placa[i - 1][j - 1] + // Superior esquerdo
                placa[i - 1][j + 1] + // Superior direito
                placa[i + 1][j - 1] + // Inferior esquerdo
                placa[i + 1][j + 1]   // Inferior direito

            ) / 20.0;

            // Diferença entre a temperatura antiga e a nova
            diferenca = fabs(
                nova_placa[i][j] - placa[i][j]
            );
            if (diferenca > maior_diferenca)
            {
                maior_diferenca = diferenca;
            }
        }
    }

    // Troca os ponteiros das matrizes para que a nova placa se torne a placa atual para a próxima iteração 
    double (*temp)[N] = placa; //guarda o ponteiro da placa atual
    placa = nova_placa; //atualiza o ponteiro da placa atual para a nova placa
    nova_placa = temp;

    return maior_diferenca; //retorna a maior temperatura encontrada nesta iteração
}

int main(void)
{
    double diferenca = 0.0;
    struct timespec inicio, fim;

    inicializar_placa();

#if SALVAR_PLACA
    salvar_placa("matrizes/placa_inicial.csv");
#endif

    // Início da medição do tempo de execução
    clock_gettime(CLOCK_MONOTONIC, &inicio);

    //para cada iteração, até atingir a quantidade definida
    for (int k = 0; k < ITERACOES; k++)
    {
        diferenca = jacobi(); //executa uma iteração do método de Jacobi e obtém a maior diferença de temperatura
    }

    // Fim da medição do tempo de execução
    clock_gettime(CLOCK_MONOTONIC, &fim);

    //calcula o tempo total de execução em segundos, considerando os segundos e nanosegundos
    double tempo = (fim.tv_sec - inicio.tv_sec) +
                   (fim.tv_nsec - inicio.tv_nsec) / 1e9;

#if SALVAR_PLACA
    salvar_placa("matrizes/placa_final.csv");
#endif

    printf("Dimensao: %d x %d\n", N, N);
    printf("Iteracoes: %d\n", ITERACOES);
    printf("Maior diferenca final: %.8f\n", diferenca);
    printf("Tempo de execucao: %.6f segundos\n", tempo);

    return 0;
}