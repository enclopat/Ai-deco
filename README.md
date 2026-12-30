# GD AI

A standalone Geometry Dash Geode mod for Android64 / Geometry Dash 2.2091.

## What it does
- Adds a GD AI button to the main menu.
- Opens an in-game question panel.
- Sends questions to a user-configured HTTPS AI proxy.
- Displays the proxy's plain-text answer.

The assistant should answer Geometry Dash questions conservatively and say when it is unsure. No AI can guarantee 100% accuracy.

## Secure online setup
The mod intentionally contains no provider API key. Deploy a private HTTPS proxy (for example, the Cloudflare Worker in `server/worker.js`), store the provider key as a server-side secret, then set the proxy URL in Geode's GD AI mod settings.

The proxy accepts JSON: `{"question":"...","game":"Geometry Dash"}` and responds with plain text. Never place a provider API key in the mod, its settings, or a public repository.

## Build
GitHub Actions builds a separate Android64 `.geode` artifact for this mod only.
