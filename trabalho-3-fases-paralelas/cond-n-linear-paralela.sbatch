#!/bin/bash
#SBATCH --job-name=cond-n-linear-paralela
#SBATCH --nodes=4
#SBATCH --ntasks=16
#SBATCH --ntasks-per-node=4
#SBATCH --cpus-per-task=1
#SBATCH --exclusive
# SBATCH --hint=nomultithread
#SBATCH --hint=multithread
#SBATCH --output=results/cond-n-linear-paralela_%j.out
#SBATCH --error=error/cond-n-linear-paralela_%j.err

# 2 processos
# sbatch -N 2 -n 2 --ntasks-per-node=1 cond-n-linear-paralela.sbatch

# 4 processos
# sbatch -N 4 -n 4 --ntasks-per-node=1 cond-n-linear-paralela.sbatch

# 8 processos
# sbatch -N 4 -n 8 --ntasks-per-node=2 cond-n-linear-paralela.sbatch

# 16 processos 
# sbatch -N 4 -n 16 --ntasks-per-node=4 cond-n-linear-paralela.sbatch

# 32 processos
# sbatch -N 4 -n 32 --ntasks-per-node=8 cond-n-linear-paralela.sbatch

set -eu

# Compilação do programa paralelo
executavel="./cond-n-linear-paralela_${SLURM_JOB_ID}"
mpicc cond-n-linear-paralela.c -lm -o "$executavel"
trap 'rm -f "$executavel"' EXIT

# Informações da execução
echo "Data: $(date)"
echo "Nós utilizados: $SLURM_JOB_NODELIST"
echo "Processos MPI: $SLURM_NTASKS"
echo "HT: utilizado"

# Repetição da execução do programa paralelo
for repeticao in 1 2 3; do
    echo "Repetição $repeticao"
    srun "$executavel"
done