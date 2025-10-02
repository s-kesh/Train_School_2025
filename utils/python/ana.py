#!/usr/bin/env python3

import numpy as np
import shlex, subprocess

def parse_complex(string: str):
    ss = string.decode()
    a, b = ss.strip('()').split(',')
    return complex(float(a), float(b))

def read_density_complex(filename: str):
    cmd = f'wc -l {filename}'
    ff = subprocess.run(shlex.split(cmd), capture_output=True)
    lines = int(ff.stdout.decode().split()[0]) - 1
    metadata = []
    with open(filename, 'r') as file:
        for i in range(lines):
            metadata.append(file.readline().strip())
    data = np.loadtxt(filename, dtype=complex, skiprows=lines, converters=parse_complex)
    return metadata, data

def read_density_real(filename):
    cmd = f'wc -l {filename}'
    ff = subprocess.run(shlex.split(cmd), capture_output=True)
    lines = int(ff.stdout.decode().split()[0]) - 1
    metadata = []
    with open(filename, 'r') as file:
        for i in range(lines):
            metadata.append(file.readline().strip())
    data = np.loadtxt(filename, dtype=float, skiprows=lines)
    return metadata, data

def load_binary_density_complex(basefile):
    with open(basefile + '.meta') as f:
        metadata = [line.strip() for line in f]

    raw = np.fromfile(basefile + '.bin', dtype=np.float64)
    data = raw[::2] + 1j * raw[1::2]
    return metadata, data, raw