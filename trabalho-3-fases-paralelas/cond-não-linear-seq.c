#include <stdio.h>
#include <time.h>
#include <math.h>

#define N 8000
#define TOLERANCIA 0.1
#define MAX_ITERACOES 10000
#define SALVAR_PLACA 0

#define ALFA 0.01 // Coeficiente de dependência da temperatura

// Matrizes de temperaturas
double matriz1[N][N];
double matriz2[N][N];

// Ponteiros para as matrizes
double (*placa)[N] = matriz1;
double (*nova_placa)[N] = matriz2;

// Inicialização das temperaturas
void inicializar_placa(void)
{
    // Para cada linha
    for (int i = 0; i < N; i++)
    {
        // Para cada coluna
        for (int j = 0; j < N; j++)
        {
            // Verifica se o ponto pertence à borda superior, excluindo os cantos
            if (i == 0 && j > 0 && j < N - 1)
            {
                placa[i][j] = 100.0;
            }
            else
            {
                // Inicializa os demais pontos com temperatura zero
                placa[i][j] = 0.0;
            }

            // Inicializa a segunda matriz com as mesmas temperaturas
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

    // Para cada linha
    for (int i = 0; i < N; i++)
    {
        // Para cada coluna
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

// Calcula a condutividade relativa em função da temperatura
double condutividade(double temperatura)
{
    return exp(ALFA * temperatura);
}

// Executa uma iteração do método de Jacobi não linear
double jacobi(void)
{
    // Armazena a variação de temperatura de um ponto
    double diferenca;

    // Inicializa a maior diferença da iteração
    double maior_diferenca = 0.0;

    // Para cada linha interna, exceto as bordas
    for (int i = 1; i < N - 1; i++)
    {
        // Para cada coluna interna, exceto as bordas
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
            diferenca = fabs(
                nova_placa[i][j] - placa[i][j]
            );

            // Atualiza a maior diferença da iteração
            if (diferenca > maior_diferenca)
            {
                maior_diferenca = diferenca;
            }
        }
    }

    // Troca os ponteiros das matrizes
    double (*temp)[N] = placa;
    placa = nova_placa;
    nova_placa = temp;

    // Retorna a maior variação de temperatura da iteração
    return maior_diferenca;
}

int main(void)
{
    // Armazena a maior diferença da última iteração
    double diferenca = 0.0;

    // Contador de iterações realizadas
    int iteracoes = 0;

    // Estruturas para medição do tempo
    struct timespec inicio, fim;

    // Inicializa as matrizes
    inicializar_placa();

#if SALVAR_PLACA
    salvar_placa("matrizes/placa_inicial.csv");
#endif

    // Início da medição do tempo de execução
    clock_gettime(CLOCK_MONOTONIC, &inicio);

    do
    {
        // FASE 1 - Processamento
        // Calcula as novas temperaturas e obtém
        // a maior diferença da iteração
        diferenca = jacobi();

        // Incrementa o contador de iterações
        iteracoes++;

        // FASE 2 - Teste da condição de parada
        // Continua enquanto a diferença for maior ou igual
        // à tolerância e o limite de iterações não for atingido

    } while (diferenca >= TOLERANCIA &&
             iteracoes < MAX_ITERACOES);

    // Fim da medição do tempo de execução
    clock_gettime(CLOCK_MONOTONIC, &fim);

    // Calcula o tempo total de execução em segundos
    double tempo = (fim.tv_sec - inicio.tv_sec) +
                   (fim.tv_nsec - inicio.tv_nsec) / 1e9;

#if SALVAR_PLACA
    salvar_placa("matrizes/placa_final.csv");
#endif

    // Exibe os resultados
    printf("Metodo: Conducao de calor nao linear\n");
    printf("Dimensao: %d x %d\n", N, N);
    printf("Alfa: %.4f\n", ALFA);
    printf("Tolerancia: %.8f\n", TOLERANCIA);
    printf("Iteracoes realizadas: %d\n", iteracoes);
    printf("Maior diferenca final: %.8f\n", diferenca);

    // Identifica o motivo do encerramento
    if (diferenca < TOLERANCIA)
    {
        printf("Condicao de parada: tolerancia atingida\n");
    }
    else
    {
        printf("Condicao de parada: limite de iteracoes\n");
    }

    printf("Tempo de execucao: %.6f segundos\n", tempo);

    return 0;
}