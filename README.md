# Date and time input

A Tessera plugin for displaying and editing Home Assistant `input_datetime` helpers. It detects whether the helper has a date, a time, or both.

## Setup

1. Install the plugin in Tessera and add it to your screen.
2. Add the **Date and time** tile in Layout and choose an `input_datetime` entity.
3. Build and install the screen. Enable Home Assistant actions for the screen.

For local testing, place this folder at `/config/tessera-plugins/datetime_input` on the Home Assistant host; Tessera lists it as a test plugin. Alternatively, publish the folder as a GitHub repository and add its URL in Tessera.

## Use

Tap the tile to open the editor. For a date, use the arrows to browse months and tap a day. Tap the month and year heading to choose another year. For a time, choose the hour and minute from the side-by-side lists. The existing seconds are retained. For a helper with both date and time, tap **Next** after choosing the date; Back returns to the calendar. Tap **Save** to send the complete value. Back from the first page cancels.

The tile follows Home Assistant's confirmed state. If the entity changes while the editor is open, the draft is replaced with the new state. Unavailable or invalid entities cannot be edited. A successful send is not a confirmation that Home Assistant applied the action; check the tile for the resulting state.

The screen fits the largest available font to the value; a date and time may appear on two lines when space permits. Tessera's fallback editor preview uses its own fixed font size and may not match the screen.

Requires a Tessera firmware with plugin API 0.12 or later and ESPHome 2026.6.2 or later. A firmware that supports the `input_datetime` entity ID in plugin tiles is required; on Tessera 0.56.0 and earlier, plugins for domains without a built-in tile require a newer firmware. Test the plugin on your screen before relying on it.
