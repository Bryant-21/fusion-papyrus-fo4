# Fusion:UI

General-purpose interface functions (FusionPapyrus.dll). ShowBookMenu needs Fusion HUD.

2 functions.

- `CloseMenu(String asMenu)`  
  Hides the menu on the UI thread (queued; returns at once). Wait for UI.IsMenuOpen(asMenu) to turn False.
- `Bool ShowBookMenu(Int aiTake, Form akBook)`  
  Opens akBook's text in Fusion HUD's reader, as Book Menu Restored's function of that name does. False without Fusion HUD. A "\[Path=menu.xml\]" first line opens that New Vegas menu (Data\Menus\menu.xml) with the book's HTML; otherwise the plain reader. There is no Take button: aiTake is ignored.
