# CSE 232: University Exam & Routine Conflict Scheduler

## Overview
A modular C++ application for conflict-free university exam scheduling modeled as a **Graph Coloring** problem using **Basic Greedy**, **Degree-Ordered Greedy** (with custom Merge Sort), and **Backtracking** algorithms.

## Build & Run
Compile all modules from the project root directory:
```bash
g++ -O2 -std=c++17 src/main.cpp src/algorithms.cpp src/generator_eval.cpp -o scheduler
./scheduler
