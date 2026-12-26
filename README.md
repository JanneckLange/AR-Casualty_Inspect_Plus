# Casualty Inspect Plus (ACE Medical)

![Casualty Inspect Plus: improved "Inspect casualty" window](.github/preview.jpg)

Adds missing information to the "Inspect casualty" window of ACE Medical for Arma Reforger.
Standalone addon. It does not modify any ACE files.

## Features

- **Medication:** shows the time since administration instead of the in-game time, so it also works when
  the mission time is frozen: `1:20 min ago Epinephrine (User) · wearing off`
- **Medication status:** building up, active, wearing off or worn off. Who can see it is configurable.
- **Ammonium carbonate:** failed attempts are listed too, without any hint about the effect.
  Only the latest failed attempt is kept.
- **Saline:** shows the remaining volume, rounded up to 10 ml: `(300ml left)`
- **Blood loss:** shows `Critical` when the blood pool is empty and the patient is still alive.
  ACE only shows the icon without text in this case.

## Requirements

- ACE Medical Circulation Dev (`65AD7D4F994EA327`) and its dependencies

For the release version of ACE, replace the ID in `addon.gproj` with `6214CEA5DA92BFF3`.
The mod has to be loaded by the server and all clients.

## Server config

```json
"missionHeader": {
    "m_ACE_Settings": {
        "m_CIP_Settings": {
            "m_eStatusVisibility": 1
        }
    }
}
```

| Value | Who can see the medication status? |
|---|---|
| `0` | Nobody |
| `1` | Only players with a medical kit in their inventory or hand (default) |
| `2` | Everyone |

The elapsed time is always visible for everyone.

## Medication status

| Status | Meaning |
|---|---|
| building up | Maximum concentration not reached yet |
| active | Past the maximum, still above 50 % of it |
| wearing off | Below 50 % of the maximum |
| worn off | Below 10 % of the maximum |

The times are calculated from the drug settings of ACE. The status applies to each dose separately,
while the effects of multiple doses add up in ACE.

## Scope

Only the display in the "Inspect casualty" window is changed. The player's own inventory, treatments,
drug effects and infusions work exactly as in ACE. The server only sends additional data for the display.

## Known limitations

- The remaining saline is calculated from flow rate and duration. It is inaccurate with mods that pause infusions.
- Custom interfaces of other mods (e.g. NIRE) are not changed.

## Logs

All console messages start with `[Casualty Inspect Plus]`.

## Languages

Czech, German, English, Spanish, French, Italian, Japanese, Korean, Polish, Portuguese (Brazil), Russian,
Ukrainian and Chinese (Simplified). The texts are located in `Language/`.

## License

GPL-2.0, based on [ACE Anvil](https://github.com/acemod/ACE-Anvil).
