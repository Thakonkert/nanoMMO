# Combat rolls

The blows of players roll for a critical hit, which does half as much damage again.

| Critical hit | Default | Field in `data/combat.txtpb` |
|---|---|---|
| Chance | 5% | `chance` |
| Highest chance with items | 30% | `most` |
| Damage | 1.5 times the damage of the blow, rounded | `damage` |

- The server rolls once per blow and target (`RollBlow` in `server/world/rolls.h`, called by `World::Land`). A skill with
  six blows rolls six times, and an area skill rolls for each target.
- `STAT_CRITICAL` of worn items, their rolls and potions adds percentage points to the chance
  (`CriticalChance` in `common/content/combat.h`). The [Sabre](items.md) adds 5.
- Players land critical hits on monsters, bosses, barriers and other players, in duels, guild wars and Campus Martius.
  Monsters don't land critical hits.
- The damage over time of a burn doesn't roll.
- A critical hit adds 2.5% to the damage of a player on average at a chance of 5%, and 15% at 30%.
- A world without combat rules, as in most tests, has a chance of 0 and draws no random number.

The event of the blow carries the outcome (`Event.result`), and the client draws the number of a critical hit larger and
in orange ([Combat text](networking.md#what-happens-near-you)). The Character page of the menu shows the chance with
the worn items, by the same function as the server.

## The combat file

`data/combat.txtpb` holds the numbers, with its schema in `common/content/combat.proto`. The world servers and the
client read it. It is part of [the content pack](content.md#the-content-pack) and goes into the
[client hash](content.md#client-hash) in full.

??? note "common/content/combat.proto"

    ```protobuf
    --8<-- "common/content/combat.proto"
    ```

```protobuf
--8<-- "data/combat.txtpb"
```

`ParseCombat` refuses a `chance` above `most`, a `most` above 100 and a `damage` below 1.
