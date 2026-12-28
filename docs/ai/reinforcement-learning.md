# Reinforcement learning

A spider of eight legs learns to walk by reinforcement learning, in `machine-learning/`. The game's spiders walked this way in 0.118.0 to 0.118.2, and
since 0.118.3 they walk on a controller written by hand ([Spiders](spiders.md)), while the learning
stays in the repository as tooling. [MuJoCo](https://github.com/google-deepmind/mujoco), a physics
engine, simulates the body, and a small neural network, its policy, sets the angle that each of its 24
joints pulls towards, 50 times a second, from what the body feels and the command it's following. The
policy was trained with [Hades Neural Engine](https://github.com/nenuadrian/hades-neural-engine) (HNE),
a C++ library for reinforcement learning ([docs](https://nenuadrian.github.io/hades-neural-engine/)),
by [PPO](#the-algorithm), on ten spiders at a time.

The game builds without this folder. The option `NANOMMO_MACHINE_LEARNING`, which the preset
`machine-learning` turns on, fetches MuJoCo and HNE and adds the tools with their tests.

```sh
cmake --preset machine-learning && cmake --build --preset machine-learning
./build-machine-learning/bin/nanommo_rl_view machine-learning/policy.json    # W A S D to walk, Q E to turn, R to reset
./build-machine-learning/bin/nanommo_rl_walk machine-learning/policy.json    # how each leg takes part, and each command
ctest --preset machine-learning
```

Training needs LibTorch, which HNE finds through a Python that has PyTorch. The preset `training`
builds the trainer too, in a separate build folder, with that Python first on the path.

```sh
python3 -m venv .venv && .venv/bin/pip install torch
PATH=$PWD/.venv/bin:$PATH cmake --preset training && cmake --build --preset training
./build-training/bin/nanommo_rl_train runs/mine 50000000   # 21 minutes on an M4 Pro
./build-training/bin/nanommo_rl_walk runs/mine/policy.json
```

| File in `runs/mine` | What it has |
|---|---|
| `00M.json` | The untrained policy, with the statistics of the first 10,240 observations |
| `02M.json`, `04M.json` and on | The policy each two million steps |
| `resume.pt` | The networks, the state of Adam, the normalization and the step count, replaced each two million steps |
| `training.csv` | The steps, the reward and length of an episode, and the seconds, a line per update |
| `policy.json` | The policy at the end |

A run that was stopped goes on when the same command starts again, from the last multiple of two million
steps, which costs at most a minute of training. The lines of `training.csv` after that point are dropped,
since those steps train again, and the weight of the gait follows the steps of the whole run. A finished run
goes on with a higher number of steps, while a run from the start takes a new folder.

On a Mac with Homebrew's PyTorch installed as well, CMake can find Homebrew's LibTorch first, and the
trainer then needs `DYLD_LIBRARY_PATH=$PWD/.venv/lib/python3.12/site-packages/torch/lib` to load the one it
was built against.

## The wall of checkpoints

`nanommo_rl_wall` shows a run while it trains, or once it has ended. It reads the folder of the run once a
second, and walks up to eight checkpoints side by side under the same commands.

```sh
./build-machine-learning/bin/nanommo_rl_wall runs/mine
./build-machine-learning/bin/nanommo_rl_wall runs/mine 6                          # six spiders
./build-machine-learning/bin/nanommo_rl_wall runs/mine 8 --picture wall.png 11    # a picture after 11 seconds of walking
```

![Eight checkpoints of a run, from 2 to 50 million steps, above the curves of its reward, speed and legs](../screens/training-wall.webp)

The untrained policy and the newest checkpoint are there at all times, and the others are spaced by ratio, since a
policy changes most early in a run. A green foot is on the ground, a red one is in the air, and the line on
the floor is the way that the spider came. W A S D, Q and E steer all of them.

| Curve | What it shows |
|---|---|
| Reward per episode | The mean from `training.csv`, averaged into 250 points |
| Speed when asked for 0.4 m/s | Measured once per checkpoint, over four seconds on flat ground |
| Legs that step | The legs that land at least once a second in the same four seconds |

The reward also rises because the gait counts for more between 8 and 24 million steps, while the speed and
the legs are measured the same way for all checkpoints. Eight spiders take about a quarter of a core on an
M4 Pro, drawing included.

## The body

The model is MuJoCo's XML, which `machine-learning/model.cc` builds from a table of where
each leg meets the body. The body is two ellipsoids, 1.4 kg together, and each leg is a hip that swings
it forward and back, a femur 16 cm long that lifts it, and a tibia 24 cm long that bends at the knee,
with a position actuator on each joint, a spring of 15 newton metres a radian with a damper, up to 3
newton metres. A touch sensor on each foot tells when it presses on the ground. The ground is a height
field, flat until something writes heights into it. MuJoCo steps the world 5 ms at a time, and
`SpiderBody` takes four of those steps a control step, with an action from -1 to 1 for each joint, half
a radian a unit from the middle of its range.

MuJoCo comes in through FetchContent, built as a static library by `tools/patches/mujoco-static.patch`.
It fetches its own libraries with git.

## What the policy sees

Each control step, the policy gets 87 numbers (`machine-learning/observation.cc`), each
scaled to be about one at most. They are which way is down, how fast the body moves and turns in its
own frame, each joint's angle and speed, the action it took last, the command (metres a second forward
and to its left, and radians a second of turn), how high the body is above the ground under it, and the
gait's clock, as the sine and cosine of its phase. Training and `SpiderWalker` build them with the
same function, which gives a policy the same numbers in both. `SpiderWalker` runs a policy on a flat ground,
with HNE's `PolicyNet`, which needs no LibTorch.

## The gait

The walk the reward asks for is an alternating tetrapod, as most spiders walk
(`machine-learning/gait.cc`). L1, R2, L3 and R4 swing while the other four hold the body
up, then they trade, twice a second, with a moment between the halves when all eight are down. A
swinging foot rises 3.5 cm at the middle of its swing. Asked to stand still, all eight stay down.

## The algorithm

[Proximal policy optimization](https://arxiv.org/abs/1707.06347) (PPO) trains two networks together. The
actor is the policy, which gives the mean of a normal distribution per joint, with a learned spread
that is the same in all states. The critic estimates the discounted reward that follows from what the
spider sees, and is dropped once training ends. A run of 50 million steps makes 4,883 updates, which go
through the same steps.

1. The actor walks ten spiders for 1,024 steps, drawing its actions from the distribution, which
   collects 10,240 steps with their rewards.
2. [Generalized advantage estimation](https://arxiv.org/abs/1506.02438) goes back from the last step and
   measures how much better or worse an action turned out than the critic had estimated. Where the 20
   seconds ran out before the spider fell, the critic's estimate stands in for the rest.
3. Adam changes both networks in passes over the 10,240 steps, in shuffled mini-batches. The loss
   compares how likely an action is now with how likely it was when it was taken, and clips that ratio
   to between 0.8 and 1.2, which removes the gain from moving the policy further on the same data.
4. The passes end early once the policy has moved further than the KL limit from the one that walked.

The settings are in `machine-learning/train.cc`, and the update is in HNE's
[`ppo.cpp`](https://github.com/nenuadrian/hades-neural-engine/blob/main/src/algorithms/ppo.cpp).

| Setting | Value | Meaning |
|---|---|---|
| Steps per update | 10 × 1,024 | Spiders by steps |
| Networks | 256 and 128 wide, ELU | The layers of the actor, and of the critic |
| Discount, γ | 0.99 | A reward one second later counts for 61% |
| GAE, λ | 0.95 | How far the advantages rely on rewards over the critic |
| Clip range, ε | 0.2 | The bounds of the ratio, 1 ± ε |
| Learning rate | 0.0003 | Adam, constant through the run |
| Passes and mini-batch | 5 and 2,560 | Up to 20 gradient steps per update |
| KL limit | 0.03 | Ends the passes of an update |
| Entropy bonus | 0 | The spread is free to shrink |
| Critic's loss | × 0.5 | Its weight beside the actor's loss |
| Gradient norm | 1.0 at most | Clipped over both networks |
| Spread at the start | 0.5 | The standard deviation of an action, where 1 is half a radian |
| Scaling | Clipped to ±10 | Observations by their running mean and deviation, rewards by the deviation of the return |

## Training

`SpiderEnvironment` (`machine-learning/environment.cc`) gives a spider a command, a new one
after four seconds, within 0.6 m/s forward, 0.2 back, 0.3 to the side and a radian a second of turn, a
tenth of the time standing still, on ground that's bumpy half the time, with bumps of up to 4 cm. An
episode lasts 20 seconds, or until the spider falls. The trainer runs ten of them on ten threads.

The reward is where the work was. Each of these was a training run, kept at the step it was made in
(`ep117/step-2` to `ep117/step-5`), with its policy and its progress in `tools/spider/`, the folder's
name at those tags.

| Reward | What the spider learned |
|---|---|
| Follow the command, less bobbing, tilting, twitching, straining and sinking | Follows each command closely, on its four corner legs at 7.5 steps a second, the other four held up |
| And the gait, each foot down or up as planned and all of them near their planned heights | The gait, at two steps a second, while walking nowhere, at 0.02 m/s |
| Following the command first, worth three, and the gait one | Walks at the speed asked for, on L1, L4, R3 and R4, and turns at a third of the rate |
| Each foot scored alone, and the gait worth five once it walks | Walks on all eight, at the speed asked for, and falls in none of the tests |

The last is the policy in `machine-learning/policy.json`. Walking ahead at 0.4 m/s, each
foot is down for between 7% and 60% of the time, and comes down from 1.7 to 4 times a second, L2 and R2
the least. It walks at 0.43 m/s when asked for 0.4 and 0.60 for 0.6, on flat ground and on bumps, and
turns at 0.68 radians a second when asked for 0.8. Sideways and backwards it reaches about two thirds
of what it's asked for.

Why it took four runs is in [decision 64](../decisions/0064-the-spider-walks-with-a-policy-trained-by-ppo-in-mujoco-with-hne-and-run-without-libtorch.md).

## Monsters that learn

Another of the questions the [README](https://github.com/nanoMMO/nanoMMO#readme) asks is whether
reinforcement learning can train monsters to act in the world, with a process for it that others can
learn from and repeat, and this part is a plan that isn't built yet. A monster's environment would wrap
`World::Step` (`server/world/world.h`), which the offline client already runs without a server, with
the policy choosing where a monster moves and which skill it uses, from what it sees within its sight,
and trained against bots or against other policies. The policy would run in the world server through
`PolicyNet`, which needs no LibTorch, inside the time a tick of 50 ms leaves.