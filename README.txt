Keep Inventory Open 0.4.2 - Crimson Desert
by songeda

Read a document from the inventory, put it down with Esc (pad: B), and the inventory opens again.
Reading itself works exactly as in the original game.

[Install]
Close the game first.
DMM: add the mod, tick it and apply.
Manual: put the .asi and .ini files into the bin64 folder. An ASI loader is required.

[Option: food and elixirs]
Tick KeepInventoryOpen_Food in DMM's ASI list to also reopen the inventory after food and elixirs.
Without it, food and elixirs behave as in the original game. For a manual install, leave KeepInventoryOpen_Food.asi out to turn it off.
KeepInventoryOpen must be on as well. Restart the game after changing this.
Items used from the quick slots do not open the inventory.

[Settings: KeepInventoryOpen.ini]
Enabled        1 = on, 0 = off
InventoryKey   your inventory key in the game (default I)
PadButton      pad button that puts the document down: A B X Y LB RB (default B), None = no pad
DelayMs        wait after the button before the inventory opens, 1000 = 1 second
ElixirDelayMs  wait after an elixir (default 1500). Cooldowns do not run while the inventory is open
FoodDelayMs    wait after the character finishes eating (default 1500)

Xbox-style pads are supported. PlayStation pads need Steam Input.

[Check]
bin64\KeepInventoryOpen.log says "applied (code 0)" when the mod is active.
"NOT applied" means a different game version or a conflict with another mod. The game then runs as usual.

[Notes]
Tested on game version 2.07.03 only, on one PC. It may stop working after a game update.
The mod changes game code in memory and presses the inventory key for you, so some antivirus programs may flag it by mistake.
It does not connect to the internet and does not modify game files or saves.

[Uninstall]
Close the game, then untick the mod in DMM and apply, or delete the files from bin64.
