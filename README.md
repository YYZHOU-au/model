# Canopy Light Interception Model (C++ / Helios)

This repository provides the C++ source code used in our manuscript to quantify canopy light interception (PAR) for a maize/soybean system using UAV-derived 3D geometry (PLY meshes) and the Helios radiation framework.

## Scope
- Input: 3D canopy meshes in `.ply` format
- Output: hourly canopy light interception metrics written to a text file

## Dependencies
- C++ compiler (C++11 or later)
- Helios library (headers and linked binaries available in the build environment)

## Interface
The program expects seven command-line arguments in the following order:

`ply1  ply2  ply3  ply4  month  day  output_txt`

## Outputs
The program appends hourly results (06:00–18:00) to the specified output file, including intercepted PAR and sunlit leaf area metrics as described in the manuscript.

## Data availability
The source code is publicly available in this repository. Raw input data (PLY files) may be available from the authors upon reasonable request.
