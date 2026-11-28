# Shopkeeper (#18, #19)

## The NPC (`AShopkeeper`, #18)

`Source/AnimalFarm/Public/NPC/Shopkeeper.h`. The Blueprint is `BP_Shopkeeper`, in `Content/_Main/Blueprints/NPC`.

In `Lvl_Main`, the shopkeeper stands behind a `ShopStall` counter about 4 m in front of the player start, facing it. The stall's `Shopkeeper` property points at them.

Press **E** on either the shopkeeper or the counter. The shopkeeper:

1. turns to face the player,
2. says a line about the farm,
3. opens the shop screen.

The shop screen's heading is `ShopkeeperName` ("General Store" by default), and the line sits under the heading. A counter with no shopkeeper still opens a plain shop, as before.

The shopkeeper has their own `UShopComponent` (`Shop`), with the same defaults as the stall. Change their stock and the types they buy and sell there.

The cylinder and sphere body is a placeholder. It hides once the Blueprint's skeletal mesh is set (#22).

## Lines (#19)

When the shop opens, the shopkeeper reads the farm (`TakeSnapshot`): the player's money and every animal (how many, grown, hungry, with a product ready).

It then picks the first mood that fits (`MoodFor`):

| Mood | When |
| --- | --- |
| `Broke` | Money is below `BrokeBelow` (20). |
| `NewFarm` | There are no animals yet. |
| `ProductsReady` | A grown animal has something to collect. |
| `HungryAnimals` | An animal hasn't eaten today. |
| `Thriving` | Money is at least `ThrivingAt` (1000) and there is a grown animal. |
| `Growing` | Anything else. |

Each mood has three lines by default. Edit them on `BP_Shopkeeper` under **Shopkeeper → Lines**.

One line is picked at random, never the same line twice in a row. A mood with no lines uses `Growing`'s lines.

The lines are flavour only. Buying and selling work the same whatever mood the shopkeeper is in.

### Adding crop lines (#35)

1. Add the crop counts to `FFarmSnapshot`.
2. Fill them in `TakeSnapshot`.
3. Add a mood to `EShopkeeperMood` and a rule for it in `MoodFor`.
4. Add default lines for the new mood in the constructor.
