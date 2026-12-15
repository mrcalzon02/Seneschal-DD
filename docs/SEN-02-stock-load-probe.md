# SEN-02A: stock mod menu load probe

Build with `python tools/build_load_probe.py seneschal-load.probe.zip`. The ZIP contains one `Seneschal-Load-Probe/` folder for the ordinary `mods/` directory, following the [developer's modding guide](https://steamcommunity.com/sharedfiles/filedetails/?id=819597757). No upload, game data edits, DLL, model, gameplay, or save automation. Name the expected menu entry **Seneschal Load Probe - Menu Test Only** so recognition cannot be confused with a functioning agent.

The local ZIP rescanned clean and two tests passed. SHA-256: `0396c75f4635a7170968917b78a9d1f1373507bb13aec501733b0c649ae3d8fb`. Game-side discovery is not yet verified. Use a disposable campaign for checking the mod list; no test requires enabling it on an existing campaign. This probe deliberately does not pass the player package validator or qualify native activation.
