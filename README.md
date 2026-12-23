# Date and time input

A Tessera plugin for displaying and editing Home Assistant `input_datetime` helpers. It detects whether the helper has a date, a time, or both.

## Setup

1. Install the plugin in Tessera and add it to your screen.
2. Add the **Date and time** tile in Layout and choose an `input_datetime` entity.
3. Build and install the screen. Enable Home Assistant actions for the screen.

For local testing, place this folder at `/config/tessera-plugins/datetime_input` on the Home Assistant host; Tessera lists it as a test plugin. Alternatively, publish the folder as a GitHub repository and add its URL in Tessera.

## Use

Tap the tile to open the editor. For a date, use the arrows to browse months and tap a day. Tap the month and year heading to choose another year. For a time, choose the hour and minute from the side-by-side lists; in 12-hour mode also select AM or PM. The existing seconds are retained even when hidden. For a helper with both date and time, tap **Next** after choosing the date; Back returns to the calendar. Tap **Save** to send the complete value. Back from the first page cancels.

The tile follows Home Assistant's confirmed state. If the entity changes while the editor is open, the draft is replaced with the new state. Unavailable or invalid entities cannot be edited. A successful send is not a confirmation that Home Assistant applied the action; check the tile for the resulting state.

### Tile options

- **Name:** use Tessera's name field, or leave it empty to use the entity's name.
- **Display:** show the name above the value, or show a large value without the name.
- **Rolling:** independently roll a long name or value.
- **On tap:** automatic and open control open the editor; view only disables editing.
- **Icon:** select an icon or none. For another icon, choose **Custom icon or none** and enter its MDI name in **Custom icon**. Only icons included in Tessera's screen font can be displayed; an unsupported name is logged on the screen.
- **Pastel background:** select a color or none. If you used the previous blue-background toggle, select **Blue** again.
- **Date format:** `dd.MM.yyyy` (default), `yyyy-MM-dd`, `MM/dd/yyyy`, or `dd/MM/yyyy`.
- **Time format:** 24-hour `HH:mm` (default), or 12-hour with AM/PM. Optionally show seconds.

Formats are per tile: Home Assistant's per-user frontend preferences are not provided to the plugin. They affect presentation and the 12-hour picker, not the Home Assistant action format. The screen fits the largest available font to the value; a date and time may appear on two lines when space permits. Tessera's fallback editor preview uses its own fixed font size and raw entity state, so it may not reflect these options. A compatible firmware-preview module is needed to show the plugin's actual rendering in the editor.

For catalogue releases, Tessera builds the module for supported Screen Manager previews. Plugins installed directly by GitHub link use the fallback preview instead. A local test plugin can provide its own compatible module at `.preview/datetime_input.wasm`.

Requires a Tessera firmware with plugin API 0.30 or later and ESPHome 2026.6.2 or later. Test the plugin on your screen before relying on it.
