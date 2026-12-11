#include <stdio.h>
#include <time.h>
#include <math.h>

#define N 8000
#define ITERACOES 1
#define SALVAR_PLACA 0


// Parâmetros do modelo Gray-Scott
#define DU 0.16 // Coeficiente de difusão de U
#define DV 0.08 // Coeficiente de difusão de V
#define F 0.035 // Taxa de alimentação
#define K 0.065 // Taxa de remoção adicional de V
#define DT 1.0  // Passo de tempo

// Matrizes de concentração da substância U
double matrizU1[N][N];
double matrizU2[N][N];

// Matrizes de concentração da substância V
double matrizV1[N][N];
double matrizV2[N][N];

// Ponteiros para as matrizes da substância U
double (*U)[N] = matrizU1;
double (*novo_U)[N] = matrizU2;

// Ponteiros para as matrizes da substância V
double (*V)[N] = matrizV1;
double (*novo_V)[N] = matrizV2;

// Inicialização das concentrações das substâncias
void inicializar_placa(void)
{
    // Para cada linha
    for (int i = 0; i < N; i++)
    {
        // Para cada coluna
        for (int j = 0; j < N; j++)
        {
            // Inicializa as concentrações das substâncias
            U[i][j] = 1.0;
            V[i][j] = 0.0;

            // Verifica se o ponto pertence a uma região
            // de 20 x 20 pontos no centro da superfície
            if (i >= N/2 - 10 && i < N/2 + 10 &&
                j >= N/2 - 10 && j < N/2 + 10)
            {
                U[i][j] = 0.5;
                V[i][j] = 0.25;
            }

            // Inicializa as novas matrizes com as
            // mesmas concentrações das matrizes atuais
            novo_U[i][j] = U[i][j];
            novo_V[i][j] = V[i][j];
        }
    }
}

// Salva as concentrações de uma matriz em um arquivo CSV
void salvar_placa(const char *nome, double matriz[N][N])
{
    FILE *arquivo = fopen(nome, "w");

    if (arquivo == NULL)
    {
        perror("Erro ao abrir arquivo");
        return;
    }

    // Para cada linha
    for (int i = 0; i < N; i++)
    {
        // Para cada coluna
        for (int j = 0; j < N; j++)
        {
            fprintf(arquivo, "%.8f", matriz[i][j]);

            if (j < N - 1)
            {
                fprintf(arquivo, ",");
            }
        }

        fprintf(arquivo, "\n");
    }

    fclose(arquivo);
}

// Executa uma iteração do modelo Gray-Scott
double gray_scott(void)
{
    // Inicializa a maior diferença da iteração
    double maior_diferenca = 0.0;

    // Para cada linha interna, exceto as bordas
    for (int i = 1; i < N - 1; i++)
    {
        // Para cada coluna interna, exceto as bordas
        for (int j = 1; j < N - 1; j++)
        {
            // Obtém as concentrações do ponto atual
            double u = U[i][j];
            double v = V[i][j];

            // Calcula o Laplaciano da substância U
            double lapU = (
                U[i - 1][j] + // Superior
                U[i + 1][j] + // Inferior
                U[i][j - 1] + // Esquerda
                U[i][j + 1]   // Direita
            ) - 4.0 * u;

            // Calcula o Laplaciano da substância V
            double lapV = (
                V[i - 1][j] + // Superior
                V[i + 1][j] + // Inferior
                V[i][j - 1] + // Esquerda
                V[i][j + 1]   // Direita
            ) - 4.0 * v;

            // Calcula a reação entre as substâncias (UV²)
            double reacao = u * v * v;

            // Calcula a nova concentração da substância U
            novo_U[i][j] = u + DT * (
                DU * lapU -       // Difusão de U
                reacao +          // Consumo de U
                F * (1.0 - u)     // Alimentação de U
            );

            // Calcula a nova concentração da substância V
            novo_V[i][j] = v + DT * (
                DV * lapV +       // Difusão de V
                reacao -          // Produção de V
                (F + K) * v       // Remoção de V
            );

            // Calcula a diferença entre a concentração
            // antiga e a nova de cada substância
            double diferencaU = fabs(novo_U[i][j] - u);
            double diferencaV = fabs(novo_V[i][j] - v);

            // Verifica se a diferença de U é maior
            if (diferencaU > maior_diferenca)
            {
                maior_diferenca = diferencaU;
            }

            // Verifica se a diferença de V é maior
            if (diferencaV > maior_diferenca)
            {
                maior_diferenca = diferencaV;
            }
        }
    }

    // Troca os ponteiros das matrizes da substância U
    double (*tempU)[N] = U;
    U = novo_U;
    novo_U = tempU;

    // Troca os ponteiros das matrizes da substância V
    double (*tempV)[N] = V;
    V = novo_V;
    novo_V = tempV;

    // Retorna a maior variação de concentração da iteração
    return maior_diferenca;
}

int main(void)
{
    double diferenca = 0.0;
    struct timespec inicio, fim;

    // Inicializa as concentrações das substâncias
    inicializar_placa();

#if SALVAR_PLACA
    // Salva as concentrações iniciais
    salvar_placa("matrizes/U_inicial.csv", U);
    salvar_placa("matrizes/V_inicial.csv", V);
#endif

    // Início da medição do tempo de execução
    clock_gettime(CLOCK_MONOTONIC, &inicio);

    // Para cada iteração, até atingir a quantidade definida
    for (int k = 0; k < ITERACOES; k++)
    {
        // Executa uma iteração do modelo Gray-Scott
        diferenca = gray_scott();
    }

    // Fim da medição do tempo de execução
    clock_gettime(CLOCK_MONOTONIC, &fim);

    // Calcula o tempo total de execução em segundos
    double tempo = (fim.tv_sec - inicio.tv_sec) +
                   (fim.tv_nsec - inicio.tv_nsec) / 1e9;

#if SALVAR_PLACA
    // Salva as concentrações finais
    salvar_placa("matrizes/U_final.csv", U);
    salvar_placa("matrizes/V_final.csv", V);
#endif

    printf("Metodo: Gray-Scott\n");
    printf("Dimensao: %d x %d\n", N, N);
    printf("Iteracoes: %d\n", ITERACOES);
    printf("Maior diferenca final: %.8f\n", diferenca);
    printf("Tempo de execucao: %.6f segundos\n", tempo);

    return 0;
}