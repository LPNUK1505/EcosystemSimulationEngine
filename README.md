# Ecosystem Simulation Engine

A console-based predator-prey ecosystem simulation written in C++. Three species — plants, herbivores, and carnivores — interact on a configurable grid over a series of discrete time steps, producing emergent population dynamics similar to real ecological systems.

## Overview

Each simulation tick, every animal moves, eats, metabolises energy, and may reproduce or die. Plants regrow stochastically. The interactions between these simple rules produce complex emergent behaviour: population booms and crashes, predator-prey oscillations, and occasional extinction events depending on how the parameters are tuned.

## Features

- **Three-trophic-level simulation** — plants, herbivores, and carnivores with distinct behaviours
- **Carnivore hunting AI** — carnivores scan a vision radius for nearby prey and move towards them rather than wandering randomly
- **Probabilistic attack system** — hunts succeed based on a configurable attack success rate
- **Density-dependent reproduction** — animals only breed when food supply is sufficient relative to population size, preventing runaway growth
- **Energy conservation** — reproduction energy is transferred directly to offspring; carnivores absorb the full energy of their kills
- **Fully configurable** — all parameters (grid size, starting populations, energy values, reproduction thresholds, regrow rates) are set interactively at startup with validated input
- **Reproducible runs** — fixed RNG seed support so any simulation can be re-run identically
- **Per-tick statistics** — population counts and average energy for each species printed at a configurable interval

## How to Build

Requires a C++14 or later compiler.

```bash
g++ -std=c++14 -O2 -o ecosystem SimulationEngine_Final.cpp
./ecosystem
```

Or with MSVC:
```
cl /std:c++14 /O2 SimulationEngine_Final.cpp
```

## Usage

On launch, you are prompted to configure the simulation. Press Enter to accept any default value.

```
Ecosystem Simulation
Press ENTER to accept defaults.

World size N (grid is NxN) [5-200] (default 30):
Number of ticks to simulate [1-1000000] (default 1000):
RNG seed [0-2147483647] (default 1234)
  Enter a number, or type 'random' for random seed:
...
```

During the simulation, a summary is printed every N ticks (configurable):

```
Tick 100 | Plants: 312 | Herbivores: 47 | Carnivores: 6 | AvgHerbEnergy: 18.3 | AvgCarnEnergy: 52.1 | Kills: 4
Tick 200 | Plants: 289 | Herbivores: 61 | Carnivores: 8 | AvgHerbEnergy: 21.7 | AvgCarnEnergy: 61.4 | Kills: 7
```

The simulation ends early if either herbivores or carnivores go extinct.

## Key Parameters

| Parameter | Default | Description |
|---|---|---|
| `worldSize` | 30 | Grid is N×N cells |
| `ticks` | 1000 | Number of simulation steps |
| `initialPlants` | 400 | Starting plant count |
| `initialHerbivores` | 50 | Starting herbivore count |
| `initialCarnivores` | 5 | Starting carnivore count |
| `regrowProbability` | 0.06 | Chance per cell per tick that a plant regrows |
| `carnivoreAttackSuccess` | 0.40 | Probability a hunt attempt succeeds |
| `herbivoreReproduceProbability` | 0.15 | Per-tick reproduction chance if threshold is met |

## Design Notes

The simulation uses an OOP design with an abstract `Animal` base class and `Herbivore` / `Carnivore` subclasses. Each animal owns and defines its own movement, eating, metabolism, and reproduction behaviour, which the `World` class invokes polymorphically each tick.

Carnivores use a simple but effective greedy search: each tick, they scan a 3-cell radius for the nearest herbivore (Manhattan distance) and step towards it. If no prey is visible, they move randomly. Capture requires the carnivore to be within one cell of the prey, with a random roll against the attack success rate.

Reproduction is gated by both an energy threshold and a minimum food-per-animal density check, which prevents population explosions that would otherwise destabilise the ecosystem.
