# AI

The game uses AI in two places, a language model that writes the stories a Storyteller tells and a
policy that taught a spider to walk, while a third, agents that follow a world and change it as it
runs, is a long-term goal that this section plans.

| Part | What it does | Code | State |
|---|---|---|---|
| [The storyteller](storyteller.md) | mvGPT, a small language model, writes a short story from three words a player gives a Storyteller NPC | `storyteller/`, `server/world/storyteller.cc`, `server/world/stories.h` | In the game, [off by default](storyteller.md#turning-it-on) |
| [Reinforcement learning](reinforcement-learning.md) | A spider, the Bone Hound and a skeleton learn to walk in MuJoCo, with [PPO](reinforcement-learning.md#the-algorithm) from [Hades Neural Engine](https://github.com/nenuadrian/hades-neural-engine) | `machine-learning/` | Tooling, since the game's spiders walk on a controller written by hand ([Spiders](spiders.md)) |
| [Trained models](models.md) | The storyteller and the policies of the creatures on the Hugging Face Hub, with code that runs them | `machine-learning/*/policy.json` | [Published](https://huggingface.co/nenuadrian) |
| [Spiders](spiders.md) | The body and the gait that were learned walk the spiders of the game, on inverse kinematics written by hand | `client/figures/spiders.cc` | In the game |
| [Agents in the world](agents.md) | An agent, or a swarm of them, reads what happens in a world and changes it, with quests, items and events made on the fly | | Planned |

The models run outside the world servers, which keeps a tick from waiting on them. The storyteller is
a separate service, which the server asks from a pool of 16 threads, and the policy runs in the tools,
50 times a second, with HNE's `PolicyNet` in plain C++.
