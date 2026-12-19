### Kenny Lee - Simple Miner

## Overview
This project is a combination of Software Development III and Master's Thesis I, II and III. This artifact will showcase the following features on top of Minecraft's world generation:
 - Brush System
 - Clipboard Management
 - History Manager
 - DearImGui System
 - Selection Editor and Manager
 - Schematic Manager

## Resources:
Minecraft Block IDs:
- https://minecraft-ids.grahamedgecombe.com/

Minecraft Terrain Generation:
- https://www.youtube.com/watch?v=CSa5O6knuwI
- https://minecraft.wiki/w/World_generation

Designer QoL Features References
- https://enginehub.org/worldedit
- https://axiomdocs.moulberry.com/
- https://litematica.io/
- https://www.curseforge.com/minecraft/mc-mods/schematica
- https://wiki.factorio.com/Blueprint

## How to Use - Executable
- Download this project (Click on the Green '**<> Code**' button, select **'Download ZIP'**).
- Extract the files from the downloaded ZIP folder.
- In the Run folder, run **'SimpleMiner_Release_x64.exe'**.

## Controls

### In-Game Controls
- Mouse movement: Aim / rotate the camera.
- W / S: Move forward or backwards.
- A / D: Strafe left or right.
- SPACE: Jump when walking / ascend when flying or using the spectator camera.
- LEFT SHIFT: Sneak when walking / descend when flying or using the spectator camera (RIGHT SHIFT also descends in flight).
- LEFT CONTROL / RIGHT CONTROL: Sprint while moving forward when walking / increase horizontal flight or spectator camera speed.
- V: Cycle physics modes (Walking, Flying, Noclip).
- C: Cycle camera modes (First Person, Over Shoulder, Spectator, Spectator XY, Independent).
- LEFT MOUSE BUTTON (LMB): Break the targeted block in normal gameplay.
- RIGHT MOUSE BUTTON (RMB): Place the selected hotbar block in normal gameplay.
- MIDDLE MOUSE BUTTON (MMB): Pick the targeted block and its variant for the hotbar.
- E: Open / close the inventory.
- 1–9: Select the corresponding hotbar slot.
- MOUSE WHEEL: Cycle through hotbar slots when gameplay hotbar scrolling is available.
- CTRL+Z: Undo the most recent edit.
- CTRL+Y / CTRL+SHIFT+Z: Redo the most recently undone edit.
- CTRL+S: Open the Save Schematic dialog (requires clipboard contents).
- F1: Toggle the Dear ImGui editor interface.
- F2: Toggle debug rendering information.
- F3: Switch the main viewport between World and Local Selection space.
- F8: Regenerate the world using the current seed and world generation settings. This forces chunk generation instead of loading existing chunks and clears edit history.
- T (Hold): Slow the game clock to 10% of normal speed.
- Y (Hold): Accelerate the world day/night cycle when world time is not frozen.

### Dear ImGui Editor Controls
- F1: Open / close the editor interface.
- RMB (Hold over the world viewport) + Mouse movement: Rotate the editor spectator camera.
- RMB (Hold) + W / A / S / D: Move the editor spectator camera.
- RMB (Hold) + SPACE / SHIFT: Ascend / descend.
- RMB (Hold) + CTRL: Increase editor camera movement speed.
- Release RMB: Return to pointer mode.
- MMB over the world viewport: Pick the targeted block for the hotbar.
- ESC: Close the editor interface when no dialog consumes the input.

### Brush System Controls
- LMB (Hold): Begin and continue a brush stroke using the currently configured shape, operation, palette and mask.
- Release LMB: Apply the stroke as a single undoable edit.
- ESC / leaving the valid painting context: Cancel an active editor brush stroke.
- RMB (Hold in the editor): Navigate the camera instead of painting.
- Use the Brush Settings docker to configure the shape, dimensions, operation, palette, noise, hollow setting and mask. Apply the settings before painting.
- Available operations: Paint, Add, Remove and Replace (see Commands below).

### Selection Manager Controls
- With Wand Mode enabled in normal gameplay:
  - LMB: Set selection position 1 to the targeted block.
  - RMB: Set selection position 2 to the targeted block.
- With the Selection tool enabled in the Dear ImGui editor:
  - LMB over the world: Set selection position 1.
  - LEFT SHIFT + LMB over the world: Set selection position 2.
  - DELETE: Fill the selected region with air (remove its blocks).
- LMB on a selection handle: Select the handle when available.
- LMB away from a selected handle: Deselect the handle.
- RIGHT / LEFT ARROW: Move a selected handle along the positive / negative X axis.
- UP / DOWN ARROW: Move a selected handle along the positive / negative Y axis.
- PAGE UP / PAGE DOWN: Move a selected handle along the positive / negative Z axis.

### Clipboard Management Controls
- CTRL+C: Copy the selected region to the clipboard (editor mode).
- CTRL+X: Cut the selected region to the clipboard (editor mode).
- CTRL+V: Paste clipboard contents relative to the player's position and clipboard offset (editor mode).
- In Clipboard transform mode, with a clipboard preview enabled:
  - UP / DOWN ARROW: Move the clipboard preview forward / backwards relative to the player's facing direction.
  - LEFT / RIGHT ARROW: Move the preview left / right relative to the player's facing direction.
  - PAGE UP / PAGE DOWN: Move the preview vertically.
- Use the Transform Properties docker to rotate or mirror clipboard contents.
- In Stamp mode, LMB over a valid target surface places the clipboard structure as a stamp.
- In Block face / Block axis transform modes, LMB selects a target block for rotation controls.
- With the inspection tool active, LMB inspects a targeted block.

### Selection Editor Controls
- F3: Switch to the Local Selection viewport after creating a valid selection.
- Mouse movement: Rotate the local selection camera.
- W / A / S / D: Move the local selection camera.
- SPACE: Ascend.
- LEFT SHIFT: Descend and activate the local camera's speed multiplier.
- LMB: Remove a block from the local selection.
- RMB: Place a block in the local selection.
- Commit Changes: Apply pending local edits to the main world.
- Revert Changes: Discard pending local edits.

Local viewport input requires an active selection and is disabled when the console, inventory or applicable ImGui input captures are active.

### Schematic Manager Controls
- CTRL+S: Open the Save Schematic dialog using the current clipboard contents.
- ESC: Close an open schematic dialog.
- Use the schematic file dialogs or the schematic commands below to save and load XML structures.
- Loading a schematic places its contents in the clipboard; paste or stamp it to place it in the world.

### Menu and Game State Controls
- SPACE (Attract Screen): Open the World Generation menu.
- A / D (World Generation menu): Cycle through world generation presets (Alpha, Superflat, Default, Aether).
- SPACE (World Generation menu): Start the game using the selected preset.
- ESC (World Generation menu): Return to the attract screen.
- ESC (In-Game): Pause the game when the editor, inventory and popup dialogs are closed. Otherwise, close the applicable interface first.
- ESC (Paused): Resume the game.
- ENTER (Paused): Return to the attract screen.
- ESC (Attract Screen): Quit the game.

**Note:** Controls depend on the active game state, camera mode, viewport and tool. Editor shortcuts are disabled while relevant dialogs, text inputs, the inventory, console, camera drag or brush strokes capture input. Spectator cameras do not perform normal gameplay block placement or removal.

## Commands

Commands are entered through the DevConsole or the command input at the bottom of the **History** docker in the Dear ImGui editor. Press ENTER to submit a command.

- Commands use named arguments in the form `argument=value`.
- Use spaces between arguments and commas between block names in a palette.
- Use registered block / variant names from the game's block definitions.
- Coordinates are world block coordinates unless otherwise stated; Z is the vertical axis.
- Most editing commands require an initialized world, a valid selection or clipboard, and available chunks.

### General and Player Commands
- `quit`: Close the game.
- `tp x=10 y=20 z=80` / `teleport x=10 y=20 z=80`: Teleport the player to the specified coordinates. All three coordinates are required.
- `setfov fov=90`: Set the player field of view (clamped between 30 and 110 degrees).
- `settint r=128 g=122 b=200 a=255`: Set the block-placement tint using RGBA values from 0 to 255. All four arguments are required.
- `nv` / `nightvision`: Toggle night vision.
- `clearhotbar`: Clear the player's hotbar.
- `wand`: Toggle Wand Mode; also disables the brush.
- `physicsmode mode=walk`: Enable walking with gravity and collisions.
- `physicsmode mode=fly`: Enable flying with collisions.
- `physicsmode mode=noclip` / `physicsmode mode=spectator`: Enable noclip physics. This does not change the camera mode.
- `gamerule rule=dodaylightcycle set=false`: Freeze world time.
- `gamerule rule=dodaylightcycle set=true`: Resume world time.

### Selection Manager Commands
- `pos1`: Set selection position 1 to the player's current block coordinates.
- `pos1 x=0 y=0 z=64`: Set selection position 1 to explicit coordinates.
- `pos2`: Set selection position 2 to the player's current block coordinates.
- `pos2 x=10 y=10 z=70`: Set selection position 2 to explicit coordinates.
- `clearpos`: Clear both selection positions.
- `selectioninfo`: Print information about the current selection, including dimensions and block data.
- `move x=5 y=0 z=0`: Move the selected blocks by the specified offset, clearing the vacated source blocks and overwriting destination blocks as needed. Omitted axes default to zero. The selection bounds themselves are not moved by this command.
- `set block=stone`: Fill the selected region with the specified block.
- `set block=air`: Remove blocks from the selected region.
- `set block=stone,dirt`: Fill the selection using a block palette.
- `set block=stone from=dirt`: Replace only the specified source block within the selection.
- `replace from=stone to=dirt`: Replace matching blocks within the selection.
- `setbiome biome=darkforest`: Change the biome of the selected region's terrain columns (use a registered biome name without spaces).
- `rotateaxis axis=x`: Set the axis orientation of applicable blocks in the selection. Supported axes: x, y, z.
- `rotateface face=north rotate=90`: Rotate the specified face metadata of applicable blocks in the selection. Supported faces: north, east, south, west, top, bottom. Rotation must be an integer multiple of 90 degrees.

The `set` and `replace` commands also accept destination orientation arguments (`axis=x`, `face=top rotate=90`) and source orientation filters (`sourceaxis=x`, `sourceface=top sourcerotate=90`). Source filters require a source block specified using `from=`.

### Brush System Commands
- `brush` / `brush action=toggle`: Toggle Brush Mode.
- `brush action=enable`: Enable the configured brush.
- `brush action=disable`: Disable the brush.
- `brush action=cancel`: Clear the brush preview and cancel the active stroke.
- `brush action=preview x=0 y=0 z=64`: Build a brush preview at explicit world coordinates.
- `brush action=apply`: Apply the current brush preview.
- `brush action=begin`: Begin a brush stroke.
- `brush action=sample x=0 y=0 z=64`: Sample the active brush stroke at explicit world coordinates.
- `brush action=commit`: Commit the active brush stroke.
- `sphere radius=3 block=stone`: Configure a spherical brush.
- `cylinder radius=3 height=5 block=stone` / `cyl radius=3 height=5 block=stone`: Configure a cylindrical brush.
- `cube x=5 y=5 z=5 block=stone`: Configure a cuboid brush with the specified dimensions.
- `sphere radius=5 block=stone hollow=true`: Configure a hollow sphere. The hollow argument can also be used with the other brush shapes.
- `sphere radius=3 operation=paint block=stone`: Paint with the specified destination palette (default operation).
- `sphere radius=3 operation=add block=stone`: Place blocks only into air.
- `sphere radius=3 operation=remove`: Remove non-air blocks; no destination palette is required. Noise and scale are not accepted for remove brushes.
- `sphere radius=3 operation=replace source=stone block=dirt`: Replace the specified source block with the destination palette. Exactly one source block is required.
- `gmask block=stone,dirt` / `globalmask block=stone,dirt`: Limit brush edits to matching existing blocks.
- `gmask` / `globalmask`: Clear the block mask.

Brush shape and mask commands accept `block=` or `blocks=`. Shape commands also support orientation arguments (`axis=`, `face=`, `rotate=`) and source orientation arguments (`sourceaxis=`, `sourceface=`, `sourcerotate=`). Global mask commands accept orientation filters.

### Block Patterns and Noise Commands
Block patterns can be used with the `set`, `replace`, `sphere`, `cylinder` / `cyl`, and `cube` commands.

- `set block=stone,dirt`: Use a comma-separated palette.
- `set block=70%stone,30%dirt`: Use a weighted block palette.
- `set block=30%stone,60%dirt,grass`: Unweighted blocks share any remaining percentage.
- `set block=20%stone,40%dirt`: If all entries are weighted and do not sum to 100%, their weights are normalized proportionally.
- `set noise=perlin scale=32 block=stone,dirt`: Apply a spatial Perlin noise pattern to the selected region.
- `replace from=stone noise=perlin scale=16 to=70%dirt,30%stone`: Replace matching blocks using a weighted noise pattern.
- `sphere radius=5 noise=perlin scale=16 block=stone,dirt`: Configure a Perlin noise brush.

The implemented noise type is `perlin`. The optional scale defaults to 16 and accepts values from 1 to 1048576. Supply `noise=perlin` when specifying `scale=`. Weighted palettes represent sampling weights rather than exact block counts. Unweighted brush palettes without noise use diagonal bands. The older bracket-based noise syntax is not used by these commands.

### Clipboard Management Commands
- `copy`: Copy the selected region to the clipboard.
- `cut`: Copy the selected region and remove its blocks from the world.
- `paste`: Paste the clipboard relative to the player's current block position and the stored clipboard offset.
- `paste x=20 y=10 z=64`: Paste using explicit origin coordinates and the stored clipboard offset.
- `paste biomeoverride=true`: Paste with copied biome override enabled.
- `paste x=20 y=10 z=64 biomeoverride=false`: Paste at an explicit origin without overriding the destination with copied biomes.
- `rotate rotate=90`: Rotate clipboard contents clockwise by the specified angle, which must be a multiple of 90 degrees.
- `flip flip=x`: Mirror clipboard contents along the X, Y or Z axis.
- `clearclipboard`: Clear clipboard contents.

### History Manager Commands
- `undo`: Undo the most recent history transaction.
- `redo`: Redo the most recently undone transaction.

### Selection Editor Commands
- `commitchanges`: Apply pending local selection edits to the main world.
- `revertchanges`: Discard pending local selection edits.

### Schematic Manager Commands
- `schematic mode=list`: List schematics stored in Data/Schematics.
- `schematic mode=save name=MyStructure`: Export the current clipboard to Data/Schematics/MyStructure.xml.
- `schematic mode=load name=MyStructure`: Load Data/Schematics/MyStructure.xml into the clipboard.

Schematic filenames may include the .xml extension or omit it. Console commands require a filename rather than a path. After loading a schematic, use `paste` to place it in the world.
