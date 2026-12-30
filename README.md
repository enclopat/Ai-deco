# GD AI 1.1

A standalone Geometry Dash Geode mod for Android64 / Geometry Dash 2.2091.

## Changes in 1.1
- Added the GD AI robot logo to the Geode mod listing/download.
- Added a small circular GD AI shortcut to scene-level menu screens.
- The shortcut opens the existing in-game chat panel.

## Features
- Sends questions to a user-configured HTTPS AI proxy.
- Displays the proxy's plain-text answer.
- The assistant should answer conservatively and say when it is unsure. No AI can guarantee 100% accuracy.

## Secure online setup
The mod intentionally contains no provider API key. Deploy a private HTTPS proxy (for example, the Cloudflare Worker in `server/worker.js`), store the provider key as a server-side secret, then set the proxy URL in Geode's GD AI mod settings.

The proxy accepts JSON: `{"question":"...","game":"Geometry Dash"}` and responds with plain text. Never place a provider API key in the mod, its settings, or a public repository.


Version 1.1.0 source update.
