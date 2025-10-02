#!/bin/bash

#SBATCH -p express
#SBATCH -N 1
#SBATCH -n 48
#SBATCH --mem 100
#SBATCH -t 0-04:00
#SBATCH -o slurm.%N,%j.out
#SBATCH -e slurm.%N,%j.err

module load rama0.4 GCC/14.2.0 OpenMPI/5.0.7 FFTW.MPI/3.3.10
./4hetddft < Ar_4he500_dynamics.input > Ar_4he500_dynamics.res 2> Ar_4he500_dynamics.err

echo "Done"
