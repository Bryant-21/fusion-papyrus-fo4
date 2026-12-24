# Fusion:hNVSE

hNVSE commands for Fallout 4 (FusionPapyrus.dll), for scripts ported from Fallout: New Vegas. Functions keep hNVSE's name, parameter order and return value, with the Fusion:NVSE rules:

- array\_var is an Int handle in Fusion:NVSE's array store.
- Changes last until the game quits, as hNVSE's do: register them again after a load.

2 functions.

- `SetWorldspaceMapBounds(WorldSpace akWorld, Int aiNWX, Int aiNWY, Int aiSEX, Int aiSEY)`  
  The area akWorld's map covers, from cell (aiNWX, aiNWY) in its top left corner to cell (aiSEX, aiSEY) in its bottom right. The map reads it when it opens.
- `Int GetCellRegions(Cell akCell)`  
  array\_var of the regions on akCell: its own region list (CELL XCLR). Empty for an interior or a cell without one.
