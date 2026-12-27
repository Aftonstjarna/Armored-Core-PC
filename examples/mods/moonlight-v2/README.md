# LS-99-MOONLIGHT V2 (Sample Mod)

Adds a new left-arm laser blade entry, `LS-99-MOONLIGHTV2`, cloned from the vanilla `LS-99-MOONLIGHT`. It fires a blade wave without requiring Human Plus.

The blade is awarded through Raven's Nest Mail after completing either final mission (Murakumo or Chrome). Loading an already-completed save also triggers the mail notice.

## Install

1. Copy the `moonlight-v2` folder into `<install_dir>/mods/moonlight-v2`.
2. Open the in-game `OPTIONS -> MODS` menu (or the installer's **Mods** tab) and enable **LS-99-MOONLIGHT V2**.
3. Complete the final mission or load a completed save.
4. Open **Mail** in the Nest menu and read **PROTOTYPE BLADE AWARD**. The blade is added to your garage once and does not duplicate if you reopen the mail.

## Part JSON Fields

- `availability`: `"hidden"` (default for this mod, awarded via mail), `"shop"`, or `"owned"`.
- `blade_wave`: optional overrides for `enabled`, `requires_human_plus`, `trigger_always`, `damage`, `radius`, `range`, `kind`, `count`, and `spread`.
- `reward_mail`: optional mail attachment with `id`, `trigger` (`"final_mission_complete"`, `"mission_clear"`, `"sorties"`, or `"always"`), `subject`, `header`, and `body`.
