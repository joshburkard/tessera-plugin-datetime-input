# Date and time input

A Tessera plugin for displaying and editing Home Assistant `input_datetime` helpers. It detects whether the helper has a date, a time, or both.

## Setup

1. Install the plugin in Tessera and add it to your screen.
2. Add the **Date and time** tile in Layout and choose an `input_datetime` entity.
3. Build and install the screen. Enable Home Assistant actions for the screen.

For local testing, place this folder at `/config/tessera-plugins/datetime_input` on the Home Assistant host; Tessera lists it as a test plugin. Alternatively, publish the folder as a GitHub repository and add its URL in Tessera.

## Use

Tap the tile to open the editor. Use the left and right arrows to select a field, and minus or plus to change it. Tap **Save** to send the value; the top-left Back button cancels. Seconds are retained unless edited. Changing a month or year clamps the day to a valid date. Individual fields wrap at their limits without changing adjacent fields.

The tile follows Home Assistant's confirmed state. If the entity changes while the editor is open, the draft is replaced with the new state. Unavailable or invalid entities cannot be edited. A successful send is not a confirmation that Home Assistant applied the action; check the tile for the resulting state.

Requires a Tessera firmware with plugin API 0.12 or later and ESPHome 2026.6.2 or later. A firmware that supports the `input_datetime` entity ID in plugin tiles is required; on Tessera 0.56.0 and earlier, plugins for domains without a built-in tile require a newer firmware. Test the plugin on your screen before relying on it.
