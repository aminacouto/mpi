#!/bin/bash

#SBATCH --job-name=cond-n-linear-seq
#SBATCH --nodes=1
#SBATCH --ntasks=1
#SBATCH --cpus-per-task=1
#SBATCH --exclusive
#SBATCH --hint=nomultithread
#SBATCH --output=results/cond-n-linear-seq_%j.out
#SBATCH --error=error/cond-n-linear-seq_%j.err

set -eu

# Compilação
executavel="./cond-n-linear-seq_${SLURM_JOB_ID}"
mpicc cond-não-linear-seq.c -lm -o "$executavel"
trap 'rm -f "$executavel"' EXIT

# Informações da execução
echo "Data: $(date)"
echo "No: $SLURM_JOB_NODELIST"
echo "HT: não utilizado"

# Repetições
for repeticao in 1 2 3; do
    echo "Repetição $repeticao"
    srun "$executavel"
done