# SEN-W00 — Developer technical clarification (draft; not sent)

To: support@redhookgames.com
Subject: Darkest Dungeon I Workshop-only runtime mod capability

Hello Red Hook team,

I'm developing a single-player accessibility/automation mod called Seneschal for Darkest Dungeon I. The intended distribution is one Steam Workshop item, with no separate launcher, installer, engine patch, third-party runtime or changes outside its mod folder.

I have reviewed the official modding guide, the November 4, 2026 Ode to Mods feature list and the December 1, 2026 retail Mod Manager update. The new conditional effects and turn/quest triggers are useful, but I haven't located a supported general-purpose scripting or native extension entry point.

Could you confirm whether retail Steam build 27064903 (or a newer supported build) offers an officially supported way for a normal enabled Workshop mod to:
- Run its own logic on game lifecycle/turn events and select and dispatch legal player actions in combat, expeditions and the Hamlet?
- Render a custom in-game text panel with keyboard input and package-local fonts?
- Perform bounded local computation and retain campaign-specific mod state without additional software?

If such an interface exists, could you point me to its documentation, supported packaging format or an example? If it does not, confirmation of that limitation would be extremely helpful for determining whether the proposed mod is feasible without changing the distribution requirements.

Thank you for your time and for the recent modding improvements.

---
Official contact: https://www.darkestdungeon.com/contact/
No external communication has been sent. This draft is ready for review.
