# Client 0.9.3.3263: verified data

Class sizes compared against the client (`NostaleClientX.exe`): the instance size read from the Delphi class table (VMT) versus `ExpectedSize` in NosSDK.

| Class | Client | NosSDK | |
|---|---|---|---|
| TLBSWidget | 0x24 | 0x24 | OK |
| TEWControlWidget | 0x70 | 0x70 | OK |
| TEWControlWidgetEX | 0x70 | 0x70 | OK |
| TEWControlWidgetEvent | 0x78 | 0x78 | OK |
| TEWMoveWidget | 0x88 | 0x88 | OK |
| TEWLabel | 0x98 | 0x98 | OK |
| TEWLabels | 0x90 | 0x90 | OK |
| TEWCustomPanelWidget | 0xAC | 0xAC | OK |
| TEWCustomFormWidget | 0xC4 | 0xC4 | OK |
| TEWGraphicButtonWidget | 0xE4 | 0xE4 | OK |
| TEWCustomButtonWidget | 0xE0 | 0xE0 | OK |
| TEWButtonWidget | 0x120 | 0x120 | OK |
| TEWEditWidget | 0xEC | 0xEC | OK |
| TEWGuageWidget | 0xC4 | 0xC4 | OK |
| TEWStringListViewCore | 0xB8 | 0xB8 | OK |
| TNTIconWidget | 0xD4 | 0xD4 | OK |
| TNTIconViewer | 0xB8 | 0xB8 | OK |
| TNTTimeAniIcon | 0x124 | 0x124 | OK |
| TNTConsignmentWidget | 0x7C4 | 0x7C4 | OK |
| TSceneManager | 0xA0 | 0xA0 | OK |
| TMapObjBase | 0xA8 | 0xA8 | OK |
| TMapMoveObjBase | 0x1B8 | 0x1B8 | OK |
| TMapPlayerObj | 0x228 | 0x228 | OK |
| TLBSCamera | 0x2F8 | 0x2F8 | OK |
| TLBSRotDamper | 0x64 | 0x64 | OK |
| **TNTBottomMainUIWidget** | **0x150** | **0x148** | **8 bytes off, not used by the mod** |

Other classes the mod uses: `TNTDragIconWidget` (0x104), `TLBSWidgetList` (0x10).

## Addresses (for orientation only; the mod finds them by pattern, never hard-coded)

| What | Address in 3263 |
|---|---|
| packet send | 0x4EB9BC |
| packet receive | 0x4DBF2C |
| FreeMem wrapper (memory pattern) | 0x4072FC |
| Delphi memory manager record | 0x78A044 (GetMem 0x402514, FreeMem 0x4026C0, ReallocMem 0x402A9C) |
| window root (TLBSWidgetHandler) | pattern `83 3D ?? ?? ?? ?? ?? 74 0A A1`, field +0x0C |
