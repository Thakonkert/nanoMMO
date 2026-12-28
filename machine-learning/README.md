# Machine learning

Trains a policy that walks a spider of eight legs in MuJoCo, with PPO from
[Hades Neural Engine](https://github.com/nenuadrian/hades-neural-engine), and shows and measures the result.
`environment.cc` has the commands and the reward, `policy.json` the trained policy and `training.csv`
its progress.

| Program | Arguments | What it does |
|---|---|---|
| `nanommo_rl_view` | `[policy.json]` | Shows the spider in a window, with W A S D to walk, Q and E to turn and R to reset. It stands still without a policy |
| `nanommo_rl_walk` | `<policy.json>` | Prints how the legs take part and how well the spider follows each command |
| `nanommo_rl_wall` | `<folder> [spiders]`, 8 by default, and `--picture <file.png> [seconds]` | Walks the checkpoints of a run side by side above its curves, also while it trains |
| `nanommo_rl_train` | `<folder> [steps]`, 40 million by default | Trains a policy, and writes it to the folder at the start, each two million steps and at the end. A second start in the same folder goes on with the run |

The folder builds with the option `NANOMMO_MACHINE_LEARNING`, which the preset `machine-learning` turns on.

```bash
cmake --preset machine-learning && cmake --build --preset machine-learning
./build-machine-learning/bin/nanommo_rl_view machine-learning/policy.json
./build-machine-learning/bin/nanommo_rl_walk machine-learning/policy.json
```

The trainer needs LibTorch, from a Python that has PyTorch, and the preset `training`.

```bash
python3 -m venv .venv && .venv/bin/pip install torch
PATH=$PWD/.venv/bin:$PATH cmake --preset training && cmake --build --preset training
./build-training/bin/nanommo_rl_train runs/mine
```

[Reinforcement learning](../docs/ai/reinforcement-learning.md) describes the body, the observations,
the algorithm with its settings, and the reward.
