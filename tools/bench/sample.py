#!/usr/bin/env python3
"""Measures the running containers of a stack for a while, without Prometheus.

Reads the CPU time, the memory, the network and /metrics of each container
twice, and prints Markdown tables of what happened in between. A core that is
busy the whole time is 100%.

    tools/bench/sample.py [seconds] [compose project]
"""

import re
import subprocess
import sys
import time

READ = """
grep usage_usec /sys/fs/cgroup/cpu.stat
echo memory $(cat /sys/fs/cgroup/memory.current)
grep -v lo: /proc/net/dev | grep : | tr : ' '
curl -s -m 3 localhost:9464/metrics
"""


def run(*command):
    done = subprocess.run(command, capture_output=True, text=True, check=False)
    return done.stdout


def containers(project):
    label = f"label=com.docker.compose.project={project}"
    return run("docker", "ps", "--filter", label, "--format", "{{.Names}}").split()


def read(name):
    text = run("docker", "exec", name, "sh", "-c", READ)
    cpu = re.search(r"^usage_usec (\d+)", text, re.M)
    memory = re.search(r"^memory (\d+)", text, re.M)
    if not cpu or not memory:
        return None
    links = re.findall(r"^ *\w+ +(\d+)(?: +\d+){7} +(\d+)", text, re.M)
    return {
        "at": time.monotonic(),
        "cpu": int(cpu[1]) / 1e6,
        "memory": int(memory[1]),
        "received": sum(int(link[0]) for link in links),
        "sent": sum(int(link[1]) for link in links),
        "metrics": text,
    }


def value(text, metric):
    found = re.findall(rf"^{metric}(?:\{{[^}}]*\}})? (\S+)", text, re.M)
    return sum(float(each) for each in found)


def buckets(text, metric):
    counts = {}
    line = rf'^{metric}_bucket\{{[^}}]*le="([^"]+)"[^}}]*\}} (\S+)'
    for most, count in re.findall(line, text, re.M):
        counts[float(most)] = counts.get(float(most), 0.0) + float(count)
    return counts


def quantile(before, after, metric, share):
    """As histogram_quantile() of Prometheus, or None without samples."""
    old, new = buckets(before, metric), buckets(after, metric)
    counts = [(most, new[most] - old.get(most, 0.0)) for most in sorted(new)]
    if not counts or counts[-1][1] == 0:
        return None
    wanted = share * counts[-1][1]
    from_most, from_count = 0.0, 0.0
    for most, count in counts:
        if count >= wanted:
            if most == float("inf"):
                return from_most
            within = (wanted - from_count) / max(count - from_count, 1e-9)
            return from_most + (most - from_most) * within
        from_most, from_count = most, count
    return from_most


class World:
    """What a world server did between two reads."""

    def __init__(self, name, old, new):
        self.name = name
        self.was, self.now = old["metrics"], new["metrics"]
        self.took = new["at"] - old["at"]
        self.ticks = self.grown("nanommo_tick_duration_seconds_count")
        self.players = (value(self.was, "nanommo_players_online") +
                        value(self.now, "nanommo_players_online")) / 2
        self.monsters = value(self.now, "nanommo_monsters")
        self.dropped = self.grown("nanommo_players_dropped_total")

    def grown(self, metric):
        return value(self.now, metric) - value(self.was, metric)

    def mean(self, part):
        """Milliseconds a tick."""
        spent = self.grown(f"nanommo_{part}_duration_seconds_sum")
        return 1e3 * spent / self.ticks

    def tick_quantile(self, share):
        metric = "nanommo_tick_duration_seconds"
        return 1e3 * quantile(self.was, self.now, metric, share)

    def sent_a_player(self):
        sent = self.grown("nanommo_bytes_sent_total") / self.took / 1e3
        return sent / max(self.players, 1)


def main():
    seconds = float(sys.argv[1]) if len(sys.argv) > 1 else 60.0
    project = sys.argv[2] if len(sys.argv) > 2 else "nanommo"
    names = containers(project)
    if not names:
        sys.exit(f"sample.py: no containers of the project {project} run here")
    before = {name: read(name) for name in names}
    time.sleep(seconds)
    after = {name: read(name) for name in names}
    pairs = [(name, before[name], after[name]) for name in names]
    pairs = [pair for pair in pairs if pair[1] and pair[2]]

    print("| Container | CPU | Memory | Received | Sent |")
    print("|---|---|---|---|---|")
    for name, old, new in pairs:
        took = new["at"] - old["at"]
        cpu = 100 * (new["cpu"] - old["cpu"]) / took
        received = (new["received"] - old["received"]) / took / 1e3
        sent = (new["sent"] - old["sent"]) / took / 1e3
        print(f"| {name} | {cpu:.1f}% | {new['memory'] / 1e6:.0f} MB "
              f"| {received:.0f} KB/s | {sent:.0f} KB/s |")

    worlds = [World(*pair) for pair in pairs]
    worlds = [world for world in worlds if world.ticks]
    print("\n| World | Players | Monsters | Ticks a second | Mean tick "
          "| p50 | p99 | KB/s a player | Dropped |")
    print("|---|---|---|---|---|---|---|---|---|")
    for world in worlds:
        print(f"| {world.name} | {world.players:.0f} | {world.monsters:.0f} "
              f"| {world.ticks / world.took:.1f} | {world.mean('tick'):.2f} ms "
              f"| {world.tick_quantile(0.5):.2f} ms "
              f"| {world.tick_quantile(0.99):.2f} ms "
              f"| {world.sent_a_player():.1f} | {world.dropped:.0f} |")

    print("\n| World | Worlds put together and sent | of that, the delta "
          "| Saving to Redis | Monsters | The rest |")
    print("|---|---|---|---|---|---|")
    for world in worlds:
        parts = [world.mean(part) for part in ("broadcast", "save", "monsters")]
        rest = world.mean("tick") - sum(parts)
        print(f"| {world.name} | {parts[0]:.2f} ms | {world.mean('delta'):.2f} ms "
              f"| {parts[1]:.2f} ms | {parts[2]:.2f} ms | {rest:.2f} ms |")


if __name__ == "__main__":
    main()
